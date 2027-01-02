#pragma once

#include <QWidget>
#include <QString>
#include <QByteArray>

class QLabel;
class QPushButton;
class QProgressBar;
class QNetworkAccessManager;
class QNetworkReply;

namespace VZ {

class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);

signals:
    void back();

private:
    void checkForUpdates();
    void downloadAndInstallUpdate();
    void setUpdateBusy(bool busy);
    void updateNabraModelStatus();
    void downloadNabraModel();
    void downloadNextNabraFile();
    void cancelNabraDownload();
    void removeNabraModel();

    QNetworkAccessManager *network_ = nullptr;
    QLabel *versionLabel_ = nullptr;
    QLabel *updateStatus_ = nullptr;
    QPushButton *checkButton_ = nullptr;
    QPushButton *installButton_ = nullptr;

    QString availableVersion_;
    QString patchUrl_;
    QString patchSha256_;
    bool checking_ = false;
    bool downloading_ = false;

    QLabel *nabraModelStatus_ = nullptr;
    QProgressBar *nabraModelProgress_ = nullptr;
    QPushButton *downloadNabraButton_ = nullptr;
    QPushButton *cancelNabraButton_ = nullptr;
    QPushButton *removeNabraButton_ = nullptr;
    QNetworkReply *nabraReply_ = nullptr;
    QByteArray nabraDownloadBytes_;
    int nabraAssetIndex_ = 0;
    bool nabraCancelRequested_ = false;
};

} // namespace VZ
