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
#include <QStandardPaths>

namespace VZ {

EditorForm::EditorForm(const QString &styles, QWidget *parent)
    : QWidget(parent), styles_(styles) {
    auto *layout = new QVBoxLayout(this);
    auto *heading = new QLabel("إعداد الفيديو", this);
    heading->setObjectName("title");
    layout->addWidget(heading);

    auto *form = new QFormLayout;
    style_ = new QComboBox(this);
    for (const auto &file : QDir(styles).entryList({"*.json"}, QDir::Files, QDir::Name)) {
        const auto id = file.left(file.size() - 5);
        style_->addItem(id, id);
    }

    title_ = new QLineEdit(this);
    desc_ = new QTextEdit(this);
    desc_->setMinimumHeight(110);

    voiceMode_ = new QComboBox(this);
    voiceMode_->addItem("الصوت العربي العصبي — فصحى (Nabra)", "nabra");
    voiceMode_->addItem("ملف WAV من جهازي", "wav");
    voiceMode_->addItem("صوتي (My Voice — اختياري، غير متاح في Lite)", "my_voice");

    voice_ = new QLineEdit(this);
    voice_->setPlaceholderText("اختر ملف WAV بعد تحديد وضع ملف WAV");
    auto *voiceButton = new QPushButton("اختيار WAV", this);
    auto *voiceRow = new QWidget(this);
    auto *voiceLayout = new QHBoxLayout(voiceRow);
    voiceLayout->setContentsMargins(0, 0, 0, 0);
    voiceLayout->addWidget(voice_);
    voiceLayout->addWidget(voiceButton);

    output_ = new QLineEdit(QDir::homePath() + "/Videos/vz-output.mp4", this);
    auto *outputButton = new QPushButton("حفظ باسم", this);
    auto *outputRow = new QWidget(this);
    auto *outputLayout = new QHBoxLayout(outputRow);
    outputLayout->setContentsMargins(0, 0, 0, 0);
    outputLayout->addWidget(output_);
    outputLayout->addWidget(outputButton);

    form->addRow("النمط", style_);
    form->addRow("العنوان", title_);
    form->addRow("الوصف", desc_);
    form->addRow("الصوت", voiceMode_);
    form->addRow("ملف WAV", voiceRow);
    form->addRow("الإخراج", outputRow);
    layout->addLayout(form);

    auto *voiceHelp = new QLabel(this);
    voiceHelp->setWordWrap(true);
    layout->addWidget(voiceHelp);
    state_ = new QLabel("جاهز", this);
    layout->addWidget(state_);

    auto *actions = new QHBoxLayout;
    auto *run = new QPushButton("إنشاء الفيديو", this);
    auto *cancel = new QPushButton("إلغاء", this);
    cancel->setEnabled(false);
    actions->addWidget(run);
    actions->addWidget(cancel);
    layout->addLayout(actions);

    connect(voiceButton, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getOpenFileName(
            this, "ملف WAV", {}, "WAV (*.wav)");
        if (!path.isEmpty())
            voice_->setText(path);
    });
    connect(outputButton, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getSaveFileName(
            this, "حفظ MP4", output_->text(), "MP4 (*.mp4)");
        if (!path.isEmpty())
            output_->setText(path);
    });

    // A selected reference WAV is never consumed by the Windows SAPI mode.
    // Keep both the path and picker disabled unless WAV mode is selected.
    const auto updateVoiceControls = [this, voiceButton, voiceHelp] {
        const auto mode = voiceMode_->currentData().toString();
        const bool useWav = mode == "wav";
        voice_->setEnabled(useWav);
        voiceButton->setEnabled(useWav);

        if (mode == "nabra") {
            voiceHelp->setText(
                "صوت عربي عصبي محلي للفصحى (Nabra-7M Distill). نزّل النموذج مرة واحدة "
                "من صفحة الإعدادات؛ حجمه نحو 16 ميجابايت. بعد التنزيل يعمل التوليد "
                "على جهازك دون إرسال النص أو الصوت إلى الإنترنت. يحتاج النص العربي إلى "
                "تشكيل لتحسين النطق.");
        } else if (useWav) {
            voiceHelp->setText(
                "سيستخدم البرنامج ملف WAV الذي تختاره كمسار الصوت. اختر ملفاً يحتوي "
                "على تسجيل صوتي صالح؛ لن يتم استخدام صوت Windows في هذا الوضع.");
        } else {
            voiceHelp->setText(
                "ميزة My Voice غير متاحة في Lite حالياً. لم يتم اعتماد محركها أو تخزين "
                "ملفات شخصية بعد. اختر الصوت المجاني أو ملف WAV.");
        }
    };
    connect(voiceMode_, &QComboBox::currentIndexChanged, this,
            [updateVoiceControls](int) { updateVoiceControls(); });
    updateVoiceControls();

    connect(run, &QPushButton::clicked, this, [this, run, cancel] {
        if (title_->text().trimmed().isEmpty() ||
            desc_->toPlainText().trimmed().isEmpty()) {
            QMessageBox::information(this, "بيانات ناقصة", "أدخل العنوان والوصف.");
            return;
        }

        const auto mode = voiceMode_->currentData().toString();
        if (mode == "my_voice") {
            QMessageBox::information(
                this, "صوتي",
                "ميزة صوتي (My Voice) غير متاحة في Lite بعد. لم يتم اعتماد محركها "
                "أو تخزين ملفات شخصية بعد. اختر الصوت المجاني أو WAV.");
            return;
        }

        const QString modelDir = QDir(QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation)).filePath("tts/models/nabra-7m");
        if (mode == "nabra" &&
            (!QFileInfo(modelDir + "/model_fp16.onnx").isFile() ||
             !QFileInfo(modelDir + "/af_msa.bin").isFile())) {
            QMessageBox::information(
                this, "نموذج الصوت غير مثبت",
                "نزّل نموذج الصوت العربي Nabra من الإعدادات > محركات الصوت العربية، "
                "ثم أعد إنشاء الفيديو.");
            return;
        }

        const auto wavPath = voice_->text().trimmed();
        if (mode == "wav") {
            const QFileInfo wavInfo(wavPath);
            if (!wavInfo.isFile() ||
                wavInfo.suffix().compare("wav", Qt::CaseInsensitive) != 0 ||
                wavInfo.size() <= 44) {
                QMessageBox::warning(this, "WAV", "اختر ملف WAV صالحاً يحتوي على صوت.");
                return;
            }
        }

        if (worker_) {
            worker_->wait();
            delete worker_;
        }

        RenderRequest request{
            title_->text(), desc_->toPlainText(),
            style_->currentData().toString(), styles_,
            output_->text(), mode, wavPath, modelDir
        };
        worker_ = new RenderWorker(request, this);
        connect(worker_, &RenderWorker::progress, state_, &QLabel::setText);
        connect(worker_, &RenderWorker::succeeded, this,
                [this, run, cancel](const QString &path) {
                    run->setEnabled(true);
                    cancel->setEnabled(false);
                    emit finished(path);
                });
        connect(worker_, &RenderWorker::failed, this,
                [this, run, cancel](const QString &error) {
                    run->setEnabled(true);
                    cancel->setEnabled(false);
                    emit failed(error);
                });
        connect(cancel, &QPushButton::clicked, worker_, &RenderWorker::cancel);
        run->setEnabled(false);
        cancel->setEnabled(true);
        worker_->start();
    });
}

EditorForm::~EditorForm() {
    if (worker_) {
        worker_->cancel();
        worker_->wait();
    }
}

void EditorForm::setStyle(const QString &id) {
    const int index = style_->findData(id);
    if (index >= 0)
        style_->setCurrentIndex(index);
}

} // namespace VZ
