#pragma once
#include <QMainWindow>
class QLabel;
namespace VZ {
class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent=nullptr);
};
}
