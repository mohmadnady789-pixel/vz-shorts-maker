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
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QPixmap>
#include <QFont>
#include <QMenuBar>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QToolBar>
namespace VZ{MainWindow::MainWindow(QWidget*p):QMainWindow(p){
 setWindowTitle("VZ Shorts Maker");setMinimumSize(980,680);
 QPixmap iconPixmap(128,128);iconPixmap.fill(Qt::transparent);QPainter painter(&iconPixmap);painter.setRenderHint(QPainter::Antialiasing);
 QPainterPath tile;tile.addRoundedRect(QRectF(6,6,116,116),26,26);QLinearGradient gradient(0,0,128,128);gradient.setColorAt(0,QColor("#315efb"));gradient.setColorAt(1,QColor("#183cae"));painter.setPen(Qt::NoPen);painter.setBrush(gradient);painter.drawPath(tile);
 QPainterPath mark;mark.moveTo(29,30);mark.lineTo(47,30);mark.lineTo(64,77);mark.lineTo(81,30);mark.lineTo(99,30);mark.lineTo(73,99);mark.lineTo(56,99);mark.closeSubpath();painter.setBrush(Qt::white);painter.drawPath(mark);
 QPainterPath play;play.moveTo(83,68);play.lineTo(104,83);play.lineTo(83,98);play.closeSubpath();painter.setBrush(QColor("#8ee3ff"));painter.drawPath(play);painter.end();setWindowIcon(QIcon(iconPixmap));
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
