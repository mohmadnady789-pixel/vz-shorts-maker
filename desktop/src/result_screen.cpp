#include "result_screen.hpp"
#include <QDesktopServices>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
namespace VZ{ResultScreen::ResultScreen(QWidget*p):QWidget(p){auto*v=new QVBoxLayout(this);label_=new QLabel("تم إنشاء الفيديو",this);label_->setWordWrap(true);v->addWidget(label_);auto*o=new QPushButton("فتح مجلد الفيديو",this);auto*b=new QPushButton("العودة للأنماط",this);v->addWidget(o);v->addWidget(b);connect(o,&QPushButton::clicked,this,[this]{if(QFileInfo::exists(path_))QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path_).absolutePath()));});connect(b,&QPushButton::clicked,this,&ResultScreen::back);}void ResultScreen::setPath(const QString&p){path_=p;label_->setText("تم حفظ الفيديو في:\n"+QFileInfo(p).absoluteFilePath());}}
