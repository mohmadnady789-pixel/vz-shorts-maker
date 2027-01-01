#include "render_worker.hpp"
#include "vz/fallback_planner.hpp"
#include "vz/renderer.hpp"
#include "vz/style_pack.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryFile>
#include <QUuid>
#include <exception>
#include <utility>
namespace VZ{RenderWorker::RenderWorker(RenderRequest r,QObject*p):QThread(p),r_(std::move(r)){}void RenderWorker::cancel(){stop_=true;requestInterruption();}
void RenderWorker::run(){try{
 vz::StylePack style;std::string error;if(!vz::loadStylePackFile((r_.stylesDir+"/"+r_.styleId+".json").toStdString(),&style,&error)){emit failed(QString::fromStdString(error));return;}
 vz::ScenePlan plan;bool fb=false;emit progress("تخطيط المشاهد...");if(!vz::createValidatedPlan(r_.title.toStdString(),r_.description.toStdString(),style,{},&plan,&fb,&error)){emit failed(QString::fromStdString(error));return;}if(stop_){emit failed("تم الإلغاء.");return;}
 QString voice=r_.voiceWavPath,temp;
 if(r_.voiceMode=="sapi"){
#ifdef Q_OS_WIN
 emit progress("توليد الصوت العربي محلياً...");temp=QDir::tempPath()+"/vz-sapi-"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".wav";QTemporaryFile ps(QDir::tempPath()+"/vz-sapi-XXXXXX.ps1");if(!ps.open()){emit failed("تعذر إنشاء ملف TTS مؤقت.");return;}
 ps.write(R"PS(param([string]$Text,[string]$Output)
Add-Type -AssemblyName System.Speech
$s=New-Object System.Speech.Synthesis.SpeechSynthesizer
$v=$s.GetInstalledVoices()|Where-Object{$_.Enabled -and $_.VoiceInfo.Culture.Name -like 'ar*'}|Select-Object -First 1
if($null -eq $v){throw 'No installed Arabic Windows speech voice. Install Arabic voice in Windows Settings.'}
$s.SelectVoice($v.VoiceInfo.Name);$s.SetOutputToWaveFile($Output);$s.Speak($Text);$s.SetOutputToNull();$s.Dispose()
)PS");ps.flush();const QString psFile=ps.fileName();ps.close();QProcess t;t.start("powershell.exe",{"-NoProfile","-NonInteractive","-ExecutionPolicy","Bypass","-File",psFile,"-Text",r_.title+". "+r_.description,"-Output",temp});
 if(!t.waitForStarted(5000)){emit failed("تعذر تشغيل محرك الصوت المحلي.");return;}while(!t.waitForFinished(100)){if(stop_){t.kill();t.waitForFinished();QFile::remove(temp);emit failed("تم الإلغاء.");return;}}if(t.exitCode()!=0||!QFileInfo::exists(temp)){QFile::remove(temp);emit failed("لم يتم العثور على صوت عربي في Windows أو فشل التوليد. ثبّت حزمة صوت عربية.");return;}voice=temp;
#else
 emit failed("Windows SAPI متاح على Windows فقط.");return;
#endif
 }
 if(stop_){if(!temp.isEmpty())QFile::remove(temp);emit failed("تم الإلغاء.");return;}emit progress("تصيير الفيديو...");
 vz::RenderOptions o;o.output_path=r_.outputPath.toStdString();o.voice_wav_path=voice.toStdString();o.video_encoder="libopenh264";o.cancel_requested=&stop_;
 QString font=QCoreApplication::applicationDirPath()+"/resources/NotoSansArabic[wdth,wght].ttf";if(QFileInfo::exists(font))o.font_path=font.toStdString();
 QString ff=QCoreApplication::applicationDirPath()+"/ffmpeg/bin/ffmpeg.exe";o.ffmpeg_path=QFileInfo::exists(ff)?ff.toStdString():"ffmpeg";
 bool ok=vz::renderShortMp4(plan,style,o,&error);if(!temp.isEmpty())QFile::remove(temp);if(stop_){QFile::remove(r_.outputPath);emit failed("تم الإلغاء.");return;}if(!ok){emit failed(QString::fromStdString(error));return;}emit succeeded(r_.outputPath);
}catch(const std::exception&e){emit failed(QString::fromLocal8Bit(e.what()));}}}
