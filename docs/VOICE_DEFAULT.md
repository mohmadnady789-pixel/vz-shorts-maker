# Default Arabic voice decision

The Qt Lite desktop default is Windows System.Speech/SAPI when an Arabic voice is installed. VZID does not redistribute Windows speech voices; applicable Windows terms govern the installed voice. This is local and free to use with the Windows voice package. The application does not download a voice or call an API. If no Arabic voice is installed, it reports the missing component and allows user-provided WAV.

Nabra-82M is a future candidate, not the runtime default. Its model card declares Apache-2.0, but exact checkpoint, voicepack, dependencies, diacritizer and redistribution notices must be pinned and reviewed before bundling. It is MSA and expects diacritized input. Lite excludes its weights.

My Voice remains optional and off by default. It is not available for synthesis until an approved model/checkpoint and secure local profile lifecycle pass docs/VOICE_CLONING.md release gates.
