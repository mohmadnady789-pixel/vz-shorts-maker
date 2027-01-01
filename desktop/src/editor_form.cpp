#include "editor_form.hpp"
#include "render_worker.hpp"
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDir>
namespace VZ{EditorForm::EditorForm(const QString&s,QWidget*p):QWidget(p),styles_(s){
 auto*v=new QVBoxLayout(this);auto*h=new QLabel("إعداد الفيديو",this);h->setObjectName("title");v->addWidget(h);auto*f=new QFormLayout;
 style_=new QComboBox(this);for(auto x:QDir(s).entryList({"*.json"},QDir::Files,QDir::Name))style_->addItem(x.left(x.size()-5),x.left(x.size()-5));
 title_=new QLineEdit(this);desc_=new QTextEdit(this);desc_->setMinimumHeight(110);voiceMode_=new QComboBox(this);voiceMode_->addItem("الصوت العربي المجاني (Windows محلي)","sapi");voiceMode_->addItem("ملف WAV من جهازي","wav");voiceMode_->addItem("صوتي (My Voice — اختياري، غير متاح في Lite)","my_voice");
 voice_=new QLineEdit(this);auto*vb=new QPushButton("اختيار WAV",this);auto*vr=new QWidget(this);auto*vl=new QHBoxLayout(vr);vl->setContentsMargins(0,0,0,0);vl->addWidget(voice_);vl->addWidget(vb);
 output_=new QLineEdit(QDir::homePath()+"/Videos/vz-output.mp4",this);auto*ob=new QPushButton("حفظ باسم",this);auto*orow=new QWidget(this);auto*ol=new QHBoxLayout(orow);ol->setContentsMargins(0,0,0,0);ol->addWidget(output_);ol->addWidget(ob);
 f->addRow("النمط",style_);f->addRow("العنوان",title_);f->addRow("الوصف",desc_);f->addRow("الصوت",voiceMode_);f->addRow("ملف WAV",vr);f->addRow("الإخراج",orow);v->addLayout(f);
 auto*n=new QLabel("الصوت المجاني يستخدم صوتاً عربياً مثبتاً في Windows دون اتصال. ميزة صوتي (My Voice) اختيارية وموقوفة افتراضياً. لا يتم إنشاء ملف شخصي أو حفظ تسجيل في Lite حتى اعتماد الموافقة والمحرك المحلي والتشفير.",this);n->setWordWrap(true);v->addWidget(n);state_=new QLabel("جاهز",this);v->addWidget(state_);
 auto*row=new QHBoxLayout;auto*run=new QPushButton("إنشاء الفيديو",this);auto*cancel=new QPushButton("إلغاء",this);cancel->setEnabled(false);row->addWidget(run);row->addWidget(cancel);v->addLayout(row);
 connect(vb,&QPushButton::clicked,this,[this]{auto p=QFileDialog::getOpenFileName(this,"ملف WAV",{},"WAV (*.wav)");if(!p.isEmpty())voice_->setText(p);});
 connect(ob,&QPushButton::clicked,this,[this]{auto p=QFileDialog::getSaveFileName(this,"حفظ MP4",output_->text(),"MP4 (*.mp4)");if(!p.isEmpty())output_->setText(p);});
 connect(voiceMode_,&QComboBox::currentIndexChanged,this,[this]{voice_->setEnabled(voiceMode_->currentData()=="wav");});voice_->setEnabled(false);
 connect(run,&QPushButton::clicked,this,[this,run,cancel]{if(title_->text().trimmed().isEmpty()||desc_->toPlainText().trimmed().isEmpty()){QMessageBox::information(this,"بيانات ناقصة","أدخل العنوان والوصف.");return;}auto mode=voiceMode_->currentData().toString();if(mode=="my_voice"){QMessageBox::information(this,"صوتي","ميزة صوتي (My Voice) غير متاحة في Lite بعد. لم يتم اعتماد محركها أو تخزين ملفات شخصية بعد. اختر الصوت المجاني أو WAV.");return;}if(mode=="wav"&&!QFileInfo::exists(voice_->text())){QMessageBox::warning(this,"WAV","اختر ملف WAV صالحاً.");return;}if(worker_){worker_->wait();delete worker_;}RenderRequest r{title_->text(),desc_->toPlainText(),style_->currentData().toString(),styles_,output_->text(),mode,voice_->text()};worker_=new RenderWorker(r,this);connect(worker_,&RenderWorker::progress,state_,&QLabel::setText);connect(worker_,&RenderWorker::succeeded,this,[this,run,cancel](const QString&p){run->setEnabled(true);cancel->setEnabled(false);emit finished(p);});connect(worker_,&RenderWorker::failed,this,[this,run,cancel](const QString&e){run->setEnabled(true);cancel->setEnabled(false);emit failed(e);});connect(cancel,&QPushButton::clicked,worker_,&RenderWorker::cancel);run->setEnabled(false);cancel->setEnabled(true);worker_->start();});
}EditorForm::~EditorForm(){if(worker_){worker_->cancel();worker_->wait();}}void EditorForm::setStyle(const QString&id){int i=style_->findData(id);if(i>=0)style_->setCurrentIndex(i);}}
