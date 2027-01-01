# Phase 9.14 — Reference games

[Phase 9](Phase9.md) · [Package builder](IndependentPackages.md) · [Manual checks](Testing.md#phase-914-reference-games)

Choose the smallest example that exercises the feature you want to change. These are generic development fixtures. All four use the same native runtime.

| Start from | What changes | Editor launch | Console demonstration |
| --- | --- | --- | --- |
| [Courier](../Packages/Courier.json) | One mobile cart and a queue of destinations | `bash play.sh manifest CourierKit` | `RTSRun CartRoute` |
| [Intercept](../Packages/Intercept.json) | Armed units, a human seat and an AI patrol | `bash play.sh manifest InterceptKit` | `RTSRun GuardLine` |
| [Mill](../Packages/Mill.json) | Conversion, storage and production | `bash play.sh manifest MillKit` | `RTSRun RollCart` |
| [Permit](../Packages/Permit.json) | Research unlocks production and a win condition | `bash play.sh manifest RuleKit` | `RTSRun RuleTrial` |

Build the editor first. In a fresh match open the development console with **~** and run the command in the last column once. Each demonstration pauses and advances the simulation. Use `RTSResume` to continue an unfinished match. Exact ticks below assume the script starts at launch. Manual runs can start later.

## Courier — a minimal movement game

[Courier](../Content/Games/Courier.uasset) opens Route with [SoloRoute](../Content/EntityCatalogs/SoloRoute.uasset). The only type, [Cart](../Content/Entities/Cart.uasset) (801), uses Treads. Combat, abilities and AI are off. Try these commands individually in a running match.

```text
RTSSelect 1
RTSOrderAt Go 260 0 0
RTSOrderAt Next 260 260 0
RTSPosition 1
```

[CartRoute](../Scripts/CartRoute.rts) checks the intermediate position as well as the final one. The cart travels east 260 cm and then turns north 260 cm. `Go` replaces the current destination, `Next` appends one and `Halt` stops the cart.

## Intercept — combat against a patrol

[Intercept](../Content/Games/Intercept.uasset) opens Crossfire. It uses TwinBases on LongDeck, the CrystalFleet catalog and DeckPatrol with 1,600 cm of vision. You control West at the South start. The North patrol moves and fires on visible opponents. Combat and AI are enabled, abilities are disabled. Select a FieldRig and right-click a visible enemy to attack. Use `RTSAIStatus` to inspect the opponent.

[GuardLine](../Scripts/GuardLine.rts) leaves the defenders in place so each build faces the same attack. Compare the first and last AI reports. The launch-time run reaches 40 decisions and records movement and attacks without rejected orders. The scenario reuses the [PlannerLab patrol bindings](GeneralizedAI.md) and stores its own entry and vision value. PlannerLab itself is unnecessary in the isolated game.

## Rolling Mill — an industrial production game

[RollingMill](../Content/Games/RollingMill.uasset) opens Shift. [AssemblyShift](../Content/EntityCatalogs/AssemblyShift.uasset) starts with a stationary [Press](../Content/Entities/Press.uasset) (802), 100 Scrap (31) and zero Plate (32). It requires the [Exchange provider](Extensions.md). Combat, abilities and AI are off.

In a running match select the press with `RTSSelect 1`. `RTSOrder Roll` initially fails because a cart costs 20 Plate. Issue `RTSConvert 71` twice and wait one tick. Each trade converts 25 Scrap into 10 Plate. Issue `RTSOrder Roll` again. The press holds the 20 Plate for eight ticks, then delivers a cart. Check `RTSResources` for 50 Scrap and zero Plate with nothing held. Use `RTSSelect 2` and `RTSOrderAt Dispatch 600 0 0` to move it.

[RollCart](../Scripts/RollCart.rts) demonstrates both the rejected and accepted orders. The cart is the same asset that Courier uses. Its price and Dispatch command belong to the mill catalog.

## Build a fourth configuration without changing code

The fourth example packages the existing [research trial](Rules.md). The checked-in result is [Packages/Permit.json](../Packages/Permit.json). To repeat the exercise from the project root, choose a fresh filename such as `Packages/MyPermit.json` and save this definition.

```json
{
  "schema": 1,
  "profile": "MyPermit",
  "manifest": "RuleKit",
  "scripts": ["RuleTrial"]
}
```

1. Pick a unique profile so the new game gets separate saves and settings. The manifest selects RuleLab and the Trial entry. The script list is an allowlist of filenames without extensions.
2. Set `UE_ROOT` as described in [Independent packages](IndependentPackages.md). Run `bash package-game.sh MyPermit` on Windows. The script prints a new run directory.
3. Inspect `mypermit/Windows/Package.json`. Check for RuleKit, RuleLab and TrialRules. The only script should be RuleTrial. Keep the whole Windows directory when copying the game.
4. Launch `mypermit/Windows/RTSmachine.exe`. Run `RTSRun RuleTrial` in a fresh game. The trial researches Permit and trains a FieldRig. Check `RTSOutcome` for victory by `firstrig` and `RTSResources` for 425 Metal.

This exercise creates a package configuration and reuses existing gameplay. To change the rules themselves, duplicate the catalog, game and manifest in the editor, assign unique IDs, reconnect the entry and root, then select the new root in the package file. The library currently contains 20 manifests. If you add another, use [explicit manifest joins](Registries.md#multiplayer-compatibility) for multiplayer.

## Build and verify all four

```bash
bash package-game.sh Courier Intercept Mill Permit
```

Each lowercase profile folder contains a separate `Windows/RTSmachine.exe`. This command audits contents and checks same-name saves, histories and volume preferences across restarts. Run `bash regression.sh reference-games` for the focused packaging suite. The [Windows architecture suite](Regression.md) also runs [reference_games.py](../Tests/Regression/reference_games.py) with the four scripts. It compares the final simulation hash for each editor and package pair, checks outcomes and records `reference-games/games.json`. It retains Polar Field and Cinder Field as separate presentation controls.

The initial UE 5.9 Win64 comparison recorded these launch-time results. Use the per-run report when reviewing intentional changes. The verifier checks behavior and agreement across targets on each run.

| Package | Script ends at tick | Simulation hash |
| --- | ---: | --- |
| Courier | 23 | `AA55EF671EA5905C` |
| Intercept | 161 | `27B66E6909F1D745` |
| Mill | 12 | `196206E1CAA60B57` |
| Permit | 15 | `8E1F0C83813DD731` |

The checked-in Unreal assets are ready to use. To regenerate missing examples run `RTS.Foundation.ReferenceGames` in the editor with `-RTSCreateReferenceGames`. Creation uses the existing Treads, AssemblyLine and PlannerLab assets and leaves existing files intact.
