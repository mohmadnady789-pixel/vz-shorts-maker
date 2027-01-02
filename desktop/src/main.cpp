#include "main_window.hpp"
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>

#ifndef VZ_APP_VERSION
#define VZ_APP_VERSION "0.1.0"
#endif

int main(int argc,char **argv){
 if(argc>1&&QString::fromLocal8Bit(argv[1])=="--self-test")return 0;
 if(argc>1&&QString::fromLocal8Bit(argv[1])=="--verify-install"){
  const QString appDir=QFileInfo(QString::fromLocal8Bit(argv[0])).absolutePath();
  QString ff=appDir+"/ffmpeg/bin/ffmpeg.exe";
  if(!QFileInfo::exists(ff))ff=QStandardPaths::findExecutable("ffmpeg");
  QTextStream err(stderr);
  if(ff.isEmpty()||!QFileInfo::exists(ff)){
   err<<"Install verification failed: bundled FFmpeg is missing. Expected: "<<appDir<<"/ffmpeg/bin/ffmpeg.exe\n";
   return 10;
  }
  auto runFfmpeg=[&](const QStringList &args,QByteArray *output,const QString &check)->bool{
   QProcess p;
   p.setProgram(ff);
   p.setArguments(args);
   p.setWorkingDirectory(QFileInfo(ff).absolutePath());
   p.start(QIODevice::ReadOnly);
   if(!p.waitForStarted(10000)){
    err<<"Install verification failed ("<<check<<"): could not start "<<ff<<" : "<<p.errorString()<<"\n";
    return false;
   }
   if(!p.waitForFinished(30000)){
    p.kill();
    p.waitForFinished();
    err<<"Install verification failed ("<<check<<"): FFmpeg timed out: "<<ff<<"\n";
    return false;
   }
   const QByteArray stdoutData=p.readAllStandardOutput();
   const QByteArray stderrData=p.readAllStandardError();
   if(output)*output=stdoutData+"\n"+stderrData;
   if(p.exitStatus()!=QProcess::NormalExit||p.exitCode()!=0){
    err<<"Install verification failed ("<<check<<"): FFmpeg exit "<<p.exitCode()
       <<", status "<<(p.exitStatus()==QProcess::NormalExit?"normal":"crashed")
       <<", process error "<<p.errorString()<<"\n"
       <<"FFmpeg output:\n"<<stdoutData<<"\n"<<stderrData<<"\n";
    return false;
   }
   return true;
  };
  QByteArray encoders;
  if(!runFfmpeg({"-hide_banner","-encoders"},&encoders,"encoders"))return 10;
  if(!encoders.contains("libopenh264")){
   err<<"Install verification failed: libopenh264 encoder is missing. FFmpeg encoder output:\n"<<encoders<<"\n";
   return 11;
  }
  QByteArray filters;
  if(!runFfmpeg({"-hide_banner","-filters"},&filters,"filters"))return 10;
  if(!filters.contains("drawtext")){
   err<<"Install verification failed: drawtext filter is missing. FFmpeg filter output:\n"<<filters<<"\n";
   return 12;
  }
  QTextStream(stdout)<<"Install verification: PASS\n";
  return 0;
 }
 QApplication app(argc,argv);
 QCoreApplication::setOrganizationName("VZID");
 QCoreApplication::setApplicationName("VZ Shorts Maker");
 QCoreApplication::setApplicationVersion(QStringLiteral(VZ_APP_VERSION));
 VZ::MainWindow w;w.show();return app.exec();
}
