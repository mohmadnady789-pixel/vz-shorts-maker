# Consolidated Styles Amendment — v1.0 (supersedes earlier style-count text)

The final v1.0 catalog is exactly ten procedural styles: `neon_bento`, `bold_quote`, `real_estate_fast`, `explainer_doc`, `dark_ui_infographic`, `islamic_reminder`, `news_alert`, `tech_breakdown`, `finance_pulse`, `learn_steps`. Every style has an enabled caption_box, no music, only local Arabic TTS plus non-tonal procedural whoosh/click SFX, no external images/audio, and no facial features. ScenePlan schema v3.1 accepts optional `caption`, `illustration_id`, `callout`, `stat` (string or numeric value), and `avatar` on any scene; unknown illustrations and facial avatars are rejected. `news_alert.layout.top_bar` is supported. Any earlier text below that describes only three/five styles, ScenePlan versions before 3.1, or a different audio schema is superseded by this amendment and `docs/STYLE_FORMAT.md`, `docs/SCENE_SCHEMA.md`, and `docs/AUDIO.md`.

# VZ SHORTS MAKER — CONTINUE FROM M0 TO FULL RELEASE (v1.0.0)

M0 مقبول رسميًا. عمل ممتاز في Core + CLI + الفيديو التجريبي، واكتشاف ترخيص Piper كان صح.
المطلوب الآن: تنفيذ M1 → M6 وإصدار النسخة الكاملة (Windows + Android) ورفع المستودع على GitHub.
التزم بـ docs/MASTER_SPEC.md كمرجع وحيد، وأي تعارض بينه وبين هذه الرسالة → هذه الرسالة تحكم في نقاط القرار المذكورة أدناه فقط.

====================================================================
§1) قرارات فورية (نفّذها قبل أي كود)
====================================================================

1.1) GitHub — ادفع الآن
- إن كان `gh` CLI مصادقًا في بيئتك: نفّذ أوامر النشر التي جهزتها (إنشاء repo خاص إن لم يوجد + push للفروع الثلاثة).
- إن لم يكن مصادقًا: اطبع قائمة الأوامر النهائية بدقة وتوقّف حتى يؤكد المستخدم نجاح الدفع.
- القواعد:
  - main = محمي (PR فقط؛ لا دفع مباشر).
  - develop = فرع الدمج (يمكنك دمج feature/* فيه بعد CI أخضر).
  - feature/* = لكل مرحلة.
  - لا force-push أبدًا. لا secrets في repo.

1.2) حسم ترخيص TTS العربي (قرار ملزم)
- الأولوية 1: استخدم **آخر Commit بترخيص MIT من مستودع rhasspy/piper المؤرشف**.
  - تحقق من LICENSE عند ذلك الـCommit (يجب أن يكون MIT).
  - اختر صوتًا عربيًا واحدًا يكون ترخيصه منفردًا صريحًا للاستخدام التجاري (MIT/Apache/CC-BY/CC0) أو مصدره موثق.
  - وثّق: Commit SHA + اسم ملف الصوت + ترخيصه داخل `LICENSES/PIPER_AND_VOICE.md`.
- الأولوية 2 (إن لم يوجد صوت عربي آمن):
  - افحص بدائل: **sherpa-onnx (Apache 2.0)** مع موديل VITS عربي مرخص تجاريًا، أو **Kokoro (Apache 2.0)** إن دعم العربية بشكل مقبول.
- الأولوية 3 (إن فشل ما سبق):
  - لا توقف M1. سلّم M1 بصوت إجرائي فقط + واجهة `ITtsEngine` مع تنفيذ Stub، واجعل "تعليق صوتي عربي" حزمة Pro اختيارية تُحمّل لاحقًا. التطبيق يجب أن يعمل كاملًا بدون TTS.
- ممنوع دمج GPL-3.0 في بناء تجاري إلا بموافقة مكتوبة.
- وثّق القرار النهائي في `docs/AUDIO.md` و `docs/LICENSING.md`.

1.3) الترميز (Encoder)
- Dev/Test: OpenH264 (`libopenh264`) أو Hardware H.264 encoder فقط؛ يمنع `libx264` في جميع الاختبارات والبنائيات.
- Production (Setup/Portable/APK release): **OpenH264 (BSD)** أو Hardware encoder.
- CI يجب أن يفشل بناء الإصدار إذا لم يتوفر OpenH264.
- أضف `--verify-encoder` إلى CLI (يرجع 0 عند توفر Encoder إنتاجي).
- أضف `LICENSES/OPENH264_BSD.txt`.


## Amendment 6 — Optional local “صوتي” voice profiles (owner-approved)

This amendment is mandatory and supplements M1/M2/M4. It does not replace the No Music policy.

- Feature label: “صوتي” (My Voice). Do not use “Cloning” in product UI. Feature is Off by default and optional; all core workflows must remain functional when disabled. Reserve packaging for a future Pro/Studio tier, but do not add billing or entitlement enforcement until the product owner approves it.
- 100% local: no uploads, cloud APIs, telemetry payloads, or network calls for enrollment, preview, profile storage, synthesis, cache, or deletion.
- Explicit consent is required before persistence: unchecked checkbox, affirmative ToS acceptance, and disclaimer. Required checkbox copy: “أقر بأن الصوت ملكي أو لدي تفويض، وأتحمل مسؤولية الاستخدام.” Warn against unauthorized voice use, impersonation, deception, fraud, and false attribution.
- Users can permanently delete a profile. Delete its complete directory and protected device key; never claim deletion if any step fails. Profiles are not shared or synced.
- Candidate engines: SILMA TTS (preferred), CosyVoice/CosyVoice 2, OpenVoice V2, Chatterbox only if Arabic and exact checkpoint license are verified, and individually verified Apache-2.0 Habibi-TTS checkpoints. MIT/Apache-2.0 engine license alone is insufficient: exact weights, checkpoint, voice, dataset provenance, dependencies, and commercial rights must be verified. Prohibited: XTTS v2 CPML, F5-TTS non-commercial checkpoints, and undocumented checkpoints.
- Store exact engine/version, checkpoint ID/hash, source and license evidence in `LICENSES/TTS_AND_VOICE.md`. Never download or bundle a candidate before approval.
- Local profile root: `%LOCALAPPDATA%\\VZShortsMaker\\voice_profiles\\<profile_id>\\`; required `reference.wav` (10–30 sec), `embedding.bin` or `prompt.bin`, and `meta.json` including `id`, `label`, `created_at`, `engine`, `engine_version`, and `consent: true`. Also persist consent timestamp and consent-text version. Use safe IDs, path containment checks, user-only ACLs, and OS-protected at-rest encryption.
- Input WAV: mono, 16kHz or higher, 10–30 sec. Check duration, RMS, silence, noise, clipping and give actionable rejection messages. Generate a local preview of 3–5 sec; save only after preview acceptance and consent.
- ScenePlan audio: `tts_mode` is `builtin | my_voice`; `tts_voice` is `builtin:ar_msa_default | local_profile:<id>`; `tts_engine` is `silma | cosyvoice | openvoice` (expand only after license approval); `tts_speed` defaults to 1.0; `sfx_allowed` defaults to `["whoosh","click"]`; `sfx_tonal` must be false; `gap_between_scenes_ms` defaults to 300; loudness target is -14 LUFS and true peak <= -1 dBTP. Built-in defaults are `tts_mode=builtin`, `tts_voice=builtin:ar_msa_default`, and `tts_engine=silma` only after the exact engine/checkpoint passes the license gate; otherwise use an explicit unavailable/Stub status rather than silently claiming speech synthesis.
- Reject `my_voice` without a syntactically valid local profile, reject metadata unless `consent` is exactly true, and reject any unapproved engine/checkpoint. No silent fallback from an invalid selected profile.
- Per-scene WAV cache key: SHA-256(normalized text + profile ID + speed + engine/version/checkpoint identity). Same inputs must produce identical pre-encoding PCM where the engine supports deterministic inference.
- Tests: consent rejection; full profile/key deletion; WAV/FFprobe/duration/loudness validation; deterministic PCM; zero outbound network connections during all voice operations; full app operation with feature disabled; no music.
- M1 branch: `feature/m1-voice-cloning`, PR to `develop` only after M1 stabilizes. Include demo using an explicitly consented test voice, test reports and network-monitor evidence. Do not use any employee, celebrity, or third-party voice without documented permission.
- This amendment does not authorize claiming that voice cloning is implemented. It is a feature specification until implementation and all release gates pass.

====================================================================
§2) قواعد التنفيذ
====================================================================
- ترتيب صارم: M1 → M2 → M3 → M4 → M5 → M6.
- لكل مرحلة: feature branch → PR → CI أخضر → دمج في develop.
- لا تدمج develop → main أبدًا. الدمج لـ main يقوم به المستخدم فقط بعد مراجعة الإصدار.
- لا تبدأ M(n+1) قبل دمج M(n) في develop.
- لا تعطّل أي اختبار، لا تتجاوز CI.
- لا مفاتيح/Secrets في الكود أو repo؛ GitHub Secrets فقط.
- لا استدعاء APIs خارجية وقت التشغيل.
- لا كلمة "AI" في واجهة المستخدم النهائية.
- عند أي قرار غير محسوم (ترخيص/UX/منتج) توقّف واسأل في PR. لا تخمّن.
- تقرير مختصر بعد كل مرحلة في وصف PR: ما تم بناؤه، الملفات المتغيرة، نتائج الاختبارات، الـArtifacts، المشاكل المعروفة.

====================================================================
§3) M1 — Core Pipeline (يعمل كاملًا Offline)
====================================================================
المخرجات:
- دمج Qwen2.5-1.5B-Instruct GGUF Q4_K_M عبر llama.cpp في core/.
  - model_runner.hpp/cpp، مسار الموديل قابل للتهيئة، Fallback عند غياب الموديل.
  - tools/model_fetcher/fetch.py يتحقق من SHA256.
  - الموديل ليس في Git — يُحمّل عند أول تشغيل أو عبر الأداة.
- دمج TTS وفق §1.2: صوت عربي حقيقي أو Stub بواجهة واضحة.
  - tts.hpp + تنفيذ (Piper/بديل/Stub) + Cache بمفتاح hash(text+voice).
- SFX إجرائي فقط (بدون موسيقى): whoosh من band-passed noise مع fast envelope، وclick/tick كنبضة 5–15ms بلا طبقة نغمية. المؤثرات impact/riser/pop اختيارية ومعطلة افتراضيًا.
- الصوت النهائي: مسار تعليق صوتي TTS + مسار SFX فقط؛ loudnorm على الناتج النهائي عند I=-14 LUFS وTP ≤ -1 dBTP، دون clipping. لا موسيقى ولا ducking أو sidechain.
- توليد WAV لكل SFX وتخزينه في Cache بمفتاح SHA-256(type + normalized params).
- فجوة افتراضية بين المشاهد 250ms وفق StylePack.
- Renderer: QPainter offscreen بدقة **1080×1920**، 30fps، RTL عربي صحيح (shaping).
- Export: FFmpeg mux إلى MP4 باستخدام OpenH264 أو Hardware H.264 encoder فقط؛ يمنع libx264 في الاختبارات وبناء المنتج.
- CLI كامل:
  vz-shorts --cli --title "..." --desc "..." --style neon_bento --out out.mp4
  --plan-only --out plan.json
  --dry-run
  --version
  --verify-install
  --verify-encoder
- تحديث docs: ARCHITECTURE, AUDIO, CLI, LICENSING.
- تحديث tools/scene_validator/validate.py ليشمل القواعد الجديدة.
- اختبارات: Unit + Integration جديدة. CI أخضر (Windows + Ubuntu).

معايير القبول:
- CLI ينتج MP4 1080×1920، 10–30 ثانية، H.264 + AAC، FFprobe صالح، Offline.
- النص العربي يُرسم بشكل صحيح (احفظ عينة بصرية كـArtifact).
- الصوت: تعليق صوتي + SFX نظيفة فقط (لا موسيقى)، بلا clipping؛ في غياب TTS يكون الـStub واضحًا ولا يُستبدل بموسيقى.
- Cancel ينظّف الملفات المؤقتة عند الفشل.
- Fallback Rule-Based يعمل مع تعطيل الموديل.
- PR مدموج في develop وCI أخضر.

====================================================================
§4) M2 — Desktop MVP (Qt 6 Widgets, Windows)
====================================================================
المخرجات:
- تطبيق Qt 6 Widgets: Style Gallery، Editor Form، Progress، Result، Settings، Update Center (Placeholder).
- Worker thread + Cancel.
- تشغيل 3 استايلات على الأقل: neon_bento, bold_quote, real_estate_fast.
- Autosave لآخر مدخلات المستخدم.
- كتابة ذرية للملفات + تنظيف temp.
- CI desktop-build.yml:
  - Windows runner + Qt via aqtinstall + FFmpeg LGPL/OpenH264 + NSIS.
  - Artifacts: Portable ZIP + Setup EXE + SHA256SUMS.txt.

معايير القبول:
- التطبيق يعمل على Windows VM نظيف Offline.
- تجربة المستخدم: اختيار استايل → عنوان ووصف → إنشاء → حفظ MP4.
- لا تجميد للواجهة؛ Cancel يعمل.
- CI أخضر + Artifacts متاحة.
- PR مدموج في develop.

====================================================================
§5) M3 — License + Update Center + Cloudflare (اختياري)
====================================================================
المخرجات:
- التحقق من ترخيص Ed25519 + ربط HWID (license.hpp/cpp + tools/license_signer/sign.py).
  - صيغة ملف الترخيص وفق MASTER_SPEC §8.
  - تحقق من التوقيع + الانتهاء + HWID.
- حاوية .vzmodel (AES-256-GCM + HKDF) + Loader.
- حزمة .vzpack + توقيع manifest بـ Ed25519.
- Cloudflare Worker + R2 + D1:
  - cloudflare/worker/src/index.ts بنقاط النهاية من MASTER_SPEC §9.
  - cloudflare/migrations/0001_init.sql.
  - docs/CLOUDFLARE_SETUP.md بخطوات دقيقة.
  - wrangler.toml كقالب. لا أسرار في repo.
- Update Center UI:
  - عرض الإصدار الحالي/السابق، changelog، Eval Score.
  - فحص تحديث يدوي + اختياري كل 24 ساعة.
  - تحقق من التوقيع + SHA256 قبل التثبيت.
  - تثبيت ذري + Rollback.

معايير القبول:
- اختبارات ترخيص صالح/غير صالح/منتهي/HWID خاطئ ناجحة.
- تثبيت .vzpack تجريبي + Rollback يعمل Offline.
- Update Center يجلب manifest موقّع من Worker (أو ملف محلي في اختبار Offline).
- لا أسرار في العميل.
- PR مدموج في develop.

====================================================================
§6) M4 — Mobile MVP (Android)
====================================================================
المخرجات:
- تطبيق Android (Kotlin + Compose): Style Gallery، Form، Progress، Result، Settings.
- JNI bridge إلى core/.
- Renderer: Canvas/Skia.
- TTS وفق §1.2.
- Planner: Rule-Based افتراضيًا؛ Qwen اختياري (RAM ≥ 6GB، يُحمّل منفصلًا).
- توقيع APK في CI الإصدار فقط (Secrets).
- CI mobile-build.yml:
  - Ubuntu + JDK 17 + Android SDK/NDK.
  - arm64-v8a (armeabi-v7a اختياري).
  - Debug APK على PR؛ Release APK موقّع على tag.

معايير القبول:
- APK يعمل على Emulator + جهاز حقيقي (Android 11+).
- ينتج MP4 9:16 بطول 10–20 ثانية Offline.
- Fallback يعمل بدون موديل.
- PR مدموج في develop.

====================================================================
§7) M5 — Data Loop + أول LoRA
====================================================================
المخرجات:
- Consent UI في Settings: "شارك خططك المعتمدة لتحسين VZ" (افتراضي Off).
- مسار رفع اختياري: Presigned PUT إلى R2 عبر Worker.
  - تنقيح PII على العميل قبل الرفع (emails/phones/URLs/names).
  - Retention 90 يومًا موثقة.
  - Endpoint /v1/privacy/delete.
- tools/dataset_collector + tools/lora_trainer + tools/eval_harness + tools/pack_builder.
- Eval Harness v1: 100 حالة، مقاييس وفق MASTER_SPEC §16.
- أول تدريب LoRA على Qwen 1.5B (Colab/GPU).
  - Gate: النتيجة الجديدة ≥ الأساس.
  - إنتاج .vzpack + manifest موقّع.
- رفع .vzpack إلى R2 (أو ملف محلي للاختبار).
- Update Center يعرض الإصدار الجديد؛ التثبيت + Rollback متحققان.

معايير القبول:
- الدورة الكاملة مختبرة end-to-end (حتى بـ20–50 عينة مرفوعة).
- درجات Eval موثقة.
- PR مدموج في develop.

====================================================================
§8) M6 — Release v1.0.0
====================================================================
المخرجات:
- 10 استايلات نهائية إجمالًا (5 سابقة + 5 جديدة). موثقة في STYLE_FORMAT.md.
- شاشات داخل التطبيق: Help، About، Privacy، ToS.
- About: Proprietary VZID + Third-party notices.
- Wizard (First-run): حالة الترخيص، وجود الموديل، فحص Encoder، Consent.
- Installer NSIS:
  - Lite: App + Qt + FFmpeg/OpenH264 + Styles + Fonts + Docs (بدون موديل).
  - Full (فقط إذا ≤ 2GB): Lite + Qwen 1.5B Q4 + Few-shot.
  - إن تجاوز Full حد 2GB: انشر Model Pack منفصلًا على R2، والـInstaller يعرض "Import Offline Model Pack".
  - فحص تثبيت تلقائي: vz-shorts --verify-install.
- Portable ZIP بمحتويات Lite.
- Android Release APK موقّع.
- GitHub Release (tag v1.0.0):
  - Artifacts: Portable ZIP، Setup EXE، APK، SHA256SUMS.txt، Release Notes.
  - لا تنشر الـRelease إلا بعد موافقة صريحة من المستخدم؛ غير ذلك tag Draft فقط.
- CI release.yml: tag v* يبني ويرفق Artifacts.
- تحديث CHANGELOG.md و README.md و docs/PERF.md (قياسات خام).

معايير القبول:
- Windows VM نظيف: تثبيت Lite → فتح → إنشاء فيديو Offline (≤ 60 ثانية على جهاز متوسط).
- جهاز Android نظيف: تثبيت APK → إنشاء فيديو Offline.
- --verify-install يرجع 0.
- --verify-encoder يرجع 0 لبناء الإصدار.
- كل الاختبارات خضراء على الـcommit المستهدف.
- لا تنشر tag v1.0.0 ولا GitHub Release قبل موافقة المستخدم.

====================================================================
§9) توقّف واسأل قبل
====================================================================
- اختيار محرك TTS أو صوت إذا الترخيص غير محسوم.
- نشر GitHub Release (tags + artifacts).
- دمج develop → main.
- رفع أي شيء إلى R2 في Production buckets.
- تغيير SCENE_SCHEMA أو STYLE_FORMAT بشكل كاسر.
- أي ملف > 500MB في Git أو Release assets.

====================================================================
§10) قواعد GitHub
====================================================================
- main محمي: لا دفع مباشر؛ دمج الإصدار من المستخدم فقط.
- develop: دمج feature/* بعد CI أخضر.
- feature/* لكل مرحلة:
  feature/m1-core-pipeline
  feature/m2-desktop-mvp
  feature/m3-license-cloudflare
  feature/m4-mobile
  feature/m5-data-loop
  feature/m6-release
- Commits بأسلوب Conventional (m1:, m2:, ...).
- كل PR: وصف فيه الملخص + الاختبارات + Artifacts + المشاكل المعروفة.
- CI إلزامي على كل PR: core-tests + desktop-build + mobile-build (عند الاقتضاء).

====================================================================
§11) ابدأ الآن
====================================================================
1. نفّذ §1.1 (GitHub push) أولًا. لو لا تستطيع، توقّف وأعطِ الأوامر للمستخدم.
2. حسم §1.2 و §1.3 بتوثيق القرار في docs/AUDIO.md و docs/LICENSING.md (Commit على feature/m1-core-pipeline).
3. ابدأ M1 على feature/m1-core-pipeline.
4. سلّم M1 كـPR إلى develop عند تحقق معايير القبول.
5. ثم M2، M3، M4، M5، M6 بالترتيب.
6. قدّم تقرير تقدّم لكل مرحلة بالمخرجات الفعلية وحالة CI.

الهدف النهائي: v1.0.0 منشور مع Windows Setup + Portable + Android APK، يعمل Offline بالكامل، بلا APIs خارجية، وبلا GPL في البنائيات التجارية.

====================================================================
ملحق إلزامي — سياسة الصوت النهائية (قرار مالك المنتج)
====================================================================
- VZ Shorts Maker لا ينشئ موسيقى ولا يضمّنها ولا يولّدها في أي مرحلة.
- StylePack.audio يحتوي فقط: mode (voice_only | voice_with_sfx)، sfx_pack (minimal | subtle)، gap_between_scenes_ms (default 250).
- الافتراضي: voice_with_sfx + subtle + 250ms.
- المستخدم يستطيع إضافة الموسيقى بنفسه داخل TikTok/Reels/YouTube عند النشر؛ هذا خارج التطبيق.
- يمنع إعادة إضافة الموسيقى في M2–M6 أو أي تحديث لاحق إلا بقرار مكتوب جديد من مالك VZID.
