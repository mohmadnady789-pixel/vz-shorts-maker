#include "render_worker.hpp"
#include "vz/fallback_planner.hpp"
#include "vz/renderer.hpp"
#include "vz/style_pack.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryFile>
#include <QUuid>
#include <exception>
#include <utility>

namespace VZ {

RenderWorker::RenderWorker(RenderRequest request, QObject *parent)
    : QThread(parent), r_(std::move(request)) {}

void RenderWorker::cancel() {
    stop_ = true;
    requestInterruption();
}

void RenderWorker::run() {
    try {
        vz::StylePack style;
        std::string error;
        if (!vz::loadStylePackFile(
                (r_.stylesDir + "/" + r_.styleId + ".json").toStdString(),
                &style, &error)) {
            emit failed(QString::fromStdString(error));
            return;
        }

        vz::ScenePlan plan;
        bool fallback = false;
        emit progress("تخطيط المشاهد...");
        if (!vz::createValidatedPlan(
                r_.title.toStdString(), r_.description.toStdString(),
                style, {}, &plan, &fallback, &error)) {
            emit failed(QString::fromStdString(error));
            return;
        }
        if (stop_) {
            emit failed("تم الإلغاء.");
            return;
        }

        QString voice = r_.voiceWavPath;
        QString temp;
        if (r_.voiceMode == "sapi") {
#ifdef Q_OS_WIN
            emit progress("توليد الصوت العربي محلياً...");
            temp = QDir::tempPath() + "/vz-sapi-" +
                   QUuid::createUuid().toString(QUuid::WithoutBraces) + ".wav";

            QTemporaryFile script(QDir::tempPath() + "/vz-sapi-XXXXXX.ps1");
            if (!script.open()) {
                emit failed("تعذر إنشاء ملف TTS مؤقت.");
                return;
            }

            script.write(R"PS(param([string]$Text,[string]$Output)
$ErrorActionPreference = 'Stop'
$s = $null
try {
    Add-Type -AssemblyName System.Speech
    $s = New-Object System.Speech.Synthesis.SpeechSynthesizer
    $enabledVoices = @($s.GetInstalledVoices() | Where-Object { $_.Enabled })
    $v = $enabledVoices |
        Where-Object { $_.VoiceInfo.Culture.Name -like 'ar*' } |
        Select-Object -First 1

    if ($null -eq $v) {
        $installed = ($enabledVoices | ForEach-Object {
            "$($_.VoiceInfo.Name) [$($_.VoiceInfo.Culture.Name)]"
        }) -join '; '
        [Console]::Error.WriteLine("VZ_NO_ARABIC_VOICE|" + $installed)
        exit 3
    }

    $s.SelectVoice($v.VoiceInfo.Name)
    $s.SetOutputToWaveFile($Output)
    $s.Speak($Text)
    $s.SetOutputToNull()
    if (-not (Test-Path -LiteralPath $Output)) {
        throw 'Speech engine completed without creating the WAV file.'
    }
} catch {
    [Console]::Error.WriteLine("VZ_TTS_ERROR|" + $_.Exception.Message)
    exit 4
} finally {
    if ($null -ne $s) {
        $s.Dispose()
    }
}
)PS");
            script.flush();
            const QString scriptPath = script.fileName();
            script.close();

            QProcess tts;
            tts.setProcessChannelMode(QProcess::MergedChannels);
            tts.start("powershell.exe", {
                "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass",
                "-File", scriptPath,
                "-Text", r_.title + ". " + r_.description,
                "-Output", temp
            });

            if (!tts.waitForStarted(5000)) {
                QFile::remove(temp);
                emit failed(
                    "تعذر تشغيل محرك الصوت المحلي في Windows. تأكد من توفر "
                    "Windows PowerShell ومكوّن System.Speech.");
                return;
            }

            while (!tts.waitForFinished(100)) {
                if (stop_) {
                    tts.kill();
                    tts.waitForFinished();
                    QFile::remove(temp);
                    emit failed("تم الإلغاء.");
                    return;
                }
            }

            const QString diagnostic = QString::fromLocal8Bit(tts.readAll()).trimmed();
            const QFileInfo generatedWav(temp);
            if (tts.exitStatus() != QProcess::NormalExit ||
                tts.exitCode() != 0 || !generatedWav.isFile() ||
                generatedWav.size() <= 44) {
                QFile::remove(temp);

                if (diagnostic.contains("VZ_NO_ARABIC_VOICE")) {
                    emit failed(
                        "Windows لا يحتوي على صوت تحويل نص إلى كلام باللغة العربية.\n"
                        "ثبّت حزمة Speech / Text-to-speech للغة العربية من: "
                        "الإعدادات > الوقت واللغة > اللغة والمنطقة > العربية > "
                        "خيارات اللغة، ثم أعد فتح VZ Shorts Maker.\n"
                        "يمكنك مؤقتاً اختيار «ملف WAV من جهازي» لاستخدام تسجيل صوتي جاهز."
                    );
                } else {
                    QString message =
                        "فشل محرك تحويل النص إلى كلام في Windows أثناء إنشاء ملف الصوت.";
                    if (!diagnostic.isEmpty())
                        message += "\nتفاصيل Windows: " + diagnostic;
                    else if (tts.exitStatus() != QProcess::NormalExit)
                        message += "\nانتهت عملية Windows بشكل غير طبيعي.";
                    emit failed(message);
                }
                return;
            }

            voice = temp;
#else
            emit failed("محرك Windows SAPI متاح على Windows فقط.");
            return;
#endif
        }

        if (stop_) {
            if (!temp.isEmpty())
                QFile::remove(temp);
            emit failed("تم الإلغاء.");
            return;
        }

        emit progress("تصيير الفيديو...");
        vz::RenderOptions options;
        options.output_path = r_.outputPath.toStdString();
        options.voice_wav_path = voice.toStdString();
        options.video_encoder = "libopenh264";
        options.cancel_requested = &stop_;

        const QString font = QCoreApplication::applicationDirPath() +
                             "/resources/NotoSansArabic[wdth,wght].ttf";
        if (QFileInfo::exists(font))
            options.font_path = font.toStdString();

        const QString ffmpeg = QCoreApplication::applicationDirPath() +
                               "/ffmpeg/bin/ffmpeg.exe";
        options.ffmpeg_path = QFileInfo::exists(ffmpeg)
                                  ? ffmpeg.toStdString()
                                  : "ffmpeg";

        const bool ok = vz::renderShortMp4(plan, style, options, &error);
        if (!temp.isEmpty())
            QFile::remove(temp);
        if (stop_) {
            QFile::remove(r_.outputPath);
            emit failed("تم الإلغاء.");
            return;
        }
        if (!ok) {
            emit failed(QString::fromStdString(error));
            return;
        }
        emit succeeded(r_.outputPath);
    } catch (const std::exception &exception) {
        emit failed(QString::fromLocal8Bit(exception.what()));
    }
}

} // namespace VZ
