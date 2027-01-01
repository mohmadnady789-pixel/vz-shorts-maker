#pragma once
#include <QWidget>
namespace VZ{class SettingsPage:public QWidget{Q_OBJECT public:explicit SettingsPage(QWidget*p=nullptr);signals:void back();};}
