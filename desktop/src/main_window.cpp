#include "main_window.hpp"
#include "style_gallery.hpp"
#include "editor_form.hpp"
#include "result_screen.hpp"
#include "settings.hpp"
#include "about_licenses.hpp"
#include <QApplication>
#include <QAction>
#include <QCoreApplication>
#include <QFile>
#include <QFontDatabase>
#include <QIcon>
#include <QFont>
#include <QMenuBar>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QToolBar>
namespace VZ{MainWindow::MainWindow(QWidget*p):QMainWindow(p){
 setWindowTitle("VZ Shorts Maker");setMinimumSize(980,680);setWindowIcon(QIcon(":/vz/vz-mark.svg"));
 const int fontId=QFontDatabase::addApplicationFont(":/vz/NotoSansArabic[wdth,wght].ttf");
 if(fontId>=0){const auto families=QFontDatabase::applicationFontFamilies(fontId);if(!families.isEmpty())qApp->setFont(QFont(families.first()));}
 QFile qss(QCoreApplication::applicationDirPath()+"/resources/dark.qss");if(qss.open(QIODevice::ReadOnly))qApp->setStyleSheet(QString::fromUtf8(qss.readAll()));
 auto*bar=addToolBar("VZ");auto*a=bar->addAction("الأنماط");auto*s=bar->addAction("الإعدادات");auto*h=menuBar()->addMenu("مساعدة")->addAction("التراخيص");
 stack_=new QStackedWidget(this);gallery_=new StyleGallery(QCoreApplication::applicationDirPath()+"/styles",stack_);editor_=new EditorForm(QCoreApplication::applicationDirPath()+"/styles",stack_);result_=new ResultScreen(stack_);settings_=new SettingsPage(stack_);
 stack_->addWidget(gallery_);stack_->addWidget(editor_);stack_->addWidget(result_);stack_->addWidget(settings_);setCentralWidget(stack_);statusBar()->showMessage("بدون موسيقى • صوت + مؤثرات إجرائية فقط");
 connect(a,&QAction::triggered,this,[this]{stack_->setCurrentWidget(gallery_);});connect(s,&QAction::triggered,this,[this]{stack_->setCurrentWidget(settings_);});connect(h,&QAction::triggered,this,[this]{AboutLicenses::show(this);});
 connect(gallery_,&StyleGallery::styleChosen,this,[this](const QString&id){editor_->setStyle(id);stack_->setCurrentWidget(editor_);});
 connect(editor_,&EditorForm::finished,this,[this](const QString&p){result_->setPath(p);stack_->setCurrentWidget(result_);});
 connect(editor_,&EditorForm::failed,this,[this](const QString&e){QMessageBox::warning(this,"تعذر التصيير",e);});
 connect(result_,&ResultScreen::back,this,[this]{stack_->setCurrentWidget(gallery_);});connect(settings_,&SettingsPage::back,this,[this]{stack_->setCurrentWidget(gallery_);});stack_->setCurrentWidget(gallery_);
}}
