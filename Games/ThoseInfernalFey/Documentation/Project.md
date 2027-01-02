# Those Infernal Fey — project guide

[Game design](GameDesign.md) · [Roadmap](../../../docs/Phase10.md) · [Packaging](../../../docs/IndependentPackages.md)

## Launch the Proving Ground

Use the existing RTSmachine UE 5.9 checkout. Close the editor for the build, set `UE_ROOT` to the engine installation and leave `RTS_ARCHIVE` unset. In Bash at the repository root run

```bash
bash build.sh
bash play.sh ThoseInfernalFey
```

If the launcher reports a binary mismatch, [check the selected Unreal installation](../../../docs/CrossPlatform.md#switching-unreal-installations) before rebuilding.

This opens the standalone Proving Ground on the engine Entry map. The [Trustee](Art.md) carries a pick and lantern. The cap band and sleeves display player color. In the console, run `RTSRun TIFPatrol` once on a fresh start. The script pauses, selects #1 and advances the simulation to tick 23. Check `RTSPosition 1` for key 1001 at (520, 0, 0) cm. To move again, select it, issue `RTSOrderAt Travel 0 0 0` and run `RTSResume`. Use `RTSSave Trial` to save, close the game and run `bash play.sh load Trial ThoseInfernalFey` to restore.

This scene tests launch, movement and persistence. Combat, abilities and AI are off. The second faction, mining, buildings, rituals and victory conditions belong to later milestones. The first two-faction skirmish is scheduled for 10.10.

## Content ownership

Use the shared `RTSmachine.uproject` and RTSCore modules. The [design contract](../Design.json) and [source material](../../../Themes/ThoseInfernalFey/) stay outside the cooked game. Unreal reads the following native assets. The project uses a game-specific subfolder inside each existing discovery root.

| Asset under Content | Responsibility |
| --- | --- |
| `Manifests/ThoseInfernalFey/TIFCore` | Manifest, system switches and allowed game |
| `Games/ThoseInfernalFey/ThoseInfernalFey` | Standalone default entry `ProvingGround` |
| `EntityCatalogs/ThoseInfernalFey/TIFOpening` | Starter type, `Travel` → Move and `Halt` → Stop |
| `Entities/ThoseInfernalFey/TIFTrustee` | Design ID `trustee`, entity ID `Trustee`, simulation key `1001` |
| `Models/ThoseInfernalFey/SM_Trustee` | Grounded worker mesh with two material slots |
| `Models/ThoseInfernalFey/M_Facet` | Unlit vertex paint |
| `Animations/ThoseInfernalFey/TrusteeMotion` | Idle, Move, Harvest and Build poses |

Edit the committed definitions in Unreal. Use the [art pipeline](Art.md) to regenerate geometry and motion. Keep keys stable across title or model changes. Add future types under the same family layout, register their dependencies, update the expected asset list in [the project regression](../../../Tests/Regression/fey_project.py) and review save compatibility. The editor test's optional `-TIFCreateAssets` flag seeds missing initial assets only. Restore tracked assets from Git for normal recovery.

## Profile and distribution

The shortcut and `bash play.sh manifest TIFCore` select `game_thoseinfernalfey`. Use these instead of a bare game ID to include the manifest and profile. Under the active user directory, look in `Saved/Profiles/game_thoseinfernalfey/SaveGames/Matches` and `Saved/Profiles/game_thoseinfernalfey/CommandHistory`. Settings use profile-specific INI sections. The editor can still discover other games. Use an independent package for a restricted content set.

On Win64 run `bash package-game.sh ThoseInfernalFey`. The [package definition](../../../Packages/ThoseInfernalFey.json) includes only [TIFPatrol](../../../Scripts/TIFPatrol.rts) as a command script. Open `.out/Independent/run_<id>/thoseinfernalfey/Windows/RTSmachine.exe` from the printed run. Keep the entire Windows directory together. The package selects its manifest and profile at startup. Check `Windows/Package.json` for the registry fingerprint and project asset list. Engine resources are separate.

Run `bash regression.sh fey` for [automated acceptance](../../../docs/Regression.md#those-infernal-fey-project). The Win64 run also builds Courier as an isolation control.
