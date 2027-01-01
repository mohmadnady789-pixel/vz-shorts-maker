#include "settings.hpp"
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
namespace VZ{SettingsPage::SettingsPage(QWidget*p):QWidget(p){auto*v=new QVBoxLayout(this);v->addWidget(new QLabel("الإعدادات والخصوصية",this));auto*l=new QLabel("الصوت المجاني: Windows SAPI محلي عند وجود صوت عربي.\nصوتي: إيقاف افتراضي، ولا تنشأ ملفات شخصية في Lite.\nلا اتصالات خارجية ولا تنزيل تلقائي للنماذج.",this);l->setWordWrap(true);v->addWidget(l);auto*b=new QPushButton("رجوع",this);v->addWidget(b);connect(b,&QPushButton::clicked,this,&SettingsPage::back);}}
