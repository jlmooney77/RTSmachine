# Phase 8.6 — Visual effects

[Presentation](Presentation.md) · [Terrain](Terrain.md) · [Audio](Audio.md) · [Test checklist](Testing.md#phase-86-effects)

[EffectsLab](../Content/Games/EffectsLab.uasset) uses the existing Workshop catalog and Ridge and Pass layouts. Its four local effects show firing, damage, healing and completed construction. They have no gameplay modifiers. For persistent gameplay conditions, see [status effects](StatusEffects.md).

## Try the examples

From the project root with `UE_ROOT` set to Unreal Engine 5.9, run `bash build.sh` and then `bash play.sh game EffectsLab`. Open the console with **~**. Start a fresh standalone game for each script.

### Combat and healing

Enter `RTSRun Effects`. The [script](../Scripts/Effects.rts) pauses at tick 22. A Surveyor has fired at the training opponent while a second Surveyor recovers from damage. Zoom in to see the yellow muzzle flash, orange sparks and green ring. `RTSEffectStats` should print `active=3 fire=1 impact=1 heal=1 complete=0`.

![A yellow flash in front of the cyan shooter, orange sparks at a pink target and a green ring around the recovering Surveyor](images/EffectsLab.png)

Use `RTSStep` to advance one tick at a time or `RTSResume` to continue. The next attack can create another burst. For an unobstructed close-up, toggle the default overlays with `RTSHUD`, `RTSGrid` and `RTSLabels`, then enter `RTSClearSelection`, `RTSFocus -130 -1320 0` and `RTSCameraShot 9 63 -53 1650 64`. Space returns control.

### Construction

Relaunch and enter `RTSRun Assembly`. The [builder script](../Scripts/Assembly.rts) constructs a second Assembly Bay on flat ground, centers the camera on it and pauses at tick 58. Look for a cyan ring and `complete=1`. The starter factory produces no completion cue when the game opens.

![Cyan segments surround the newly completed factory beside its builder](images/Assembly.png)

### Local controls

| Command | Behavior |
| --- | --- |
| `RTSEffectStats` | Report enabled state and active burst counts for the current live or replay view. |
| `RTSEffects 0` | Clear active bursts immediately and suppress new ones. |
| `RTSEffects 1` | Enable future effects. Previously cleared bursts stay cleared. |
| `RTSAnimations 0` | Disable model motion independently. Effects can still play. |

Settings belong to the current presenter. A new match, restored view or new replay starts with effects enabled. An empty effects list draws nothing regardless of this switch. `RTSVisuals` includes effect mesh instances in its mesh count.

## Author a reusable effect

1. Duplicate an example under **Content → Effects** or create an **RTS Effect Definition** data asset there. Set a unique **Effect Id** and choose a **Cue**.
2. Choose an opaque linear **Color** with finite RGB channels between 0 and 4 and at least one nonzero channel. Set **Duration Ticks** from 1 to 120, **Rays** from 3 to 24, **Radius Cm** from 10 to 500 and **Rise Cm** from 0 to 500. Test against the largest model in your game. Small rings may be hidden inside large buildings.
3. Open a game definition and add the asset to **Presentation → Effects**. Assign at most one asset per cue. Bindings apply to every entry in the game. Omit a cue to suppress it. Missing references and duplicate triggers or IDs fail validation.
4. Save the assets. In **Window → RTS Workspace**, use **Related** on the game to inspect its effects. Run **Validate all** or `bash validate-content.sh`. Repackage before testing with installed clients.

| Definition | Trigger from consecutive visible reports | Duration at 20 Hz | Rays | Radius / rise in cm |
| --- | --- | --- | --- | --- |
| [Flash](../Content/Effects/Flash.uasset) | Fire when the reported next-fire tick increases | 6 ticks / 0.30 s | 8 | 122 / 20 |
| [Sparks](../Content/Effects/Sparks.uasset) | Impact when health falls | 12 ticks / 0.60 s | 14 | 175 / 90 |
| [Recovery](../Content/Effects/Recovery.uasset) | Heal when health rises | 16 ticks / 0.80 s | 10 | 135 / 165 |
| [Assembly](../Content/Effects/Assembly.uasset) | Complete when unfinished work reaches its requirement and the builder releases the site | 24 ticks / 1.20 s | 20 | 290 / 90 |

## Visibility and timing

The [presenter](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSEffects.cpp) compares only reports already permitted for the local player. First sight establishes a baseline. Losing sight removes the baseline and all bursts for that entity immediately. A teleport, owner or type change, profile replacement, replay seek or clock rewind also discards the affected history. Removal alone never creates a destruction effect.

The fire cue uses the shooter's facing. An impact anchors to the visible unit that lost health. Neither looks up an attack target or draws a line back to an unseen shooter. Fog-filtered reports omit opposing weapon cooldowns, so an enemy flash can be absent even when that enemy is visible. Health changes between reports can combine or cancel. A unit that disappears on the same tick as lethal damage leaves no effect.

Each burst stays at its original position. Local simulation and replay ticks drive lifetime. Remote presenters advance on the presentation clock at the catalog tick rate. A presenter accepts up to 128 simultaneous bursts, dropping additional bursts while full. At 24 rays each, the limit is 3,072 instanced pieces. These pieces have no collision, navigation or selection geometry. Dedicated servers create no visual presenter. No effect data is added to network messages, saves, recordings or simulation hashes.

## Verification

- `bash regression.sh presentation` includes `RTS.Foundation.Effects`, [combat and replay checks](../Tests/Regression/quick/effects.sh) and a [two-process visibility check](../Tests/Regression/full/effects.sh). The server damages both factories once. Player two sees one impact on Ridge and two on Pass.
- `bash regression.sh full` also runs both [rendered examples](../Tests/Regression/full/effects-render.sh). Inspect `full-effects-render/Effects` and `full-effects-render/Assembly` under the run directory for the captures.
- To recreate missing sample assets with the editor automation runner, supply `-RTSCreateEffectExamples` when running `RTS.Foundation.Effects`. Existing assets are preserved. Install the Workshop, Glacier and terrain fixtures first.
