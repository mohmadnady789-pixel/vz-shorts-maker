#include "style_gallery.hpp"
#include "vz/style_pack.hpp"
#include <QDir>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
namespace VZ{StyleGallery::StyleGallery(const QString&d,QWidget*p):QWidget(p),dir_(d){
 auto*v=new QVBoxLayout(this);auto*h=new QLabel("اختر نمط الفيديو",this);h->setObjectName("title");v->addWidget(h);auto*r=new QHBoxLayout;list_=new QListWidget(this);info_=new QLabel("اختر نمطاً",this);info_->setWordWrap(true);r->addWidget(list_,2);r->addWidget(info_,3);v->addLayout(r);auto*b=new QPushButton("استخدام النمط",this);v->addWidget(b);
 for(const auto&f:QDir(dir_).entryList({"*.json"},QDir::Files,QDir::Name)){QString id=f.left(f.size()-5);vz::StylePack p;std::string e;if(vz::loadStylePackFile((dir_+"/"+f).toStdString(),&p,&e)){auto*i=new QListWidgetItem(QString::fromStdString(p.name),list_);i->setData(Qt::UserRole,id);}}
 connect(list_,&QListWidget::currentRowChanged,this,[this](int){if(!list_->currentItem())return;auto id=list_->currentItem()->data(Qt::UserRole).toString();vz::StylePack p;std::string e;if(vz::loadStylePackFile((dir_+"/"+id+".json").toStdString(),&p,&e))info_->setText(QString::fromStdString(p.name)+QString("\n%1–%2 ثانية • %3–%4 مشاهد").arg(p.duration_min_sec).arg(p.duration_max_sec).arg(p.min_scenes).arg(p.max_scenes));});
 connect(b,&QPushButton::clicked,this,[this]{if(list_->currentItem())emit styleChosen(list_->currentItem()->data(Qt::UserRole).toString());});if(list_->count())list_->setCurrentRow(0);
}}
