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
#include <algorithm>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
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
        if (r_.voiceMode == "nabra") {
#ifdef Q_OS_WIN
            emit progress("تحميل محرك الصوت المحلي وتشغيل Nabra...");
            const QString appDir = QCoreApplication::applicationDirPath();
            const QString nodeExe = QDir(appDir).filePath("tts-runtime/node.exe");
            const QString ttsScript = QDir(appDir).filePath("resources/nabra_node.mjs");
            if (!QFileInfo(nodeExe).isFile() || !QFileInfo(ttsScript).isFile()) {
                emit failed("ملفات محرك Nabra غير موجودة في تثبيت البرنامج. أعد تثبيت أحدث نسخة من VZ Shorts Maker.");
                return;
            }
            QTemporaryFile scenePlan(QDir::tempPath() + "/vz-nabra-plan-XXXXXX.json");
            if (!scenePlan.open()) {
                emit failed("تعذر إنشاء ملف مؤقت لخطة المشاهد قبل توليد الصوت.");
                return;
            }
            const QByteArray planJson = QByteArray::fromStdString(vz::serializeScenePlan(plan, 2));
            if (scenePlan.write(planJson) != planJson.size() || !scenePlan.flush()) {
                emit failed("تعذر حفظ خطة المشاهد لمحرك Nabra.");
                return;
            }
            const QString planPath = scenePlan.fileName();
            scenePlan.close();

            temp = QDir::tempPath() + "/vz-nabra-" +
                   QUuid::createUuid().toString(QUuid::WithoutBraces) + ".wav";
            const int durationSeconds = std::clamp(20, style.duration_min_sec, style.duration_max_sec);
            QProcess tts;
            tts.setWorkingDirectory(appDir);
            tts.setProcessChannelMode(QProcess::MergedChannels);
#ifdef Q_OS_WIN
            tts.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *arguments) {
                arguments->flags |= CREATE_NO_WINDOW;
            });
#endif
            const QStringList ttsArguments = {
                ttsScript,
                "--runtime-dir", QDir(appDir).filePath("tts-runtime"),
                "--scene-plan", planPath,
                "--model-dir", r_.ttsModelDir,
                "--output", temp,
                "--duration", QString::number(durationSeconds),
                "--gap-ms", QString::number(style.gap_between_scenes_ms)
            };
            tts.start(nodeExe, ttsArguments);
            if (!tts.waitForStarted(10000)) {
                QFile::remove(temp);
                emit failed("تعذر تشغيل محرك Nabra المحلي. تأكد من اكتمال تثبيت ملفات TTS مع البرنامج.");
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
                const QString progressText = QString::fromUtf8(tts.readAllStandardOutput()).trimmed();
                if (!progressText.isEmpty())
                    emit progress("الصوت العربي: " + progressText);
            }
            const QString diagnostic = QString::fromUtf8(tts.readAll()).trimmed();
            const QFileInfo generatedWav(temp);
            if (tts.exitStatus() != QProcess::NormalExit || tts.exitCode() != 0 ||
                !generatedWav.isFile() || generatedWav.size() <= 44) {
                QFile::remove(temp);
                QString message = "فشل محرك Nabra في توليد الصوت العربي.";
                if (!diagnostic.isEmpty())
                    message += "\nتفاصيل المحرك: " + diagnostic;
                else
                    message += "\nتحقق من سلامة ملفات النموذج ومن مساحة الذاكرة المتاحة.";
                emit failed(message);
                return;
            }
            voice = temp;
#else
            emit failed("محرك Nabra المضمن متاح في نسخة Windows Desktop حالياً.");
            return;
#endif
        } else if (r_.voiceMode == "sapi") {
            emit failed("تم إيقاف Windows TTS. اختر Nabra أو ملف WAV محلياً.");
            return;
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
