#pragma once
#include <QMainWindow>
class QStackedWidget;
namespace VZ{class StyleGallery;class EditorForm;class ResultScreen;class SettingsPage;
class MainWindow:public QMainWindow{Q_OBJECT public:explicit MainWindow(QWidget*p=nullptr);
private:QStackedWidget*stack_=nullptr;StyleGallery*gallery_=nullptr;EditorForm*editor_=nullptr;ResultScreen*result_=nullptr;SettingsPage*settings_=nullptr;};}
