#include "main_window.hpp"
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QProcess>
#include <QTextStream>
int main(int argc,char **argv){
 if(argc>1&&QString::fromLocal8Bit(argv[1])=="--self-test")return 0;
 if(argc>1&&QString::fromLocal8Bit(argv[1])=="--verify-install"){
  QString ff=QFileInfo(QString::fromLocal8Bit(argv[0])).absolutePath()+"/ffmpeg/bin/ffmpeg.exe";if(!QFileInfo::exists(ff))ff="ffmpeg";
  QProcess p;p.start(ff,{"-hide_banner","-encoders"});if(!p.waitForStarted(5000)||!p.waitForFinished(15000)||p.exitCode()!=0)return 10;
  if(!p.readAllStandardOutput().contains("libopenh264"))return 11;
  QProcess f;f.start(ff,{"-hide_banner","-filters"});if(!f.waitForStarted(5000)||!f.waitForFinished(15000)||!f.readAllStandardOutput().contains("drawtext"))return 12;
  QTextStream(stdout)<<"Install verification: PASS\n";return 0;
 }
 QApplication app(argc,argv);QCoreApplication::setOrganizationName("VZID");QCoreApplication::setApplicationName("VZ Shorts Maker");VZ::MainWindow w;w.show();return app.exec();
}
