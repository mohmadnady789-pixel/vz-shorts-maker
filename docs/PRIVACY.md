# Privacy

VZ Shorts Maker is offline-first. Video, audio, images, and rendered MP4 files are processed locally and must never be uploaded by the training-data endpoint. **The application does not generate music.** It creates only local voice audio (when an approved local TTS engine is present) and optional procedural SFX. A user-added music track on TikTok, Instagram Reels, or YouTube is external to VZ Shorts Maker and is never sent to VZID by the application.

The optional training contribution contains JSON planning data only (normally 2–10 KB): style ID, title/description content, scene plan, accepted/edited flags, and necessary metadata. Upload is off by default and requires a clear, explicit user action every time the user enables a contribution flow. No automatic background upload of Few-Shot Memory is allowed.

- R2 retention target: 90 days, then automatic deletion.
- Provide a deletion request path and confirm completion.
- Training ingestion removes direct identifiers and separates training/evaluation data.
- Device counters and quotas must not expose one user's content to another.
- The app must work when all network access is denied. The only current desktop network action is a manual update check initiated by the user; it contacts the public GitHub Releases API and downloads a SHA256-verified application patch only after the user chooses to install it. It never includes project, video, audio, or voice content in those requests.

The final UI needs a plain-language consent screen naming each JSON field, purpose, retention period, and deletion method. Update checks are separate from training consent.


## Optional local voice profiles

The application does not upload, sync, or share voice recordings, reference audio, embeddings, prompts, profile metadata, generated speech, or voice cache. Enrollment, preview, synthesis, and deletion must work with outbound network access blocked. “صوتي” is Off by default and requires an unchecked-by-default explicit consent checkbox, Terms acceptance, and disclaimer before a profile can be saved. Users can delete a profile locally; deletion removes its profile directory and protected device key. Profiles are not shared between users or devices. The app warns that users must not use another person's voice without permission or use the feature for impersonation, deception, fraud, or false attribution. The application does not generate music.
