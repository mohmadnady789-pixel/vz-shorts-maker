#pragma once
#include <QThread>
#include <atomic>
namespace VZ{struct RenderRequest{QString title,description,styleId,stylesDir,outputPath,voiceMode,voiceWavPath,ttsModelDir;};class RenderWorker:public QThread{Q_OBJECT public:explicit RenderWorker(RenderRequest r,QObject*p=nullptr);void cancel();signals:void progress(const QString&);void succeeded(const QString&);void failed(const QString&);protected:void run()override;private:RenderRequest r_;std::atomic_bool stop_{false};};}
