#pragma once
#include <QWidget>
class QLineEdit;class QTextEdit;class QComboBox;class QLabel;
namespace VZ{class RenderWorker;class EditorForm:public QWidget{Q_OBJECT public:explicit EditorForm(const QString&s,QWidget*p=nullptr);~EditorForm()override;void setStyle(const QString&id);signals:void finished(const QString&);void failed(const QString&);private:QString styles_;QLineEdit*title_=nullptr,*voice_=nullptr,*output_=nullptr;QTextEdit*desc_=nullptr;QComboBox*style_=nullptr,*voiceMode_=nullptr;QLabel*state_=nullptr;RenderWorker*worker_=nullptr;void start();};}
