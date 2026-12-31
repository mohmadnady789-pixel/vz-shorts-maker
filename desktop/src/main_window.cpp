#include "main_window.hpp"
#include <QAction>
#include <QLabel>
#include <QMenuBar>
#include <QMenu>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QWidget>
namespace VZ {
MainWindow::MainWindow(QWidget *parent):QMainWindow(parent) {
    setWindowTitle(QStringLiteral("VZ Shorts Maker"));
    auto *root=new QWidget(this); auto *layout=new QVBoxLayout(root);
    auto *label=new QLabel(QStringLiteral("VZ Shorts Maker — واجهة سطح المكتب قيد البناء (M2)"),root);
    label->setAlignment(Qt::AlignCenter); layout->addWidget(label);
    auto *audioPolicy=new QLabel(QStringLiteral("No Music — Voice + Clean SFX Only."),root);
    audioPolicy->setAlignment(Qt::AlignCenter); layout->addWidget(audioPolicy);
    setCentralWidget(root);

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("مساعدة"));
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("حول VZ Shorts Maker"));
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, QStringLiteral("حول VZ Shorts Maker"),
            QStringLiteral("VZ Shorts Maker\n\nNo Music — Voice + Clean SFX Only.\nOptional My Voice — 100% local, with consent (Off by default).\n\n"
                           "ينشئ التطبيق تعليقًا صوتيًا محليًا ومؤثرات إجرائية نظيفة فقط. "
                           "لا ينشئ التطبيق موسيقى. يمكنك إضافة الموسيقى بنفسك عند النشر على TikTok أو Reels أو YouTube."));
    });
    resize(520,320);
}
}
