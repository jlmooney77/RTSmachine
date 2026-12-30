# Phase 8.7 — Audio

[Presentation](Presentation.md) · [Effects](Effects.md) · [Acceptance checklist](Testing.md#phase-87-audio)

[AudioLab](../Content/Games/AudioLab.uasset) adds four positional sound effects to the Workshop example. Each player controls their own mix. Games with an empty **Presentation → Audio** list stay silent for these cues.

## Listen to the demonstration

With `UE_ROOT` set to Unreal Engine 5.9, build and launch from the project root.

```bash
bash build.sh
bash play.sh game AudioLab Pass
```

In the new standalone game, open the console with **~**, enter `RTSRun Audio` and close the console. Keep the initial camera direction for the first two sounds. The [script](../Scripts/Audio.rts) runs for about eight seconds at 20 Hz.

| Approximate time | What to listen for |
| --- | --- |
| 1 second | A metallic impact on the left |
| 2 seconds | The same impact on the right |
| 3 seconds | A rising recovery sound on the left |
| 4 seconds | A weapon discharge and an impact near the center |
| 7 seconds | A double latch as the builder finishes the second factory |

In a fresh game with all levels above zero and all channels unmuted, `RTSAudio` should report `fire=1 impact=3 heal=1 complete=1` after the demo. The active count falls back to zero when the short sounds finish. To compare settings, relaunch before repeating the script because it uses fixed entity IDs. The Pass layout is important for this example.

## Mix controls

Open the console and use one command at a time. Channel names are case insensitive.

| Command | Result |
| --- | --- |
| `RTSAudio` | Print the saved levels and mute flags, then the current presenter's counters. |
| `RTSVolume Master 70` | Scale all RTS cue channels to 70% of their individual levels. |
| `RTSVolume Combat 35` | Reduce weapon and impact sounds to 35%. |
| `RTSMute Support 1` | Stop active recovery sounds and suppress future ones. |
| `RTSMute Support 0` | Restore the saved Support level for future sounds. |
| `RTSVolume Construction 0` | Silence construction, including sounds already playing. |

The four controls are **Master**, **Combat**, **Support** and **Construction**. Volume accepts integers from 0 to 100. Mute accepts 0 or 1. Default volume is 100 and mute is off. Master applies only to this cue system. Combine the asset gain, channel level and master level by multiplication. For example, 80% master and 50% Combat apply 40% of the authored gain before spatial attenuation.

Mute preserves the volume setting. Unmuting does not restart an old sound. Settings are stored in the local `GameUserSettings.ini` under `[RTSmachine.Audio]` and shared between live and replay views. They stay out of saves, command history and replication. The visual switch `RTSEffects 0` does not silence audio. `RTSMute Master 1` leaves visual effects enabled.

**Understanding the counters.** The four routed counts are cumulative for the current presenter. They count permitted changes with a bound, unmuted cue and nonzero gain. `started` counts audio components that started playing. `active` counts those still playing. With `-NoSound` or no playback device the routed count may increase while started remains zero. A started sound may be inaudible because of distance or device settings.

## Author a definition

1. Import an original mono WAV into `/Game/Audio/Clips`. Select the **Sound Wave** asset, disable looping and use a duration greater than zero and at most ten seconds.
2. Duplicate an example under `/Game/AudioDefinitions`, or create an **RTS Audio Definition** data asset there. Give it a unique **Audio Id**. Assign the clip, cue and channel. Choose **Gain** above 0 and at most 1.
3. Set **Inner Cm** and **Outer Cm**. The sound plays at full distance gain inside the inner sphere, falls off linearly and reaches zero at the outer sphere. Require `0 ≤ inner < outer ≤ 100000`. Account for camera altitude when choosing distances. The examples use an inner radius of 2,000 cm.
4. On the game definition, add the asset to **Presentation → Audio**. Bind at most one definition per cue. The audio and visual lists are independent. Use the same audio asset in several games if desired.
5. In **Window → RTS Workspace**, follow **Related** from the game to the audio definition. Inspect the clip through its picker. Run **Validate all**, save and use `bash validate-content.sh` before packaging.

| Cue | Example asset | Original audio | Channel | Gain | Outer cm |
| --- | --- | --- | --- | --- | --- |
| Fire | [DischargeAudio](../Content/AudioDefinitions/DischargeAudio.uasset) | [Discharge](../Examples/Audio/Discharge.wav) | Combat | 0.56 | 9,500 |
| Impact | [RicochetAudio](../Content/AudioDefinitions/RicochetAudio.uasset) | [Ricochet](../Examples/Audio/Ricochet.wav) | Combat | 0.40 | 8,000 |
| Heal | [RestoreAudio](../Content/AudioDefinitions/RestoreAudio.uasset) | [Restore](../Examples/Audio/Restore.wav) | Support | 0.32 | 6,500 |
| Complete | [LatchAudio](../Content/AudioDefinitions/LatchAudio.uasset) | [Latch](../Examples/Audio/Latch.wav) | Construction | 0.50 | 10,000 |

The repository includes imported clips and definitions. No generation step is required for normal builds. To rebuild missing examples, [make_clips.py](../Examples/Audio/make_clips.py) uses Python's standard library to synthesize the four 48 kHz, 16-bit mono WAVs. Running it rewrites those source WAVs. Run [import_clips.py](../Examples/Audio/import_clips.py) in Unreal's Python environment to import missing clips. Existing imports are skipped. For intentional source changes, reimport from the Content Browser. With EffectsLab installed, running `RTS.Foundation.Audio` with `-RTSCreateAudioExamples` creates missing definitions and AudioLab without replacing saved packages.

## Visibility and lifetime

The [playback code](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSAudio.cpp) uses the same filtered changes as [visual effects](Effects.md#visibility-and-timing). No replicated sound event carries an enemy position. Fire uses the shooter's reported facing, impact or healing uses the affected unit, and completion uses the building site. A local impact cannot reveal a hidden attacker. Opposing weapon cooldowns can be redacted even for visible enemies. First sight establishes a baseline. Changes between reports can coalesce.

Sounds stay at the position where they started. The presenter allows 32 simultaneous voices and discards excess cues. Loss of sight, removal, actor replacement, teleports, profile changes, replay seeks and teardown stop affected voices. Short clips already playing can finish while the simulation is paused. Entering replay stops live sounds. Seeking establishes new baselines and does not reconstruct historical sounds. Dedicated servers do not play cues.

## Regression coverage

Run `bash regression.sh presentation`. `RTS.Foundation.Audio` checks definitions, the gain calculation, visibility transitions and audio without a visual profile. [Standalone checks](../Tests/Regression/quick/audio.sh) exercise mute, persistent settings, replay and identical simulation hashes. [Stereo checks](../Tests/Regression/audio-spatial.sh) measure left and right energy in Unreal's offline mixer and require silence for a muted impact. The editor-only `RTSAudioMeasure` diagnostic runs with `-DeterministicAudio` and records only energy totals. These tests never sample a microphone or the desktop audio output.

The [two-player check](../Tests/Regression/full/audio.sh) damages both starters. Player two hears one impact on Ridge and two on Pass. See [Testing](Testing.md#phase-87-audio) for physical speaker or headphone checks.
