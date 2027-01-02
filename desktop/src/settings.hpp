#pragma once

#include <QWidget>
#include <QString>

class QLabel;
class QPushButton;
class QNetworkAccessManager;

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
};

} // namespace VZ
