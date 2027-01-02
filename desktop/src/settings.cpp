#include "settings.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QProcess>
#include <QProgressBar>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>
#include <QVersionNumber>

namespace VZ {
namespace {
const QString kLatestReleaseApi =
    QStringLiteral("https://api.github.com/repos/mohmadnady789-pixel/vz-shorts-maker/releases/latest");
const QString kPatchName = QStringLiteral("VZ-Shorts-Maker-Update.zip");
const QString kChecksumsName = QStringLiteral("SHA256SUMS.txt");
const qint64 kMaximumPatchBytes = 300LL * 1024LL * 1024LL;
const QString kNabraRevision = QStringLiteral("6e3e5475e92ca98371b7d7f4ef977811ed5a82bd");
const QString kNabraModelSha256 = QStringLiteral("cafb38ee0d39629c1e228fd7f120bb8dbec896342880f3ac8318cfc10e3f19ff");
const QString kNabraVoiceSha256 = QStringLiteral("129d447a7c9bdce1d5b6cb5ecb789bbfd9f427b7775131a97dfa5638583b3b92");
const QString kNabraModelFile = QStringLiteral("model_fp16.onnx");
const QString kNabraVoiceFile = QStringLiteral("af_msa.bin");

QString nabraModelDirectory() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
        .filePath("tts/models/nabra-7m");
}
QString sha256Hex(const QByteArray &bytes) {
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

QNetworkRequest makeRequest(const QUrl &url) {
    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("User-Agent", "VZ-Shorts-Maker-Updater");
    request.setRawHeader("X-GitHub-Api-Version", "2022-11-28");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    return request;
}

bool isTrustedReleaseAssetUrl(const QUrl &url) {
    return url.isValid() && url.scheme() == QStringLiteral("https") &&
           url.host().compare(QStringLiteral("github.com"), Qt::CaseInsensitive) == 0;
}

QString powershellApplyScript() {
    return QString::fromUtf8(R"PS(param(
    [Parameter(Mandatory=$true)][string]$PatchZip,
    [Parameter(Mandatory=$true)][string]$InstallDir,
    [Parameter(Mandatory=$true)][int]$ParentPid
)

$ErrorActionPreference = 'Stop'
$stage = Join-Path $env:TEMP ('VZ-Shorts-Update-' + [guid]::NewGuid().ToString('N'))
$backup = Join-Path $stage '.backup'
$changed = New-Object System.Collections.Generic.List[string]

function Show-UpdateError([string]$Message) {
    try {
        Add-Type -AssemblyName PresentationFramework
        [System.Windows.MessageBox]::Show(
            $Message, 'VZ Shorts Maker - Update',
            [System.Windows.MessageBoxButton]::OK,
            [System.Windows.MessageBoxImage]::Error
        ) | Out-Null
    } catch {
        Write-Error $Message
    }
}

try {
    try {
        Wait-Process -Id $ParentPid -Timeout 120 -ErrorAction Stop
    } catch {
        # The app may already have exited before this helper started.
    }

    if (-not (Test-Path -LiteralPath $PatchZip -PathType Leaf)) {
        throw 'The downloaded update archive is missing.'
    }

    New-Item -ItemType Directory -Path $stage -Force | Out-Null
    Expand-Archive -LiteralPath $PatchZip -DestinationPath $stage -Force

    $appPayload = Join-Path $stage 'vz-shorts.exe'
    if (-not (Test-Path -LiteralPath $appPayload -PathType Leaf)) {
        throw 'The update package does not contain vz-shorts.exe.'
    }
    foreach ($requiredFolder in @('styles', 'resources', 'licenses')) {
        if (-not (Test-Path -LiteralPath (Join-Path $stage $requiredFolder) -PathType Container)) {
            throw "The update package is incomplete: $requiredFolder is missing."
        }
    }

    $payloadFiles = @(Get-ChildItem -LiteralPath $stage -File -Recurse)
    if ($payloadFiles.Count -lt 4) {
        throw 'The update package is unexpectedly small.'
    }

    foreach ($file in $payloadFiles) {
        $relative = $file.FullName.Substring($stage.Length + 1)
        if ($relative -match '(^|\\)\.\.(\\|$)') {
            throw 'Unsafe relative path found in update package.'
        }
        if ($relative -notmatch '^(vz-shorts\.exe|LICENSE|styles\\[^\\]+\.json|resources\\[^\\]+|licenses\\[^\\]+)$') {
            throw "Unexpected file in update package: $relative"
        }
    }

    # Prompt for elevation only when the selected install directory is protected.
    try {
        $probe = Join-Path $InstallDir ('.vz-update-write-test-' + [guid]::NewGuid().ToString('N'))
        [IO.File]::WriteAllText($probe, 'VZ')
        Remove-Item -LiteralPath $probe -Force
    } catch {
        $arguments = '-NoProfile -NonInteractive -ExecutionPolicy Bypass -File "' +
            $PSCommandPath + '" -PatchZip "' + $PatchZip +
            '" -InstallDir "' + $InstallDir + '" -ParentPid ' + $ParentPid
        Start-Process -FilePath 'powershell.exe' -Verb RunAs -ArgumentList $arguments
        exit 0
    }

    New-Item -ItemType Directory -Path $backup -Force | Out-Null
    foreach ($file in $payloadFiles) {
        $relative = $file.FullName.Substring($stage.Length + 1)
        $destination = Join-Path $InstallDir $relative
        $destinationFolder = Split-Path -Parent $destination
        New-Item -ItemType Directory -Path $destinationFolder -Force | Out-Null

        $backupFile = Join-Path $backup $relative
        if (Test-Path -LiteralPath $destination -PathType Leaf) {
            $backupFolder = Split-Path -Parent $backupFile
            New-Item -ItemType Directory -Path $backupFolder -Force | Out-Null
            Copy-Item -LiteralPath $destination -Destination $backupFile -Force
        }
        Copy-Item -LiteralPath $file.FullName -Destination $destination -Force
        $changed.Add($destination)
    }

    $exe = Join-Path $InstallDir 'vz-shorts.exe'
    if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
        throw 'Updated application executable is missing after installation.'
    }

    Remove-Item -LiteralPath $stage -Recurse -Force
    if (Test-Path -LiteralPath $PatchZip) {
        Remove-Item -LiteralPath $PatchZip -Force
    }

    Start-Process -FilePath (Join-Path $env:WINDIR 'explorer.exe') -ArgumentList ('"' + $exe + '"')
} catch {
    $message = $_.Exception.Message
    foreach ($destination in $changed) {
        $relative = $destination.Substring($InstallDir.TrimEnd('\').Length).TrimStart('\')
        $backupFile = Join-Path $backup $relative
        if (Test-Path -LiteralPath $backupFile -PathType Leaf) {
            Copy-Item -LiteralPath $backupFile -Destination $destination -Force
        } elseif (Test-Path -LiteralPath $destination -PathType Leaf) {
            Remove-Item -LiteralPath $destination -Force
        }
    }
    Show-UpdateError ($message + [Environment]::NewLine + [Environment]::NewLine +
        'The update did not finish. Previous files were restored where possible.')
} finally {
    if (Test-Path -LiteralPath $stage) {
        Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
    }
}
)PS");
}
} // namespace

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent) {
    network_ = new QNetworkAccessManager(this);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("الإعدادات والخصوصية", this));

    auto *privacy = new QLabel(
        "لا يرسل البرنامج محتوى الفيديو أو بياناتك الشخصية. لا يتصل بالإنترنت "
        "إلا عند ضغطك على زر التحقق من التحديثات؛ وقتها يفحص إصدارات VZ المنشورة "
        "على GitHub. التحديثات الاختيارية تستبدل ملفات البرنامج والأنماط فقط، "
        "ولا تعيد تنزيل FFmpeg أو مكتبات Qt.",
        this);
    privacy->setWordWrap(true);
    layout->addWidget(privacy);

    auto *updates = new QGroupBox("تحديثات البرنامج", this);
    auto *updateLayout = new QVBoxLayout(updates);

    versionLabel_ = new QLabel(
        "الإصدار المثبت: " + QCoreApplication::applicationVersion(), updates);
    updateLayout->addWidget(versionLabel_);

    updateStatus_ = new QLabel("يمكنك البحث يدوياً عن تحديث جديد.", updates);
    updateStatus_->setWordWrap(true);
    updateLayout->addWidget(updateStatus_);

    auto *buttons = new QHBoxLayout;
    checkButton_ = new QPushButton("التحقق من التحديثات", updates);
    installButton_ = new QPushButton("تنزيل وتثبيت التحديث", updates);
    installButton_->setEnabled(false);
    buttons->addWidget(checkButton_);
    buttons->addWidget(installButton_);
    updateLayout->addLayout(buttons);
    layout->addWidget(updates);

    auto *voiceModels = new QGroupBox("محركات الصوت العربية", this);
    auto *voiceModelLayout = new QVBoxLayout(voiceModels);
    nabraModelStatus_ = new QLabel(voiceModels);
    nabraModelStatus_->setWordWrap(true);
    voiceModelLayout->addWidget(nabraModelStatus_);
    nabraModelProgress_ = new QProgressBar(voiceModels);
    nabraModelProgress_->setRange(0, 100);
    nabraModelProgress_->setValue(0);
    voiceModelLayout->addWidget(nabraModelProgress_);
    auto *voiceButtons = new QHBoxLayout;
    downloadNabraButton_ = new QPushButton("تنزيل صوت الفصحى Nabra (حوالي 16 MB)", voiceModels);
    cancelNabraButton_ = new QPushButton("إلغاء التنزيل", voiceModels);
    removeNabraButton_ = new QPushButton("حذف النموذج", voiceModels);
    cancelNabraButton_->setEnabled(false);
    voiceButtons->addWidget(downloadNabraButton_);
    voiceButtons->addWidget(cancelNabraButton_);
    voiceButtons->addWidget(removeNabraButton_);
    voiceModelLayout->addLayout(voiceButtons);
    auto *voiceInfo = new QLabel(
        "Nabra صوت فصحى عربي ثابت يعمل محلياً على المعالج بعد تنزيله مرة واحدة. "
        "اللهجات المصرية والعراقية ستضاف كمحركات مستقلة بعد اعتماد أوزانها وتراخيصها. "
        "لا يوجد Windows TTS ولا يتم إرسال النص أو الصوت إلى خادم خارجي. "
        "ملفات النموذج لا تُحذف عند تحديث البرنامج.",
        voiceModels);
    voiceInfo->setWordWrap(true);
    voiceModelLayout->addWidget(voiceInfo);
    layout->addWidget(voiceModels);
    updateNabraModelStatus();

    connect(downloadNabraButton_, &QPushButton::clicked,
            this, &SettingsPage::downloadNabraModel);
    connect(cancelNabraButton_, &QPushButton::clicked,
            this, &SettingsPage::cancelNabraDownload);
    connect(removeNabraButton_, &QPushButton::clicked,
            this, &SettingsPage::removeNabraModel);

    auto *backButton = new QPushButton("رجوع", this);
    layout->addWidget(backButton);
    layout->addStretch(1);

    connect(backButton, &QPushButton::clicked, this, &SettingsPage::back);
    connect(checkButton_, &QPushButton::clicked,
            this, &SettingsPage::checkForUpdates);
    connect(installButton_, &QPushButton::clicked,
            this, &SettingsPage::downloadAndInstallUpdate);
}


void SettingsPage::updateNabraModelStatus() {
    const QString dir = nabraModelDirectory();
    const QString modelPath = QDir(dir).filePath(kNabraModelFile);
    const QString voicePath = QDir(dir).filePath(kNabraVoiceFile);
    bool installed = false;
    QFile model(modelPath);
    QFile voice(voicePath);
    if (model.open(QIODevice::ReadOnly) && voice.open(QIODevice::ReadOnly)) {
        installed = sha256Hex(model.readAll()) == kNabraModelSha256 &&
                    sha256Hex(voice.readAll()) == kNabraVoiceSha256;
    }
    if (installed) {
        nabraModelStatus_->setText("Nabra-7M Distill مثبت وسليم — جاهز للتوليد دون اتصال.");
    } else if (QFileInfo::exists(modelPath) || QFileInfo::exists(voicePath)) {
        nabraModelStatus_->setText("ملفات Nabra موجودة لكنها غير مكتملة أو فشل فحص SHA256. أعد التنزيل.");
    } else {
        nabraModelStatus_->setText("صوت الفصحى غير مثبت. التنزيل اختياري ويحدث عند ضغط الزر فقط.");
    }
    if (!nabraReply_) {
        downloadNabraButton_->setEnabled(!installed);
        removeNabraButton_->setEnabled(installed || QFileInfo::exists(modelPath) || QFileInfo::exists(voicePath));
        cancelNabraButton_->setEnabled(false);
    }
}

void SettingsPage::downloadNabraModel() {
    if (nabraReply_)
        return;
    nabraAssetIndex_ = 0;
    nabraCancelRequested_ = false;
    nabraDownloadBytes_.clear();
    nabraModelProgress_->setValue(0);
    downloadNabraButton_->setEnabled(false);
    removeNabraButton_->setEnabled(false);
    cancelNabraButton_->setEnabled(true);
    downloadNextNabraFile();
}

void SettingsPage::downloadNextNabraFile() {
    struct Asset { QString file; QString url; QString digest; qint64 maxBytes; };
    const Asset assets[] = {
        {kNabraModelFile,
         "https://huggingface.co/oddadmix/Nabra-7M-Distill-ONNX/resolve/" + kNabraRevision + "/onnx/model_fp16.onnx",
         kNabraModelSha256, 24LL * 1024LL * 1024LL},
        {kNabraVoiceFile,
         "https://huggingface.co/oddadmix/Nabra-7M-Distill-ONNX/resolve/" + kNabraRevision + "/voices/af_msa.bin",
         kNabraVoiceSha256, 2LL * 1024LL * 1024LL}
    };
    if (nabraAssetIndex_ >= 2) {
        nabraReply_ = nullptr;
        nabraDownloadBytes_.clear();
        nabraModelProgress_->setValue(100);
        cancelNabraButton_->setEnabled(false);
        updateNabraModelStatus();
        return;
    }

    const Asset asset = assets[nabraAssetIndex_];
    nabraDownloadBytes_.clear();
    nabraModelStatus_->setText("تنزيل ملف " + QString::number(nabraAssetIndex_ + 1) +
                               " من 2: " + asset.file + " — يجري التحقق من SHA256.");
    QNetworkRequest request{QUrl(asset.url)};
    request.setRawHeader("User-Agent", "VZ-Shorts-Maker-Nabra-Model-Manager");
    request.setRawHeader("Accept", "application/octet-stream");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = network_->get(request);
    nabraReply_ = reply;

    connect(reply, &QNetworkReply::downloadProgress, this,
            [this](qint64 received, qint64 total) {
        if (total > 0)
            nabraModelProgress_->setValue(static_cast<int>(received * 100 / total));
    });
    connect(reply, &QIODevice::readyRead, this, [this, reply, asset] {
        nabraDownloadBytes_.append(reply->readAll());
        if (nabraDownloadBytes_.size() > asset.maxBytes)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, asset] {
        nabraDownloadBytes_.append(reply->readAll());
        const auto networkError = reply->error();
        const QString networkMessage = reply->errorString();
        reply->deleteLater();
        if (nabraReply_ == reply)
            nabraReply_ = nullptr;
        if (nabraCancelRequested_ || networkError == QNetworkReply::OperationCanceledError) {
            nabraDownloadBytes_.clear();
            nabraModelStatus_->setText("تم إلغاء تنزيل نموذج الصوت. لم يتم تثبيت الملف غير المكتمل.");
            nabraCancelRequested_ = false;
            updateNabraModelStatus();
            return;
        }
        if (networkError != QNetworkReply::NoError) {
            nabraDownloadBytes_.clear();
            nabraModelStatus_->setText("فشل تنزيل نموذج Nabra: " + networkMessage);
            updateNabraModelStatus();
            return;
        }
        if (nabraDownloadBytes_.isEmpty() || nabraDownloadBytes_.size() > asset.maxBytes) {
            nabraDownloadBytes_.clear();
            nabraModelStatus_->setText("حجم ملف Nabra غير مقبول. لم يتم حفظه.");
            updateNabraModelStatus();
            return;
        }
        if (sha256Hex(nabraDownloadBytes_) != asset.digest) {
            nabraDownloadBytes_.clear();
            nabraModelStatus_->setText("فشل التحقق الأمني من نموذج Nabra (SHA256). لم يتم حفظ الملف.");
            updateNabraModelStatus();
            return;
        }
        const QString dir = nabraModelDirectory();
        if (!QDir().mkpath(dir)) {
            nabraDownloadBytes_.clear();
            nabraModelStatus_->setText("تعذر إنشاء مجلد نموذج الصوت داخل بيانات المستخدم.");
            updateNabraModelStatus();
            return;
        }
        QSaveFile output(QDir(dir).filePath(asset.file));
        if (!output.open(QIODevice::WriteOnly) ||
            output.write(nabraDownloadBytes_) != nabraDownloadBytes_.size() ||
            !output.commit()) {
            nabraDownloadBytes_.clear();
            nabraModelStatus_->setText("تعذر حفظ نموذج Nabra بعد التحقق من سلامته.");
            updateNabraModelStatus();
            return;
        }
        nabraDownloadBytes_.clear();
        ++nabraAssetIndex_;
        nabraModelProgress_->setValue(nabraAssetIndex_ == 1 ? 50 : 100);
        downloadNextNabraFile();
    });
}

void SettingsPage::cancelNabraDownload() {
    if (!nabraReply_)
        return;
    nabraCancelRequested_ = true;
    nabraReply_->abort();
}

void SettingsPage::removeNabraModel() {
    const auto answer = QMessageBox::question(
        this, "حذف نموذج الصوت",
        "هل تريد حذف ملفات نموذج Nabra من هذا الجهاز؟ لن يؤثر ذلك على الفيديوهات التي أنشأتها.",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    const QString dir = nabraModelDirectory();
    QFile::remove(QDir(dir).filePath(kNabraModelFile));
    QFile::remove(QDir(dir).filePath(kNabraVoiceFile));
    QDir().rmdir(dir);
    nabraModelProgress_->setValue(0);
    updateNabraModelStatus();
}

void SettingsPage::setUpdateBusy(bool busy) {
    checkButton_->setEnabled(!busy);
    installButton_->setEnabled(!busy && !patchUrl_.isEmpty() &&
                               !patchSha256_.isEmpty());
}

void SettingsPage::checkForUpdates() {
    if (checking_ || downloading_)
        return;

    checking_ = true;
    patchUrl_.clear();
    patchSha256_.clear();
    availableVersion_.clear();
    installButton_->setEnabled(false);
    checkButton_->setEnabled(false);
    updateStatus_->setText("جارٍ التحقق من وجود إصدار جديد...");

    auto *reply = network_->get(makeRequest(QUrl(kLatestReleaseApi)));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        const QByteArray payload = reply->readAll();
        const auto networkError = reply->error();
        const QString networkMessage = reply->errorString();
        reply->deleteLater();
        checking_ = false;
        checkButton_->setEnabled(true);

        if (networkError != QNetworkReply::NoError) {
            const int httpStatus =
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (httpStatus == 404) {
                updateStatus_->setText(
                    "لم يتم نشر إصدار مستقر للتحديثات بعد. ستظهر التحديثات هنا "
                    "بعد نشر أول إصدار رسمي.");
            } else {
                updateStatus_->setText("تعذر الوصول إلى خادم التحديثات: " + networkMessage);
            }
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            updateStatus_->setText("استجابة خادم التحديثات غير صالحة.");
            return;
        }

        const QJsonObject release = document.object();
        if (release.value("draft").toBool(true) ||
            release.value("prerelease").toBool(true)) {
            updateStatus_->setText("لا يوجد إصدار مستقر منشور للتحديث حالياً.");
            return;
        }

        QString remoteVersion = release.value("tag_name").toString();
        if (remoteVersion.startsWith('v', Qt::CaseInsensitive))
            remoteVersion.remove(0, 1);
        const QVersionNumber latest = QVersionNumber::fromString(remoteVersion);
        const QVersionNumber current =
            QVersionNumber::fromString(QCoreApplication::applicationVersion());

        if (latest.isNull() || current.isNull()) {
            updateStatus_->setText("تعذر قراءة رقم إصدار البرنامج أو الإصدار المنشور.");
            return;
        }
        if (QVersionNumber::compare(latest, current) <= 0) {
            updateStatus_->setText("أنت تستخدم أحدث إصدار مستقر (" +
                                   QCoreApplication::applicationVersion() + ").");
            return;
        }

        QString patchUrl;
        QString checksumsUrl;
        const QJsonArray assets = release.value("assets").toArray();
        for (const auto &assetValue : assets) {
            const auto asset = assetValue.toObject();
            const QString name = asset.value("name").toString();
            const QUrl url(asset.value("browser_download_url").toString());
            if (!isTrustedReleaseAssetUrl(url))
                continue;
            if (name == kPatchName)
                patchUrl = url.toString();
            else if (name == kChecksumsName)
                checksumsUrl = url.toString();
        }

        if (patchUrl.isEmpty() || checksumsUrl.isEmpty()) {
            updateStatus_->setText(
                "الإصدار " + remoteVersion +
                " متوفر، لكن حزمة التحديث الجزئي أو ملف SHA256 غير موجودين. "
                "استخدم Setup الكامل لهذا الإصدار.");
            return;
        }

        availableVersion_ = remoteVersion;
        patchUrl_ = patchUrl;
        updateStatus_->setText(
            "يتوفر تحديث " + remoteVersion +
            ". جارٍ التحقق من بصمة حزمة التحديث قبل إتاحتها...");

        auto *checksumReply = network_->get(makeRequest(QUrl(checksumsUrl)));
        connect(checksumReply, &QNetworkReply::finished, this,
                [this, checksumReply, remoteVersion] {
            const QByteArray checksums = checksumReply->readAll();
            const auto checksumError = checksumReply->error();
            const QString checksumMessage = checksumReply->errorString();
            checksumReply->deleteLater();

            if (checksumError != QNetworkReply::NoError) {
                patchUrl_.clear();
                updateStatus_->setText(
                    "تعذر تنزيل ملف التحقق من التحديث: " + checksumMessage);
                return;
            }

            const QRegularExpression expression(
                QStringLiteral("^([A-Fa-f0-9]{64})\\s+\\*?VZ-Shorts-Maker-Update\\.zip\\s*$"),
                QRegularExpression::MultilineOption);
            const auto match = expression.match(QString::fromUtf8(checksums));
            if (!match.hasMatch()) {
                patchUrl_.clear();
                updateStatus_->setText(
                    "ملف SHA256 لا يحتوي على بصمة حزمة التحديث الجزئي.");
                return;
            }

            patchSha256_ = match.captured(1).toLower();
            updateStatus_->setText(
                "تحديث " + remoteVersion +
                " جاهز. سيتم تنزيل ملفات البرنامج المتغيرة فقط، دون FFmpeg أو Qt.");
            installButton_->setEnabled(true);
        });
    });
}

void SettingsPage::downloadAndInstallUpdate() {
    if (downloading_ || patchUrl_.isEmpty() || patchSha256_.isEmpty())
        return;

    downloading_ = true;
    setUpdateBusy(true);
    updateStatus_->setText("جارٍ تنزيل حزمة التحديث الجزئي...");

    auto *reply = network_->get(makeRequest(QUrl(patchUrl_)));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        const QByteArray data = reply->readAll();
        const auto networkError = reply->error();
        const QString networkMessage = reply->errorString();
        reply->deleteLater();

        if (networkError != QNetworkReply::NoError) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText("فشل تنزيل التحديث: " + networkMessage);
            return;
        }
        if (data.isEmpty() || data.size() > kMaximumPatchBytes) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText("حجم حزمة التحديث غير مقبول.");
            return;
        }

        const QByteArray actualHash =
            QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
        if (QString::fromLatin1(actualHash).compare(
                patchSha256_, Qt::CaseInsensitive) != 0) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText(
                "فشل التحقق الأمني: بصمة التحديث لا تطابق SHA256 المنشور. لم يتم تثبيت أي ملف.");
            return;
        }

        const QString dataDir =
            QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        const QString updateDir = QDir(dataDir).filePath("updates");
        if (!QDir().mkpath(updateDir)) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText("تعذر إنشاء مجلد تحديث محلي.");
            return;
        }

        const QString patchPath = QDir(updateDir).filePath(kPatchName);
        QSaveFile patchFile(patchPath);
        if (!patchFile.open(QIODevice::WriteOnly) ||
            patchFile.write(data) != data.size() || !patchFile.commit()) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText("تعذر حفظ حزمة التحديث بعد تنزيلها.");
            return;
        }

        const QString scriptPath = QDir(updateDir).filePath("apply-update.ps1");
        QSaveFile scriptFile(scriptPath);
        const QByteArray script = powershellApplyScript().toUtf8();
        if (!scriptFile.open(QIODevice::WriteOnly) ||
            scriptFile.write(script) != script.size() || !scriptFile.commit()) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText("تعذر تجهيز أداة تثبيت التحديث.");
            return;
        }

        const QString powershell = QStandardPaths::findExecutable("powershell.exe");
        if (powershell.isEmpty()) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText("لم يتم العثور على Windows PowerShell.");
            return;
        }

        const QString installDir = QCoreApplication::applicationDirPath();
        const QStringList arguments = {
            "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass",
            "-File", scriptPath,
            "-PatchZip", patchPath,
            "-InstallDir", installDir,
            "-ParentPid", QString::number(QCoreApplication::applicationPid())
        };

        if (!QProcess::startDetached(powershell, arguments, updateDir)) {
            downloading_ = false;
            setUpdateBusy(false);
            updateStatus_->setText("تعذر تشغيل أداة تثبيت التحديث.");
            return;
        }

        QMessageBox::information(
            this, "تحديث VZ Shorts Maker",
            "تم تنزيل التحديث والتحقق من سلامته. سيُغلق البرنامج الآن لتثبيت "
            "الملفات المحدّثة فقط، ثم سيُعاد تشغيله تلقائياً. قد يطلب Windows "
            "صلاحية المسؤول إذا كان البرنامج مثبتاً داخل Program Files.");
        QCoreApplication::quit();
    });
}

} // namespace VZ
