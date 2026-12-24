# Resume: playing recorded voices

Status: code done, in review. Not compiled in Unreal yet (no Unreal project exists).
Decisions: docs/to-review/voice-playback.md.
Done: naming rule (Audio/VoiceLines.h) and its tests, UVoiceLineSubsystem (Play Line), fa.Voice, fa.Look readout.
Open: nothing calls Play Line yet; the screen that shows a line should. Set volume from the Voices setting there.
Next: 1) compile when the Unreal project is set up 2) copy the recordings to LocalAudio/Voice/ 3) fa.Voice Val_BulkPaid_01.
Risks: uncompiled Unreal code (FWaveModInfo, USoundWaveProcedural); packaged builds don't carry LocalAudio/.
