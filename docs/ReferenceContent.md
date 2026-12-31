# Phase 8.14 — Reference content and validation

[Phase 8](Phase8.md) · [Front end](FrontEnd.md) · [Authoring](Authoring.md) · [Acceptance checks](Testing.md#phase-814-reference-content-and-validation)

## Play the same scenario twice

Set `UE_ROOT` to your UE 5.9 installation and run these commands from the project root.

```bash
bash build.sh
bash play.sh menu ReferenceField
```

Choose **Polar Field**, leave **Patrol** selected and press **Play**. Select the vehicle with **Next**. Right-click the gold diamond on the tactical map for each objective in order, waiting for the objective to change before issuing the next order. Reach Ridge, Beacon and Extraction to win. Return to the library and repeat with **Cinder Field**.

| [ReferenceField](../Content/FrontEnds/ReferenceField.uasset) game | Theme | Command HUD | Tactical map |
| --- | --- | --- | --- |
| [PolarField](../Content/Games/PolarField.uasset) (default) | Glacier | FieldOrders, full | SectorMap, square grid |
| [CinderField](../Content/Games/CinderField.uasset) | Ember | CompactOrders, compact | SurveyMap, wider extent |

Saved [local settings](Settings.md) can override HUD sizing and contrast. Compare with the Standard preset if both layouts look alike. The automated runs use separate user directories.

![Polar Field with the full order panel and square grid](images/PolarField.png)

![Cinder Field with compact orders and a wider tactical grid](images/CinderField.png)

## Exercise the terrain and cues

Start a fresh **Ridge** session for each game. The commands below are alternatives to selecting Ridge from the menu. Close one session before starting the next.

```bash
bash play.sh game PolarField Ridge
bash play.sh game CinderField Ridge
```

Open the Unreal console and enter `RTSRun Effects` once. The [example script](../Scripts/Effects.rts) spawns units, damages and heals a unit and orders an attack. Run `RTSStateHash` at tick 22, then `RTSStep` and `RTSStateHash` at tick 23. Compare corresponding ticks across games on the same build. Starting with a fresh game matters because the script addresses specific entity IDs.

## Compare a packaged build

Run the [integration suite](PresentationIntegration.md) to repeat Patrol and Ridge with both the editor and a native Development package. The comparison adds timing and capture checks to the 8.14 scenario checks.

## What the examples share

Each game defines its own standalone entries. Patrol points to OperationNorthernPass. Ridge points to the Workshop catalog on the Ridge map in RelayWorld. Both games reuse BasicForms, four effect definitions and four audio definitions. The ReferenceField menu lists only these two games, even if the default library contains other projects. No production theme or faction is required.

The [Unreal test](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSReferenceContentTests.cpp) checks the menu, bindings, entries and cue counts. It also tries the valid Pass map in place of Ridge, an empty audio list and the other game's theme on transient copies. Those edits would undermine the comparison. Duplicate the assets under new IDs to experiment without changing the baseline.

Run `bash validate-content.sh` for project validation and `bash regression.sh presentation` for the complete comparison. The [runtime stage](../Tests/Regression/full/reference-content.sh) checks menu travel and return, both Patrol victories and both Ridge hashes. It captures Patrol at 1280 × 720 and runs Ridge without rendering or sound. Review the captures for layout and use a normal game session to check sound. Matching hashes cover the two sampled checkpoints in this scenario.
