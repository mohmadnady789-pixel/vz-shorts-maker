#include "about_licenses.hpp"
#include <QMessageBox>
namespace VZ{void AboutLicenses::show(QWidget*p){QMessageBox::about(p,"VZ Shorts Maker — التراخيص","حقوق البرنامج الأساسية: Proprietary — VZID.\nالمكونات الخارجية: licenses/THIRD_PARTY_NOTICES.txt.\nFFmpeg: LGPL + OpenH264 فقط؛ مرمّز H.264 غير المسموح به مستبعد.\nالصوت: Windows SAPI محلي أو WAV من المستخدم.\nلا موسيقى ولا صور/عينات صوت خارجية ولا APIs وقت التشغيل.\nاستنساخ الصوت الشخصي غير مفعّل حتى اعتماد المحرك والأوزان.");}}
