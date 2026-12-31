# Phase 8.3 — Animation

[Track A](Phase8.md) · [Entity catalogs](EntityCatalogs.md) · [Presentation](Presentation.md) · [Testing](Testing.md#phase-83-animation)

A catalog entity can reference a reusable **RTS Animation Profile**. Each clip translates and rotates the existing static mesh in local space. The same profile can drive several entity types. This first adapter supports rigid models and their fallback parts. Skeletal animation, retargeting, root motion and animation notifies are outside this implementation.

## Inspect recoil

1. Build with `bash build.sh`. Run `bash play.sh game FoundryLab` in a fresh Development session.
2. In the console, enter `RTSRun Motion`. The [script](../Scripts/Motion.rts) places two Surveyors within range, selects the friendly one, orders an attack and pauses two ticks into the first shot. The target has 78 of 90 HP.
3. Enter `RTSAnimation 2` and `RTSAnimation 3`. Expect **Fire** and **Hit** at age 2. The numbers are instance IDs. Inspect the output under LogRTS.
4. Enter `RTSStateHash`, then `RTSAnimations 0` and `RTSStateHash` again. The models return to rest. The hash, selection ring, facing markers, target health and cooldown stay fixed.
5. Enter `RTSAnimations 1`, then `RTSResume`. The interrupted shot stays resolved. Watch the next shot. Enter `RTSStop` to cancel pursuit or issue a movement order.

| Two ticks after the shot | Same paused state with motion disabled |
| --- | --- |
| ![Friendly scout recoils while the target tilts](images/MotionOn.png) | ![Both models at rest with the same selection ring](images/MotionOff.png) |

The captures use `RTSHUD` and `RTSLabels` to hide diagnostics. The yellow circle marks the selected shooter. The chevrons show each entity's facing.

## Author a profile

1. In Unreal Editor, duplicate [ScoutMotion](../Content/Animations/ScoutMotion.uasset) or [FactoryMotion](../Content/Animations/FactoryMotion.uasset) in `/Game/Animations`. Give the copy a unique **Animation Id**. For a new Data Asset choose **RTS Animation Profile**.
2. Add one or more **Clips** with distinct states. Set **Duration Ticks** from 2 to 1200. At the Workshop rate of 20 Hz, 8 ticks take 0.4 seconds.
3. Set **Travel Cm** in model space with +X forward and +Z up. Limit vector length to 200 cm. **Rotation** allows up to 180 degrees per axis. Model scale also scales displacement. Use a ground-level pivot for rocking or tilting.
4. Assign the profile to **Animation** on an [RTS Catalog Entity](EntityCatalogs.md#author-another-type). Save the asset and follow **Related** in RTS Workspace to inspect references. **Validate all** checks loaded edits. `bash validate-content.sh` checks saved content.
5. Launch the game that uses the catalog. Compare the model with animations enabled and disabled. Keep offsets modest because targeting and selection use the unanimated pose.

Profiles are optional. A missing state falls back to Idle, then the static rest pose. An entity without a profile has no animation track. A [theme library](Themes.md) Animation slot references Unreal sequence assets and is independent of this profile.

| State | Observed condition | Workshop example |
| --- | --- | --- |
| Idle | No higher-priority activity | Surveyor and Fabricator lift 5 cm over a 40-tick cycle. |
| Move | Position changes without a teleport | A 10-tick rise and forward pitch. Keeps the moving state for two ticks after the last observed change. |
| Harvest | A stationary worker has a harvest source | Fabricator rocks forward. |
| Build | A construction site has an assigned builder | Assembly Bay rocks as its existing construction scale grows. |
| Produce | A queue has work and its exit is clear | Assembly Bay lifts and turns over 12 ticks. |
| Fire | The observed next-fire tick increases | Surveyor recoils 26 cm along local −X and rises 6 cm over 8 ticks. |
| Hit | Observed health drops | The model rolls and settles in 6 ticks. |

Loops ease from rest to the authored offset and back. Fire and Hit peak early and play once. An incoming pulse interrupts the previous pulse. Hit wins if both changes arrive in the same report. At completion the presenter samples current movement, then construction, production, harvesting or idle. Removed entities disappear immediately, including when they leave sight.

## Timing and authority

- Local authority uses simulation ticks. Pausing holds the pose. `RTSStep` advances it one tick. Rendering never schedules attacks, applies damage or changes movement.
- Remote clients use permitted snapshot data, interpolated positions and a local clock at the catalog rate. Packet timing can change the visible phase or combine several changes. There is no replicated clip clock or frame synchronization guarantee. A dedicated server needs no presenter.
- A first report, teleport, save restoration or explicit replay seek establishes a fresh baseline. Old damage and firing events do not play again. Normal replay playback uses the viewer tick. Seeking reconstructs ongoing activity and discards transient motion.
- `RTSAnimations 0` and `RTSAnimations 1` apply to the current local presenter. Replay has its own switch. Closing the viewer returns to the live setting. A new presenter starts enabled. `RTSAnimation <id>` reports the profile, state, age and local translation magnitude. Untracked or absent entities return `unavailable`.

Run `bash regression.sh presentation` for profile validation, state transitions, selection, replay and paired combat checks. The combat stage compares two fresh matches with identical orders. Both must produce 78 HP after the first hit, 66 HP after the second, a next-fire tick of 35 and identical state hashes at ticks 5 and 19.
