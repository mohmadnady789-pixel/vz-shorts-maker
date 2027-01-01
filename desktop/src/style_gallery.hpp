#pragma once
#include <QWidget>
class QListWidget;class QLabel;
namespace VZ{class StyleGallery:public QWidget{Q_OBJECT public:explicit StyleGallery(const QString&dir,QWidget*p=nullptr);signals:void styleChosen(const QString&id);private:QString dir_;QListWidget*list_=nullptr;QLabel*info_=nullptr;};}
