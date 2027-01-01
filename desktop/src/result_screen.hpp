#pragma once
#include <QWidget>
class QLabel;
namespace VZ{class ResultScreen:public QWidget{Q_OBJECT public:explicit ResultScreen(QWidget*p=nullptr);void setPath(const QString&p);signals:void back();private:QString path_;QLabel*label_=nullptr;};}
