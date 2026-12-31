# Phase 9.7 — Actions and orders

[Phase 9](Phase9.md) · [Entity composition](EntityComposition.md) · [Scripts](Scripts.md) · [Acceptance](Testing.md#phase-97-actions-and-orders)

An action is a simulation operation such as Move. An order binding gives that operation a catalog-local name such as Advance. Build also binds a specific building. A player still selects the acting entities and supplies any destination or target.

## Run the example

Launch `bash play.sh manifest OrderKit` in a built checkout. OrderLab starts with a RelayForge from the FieldOrders catalog. In a fresh standalone session enter these console commands one at a time.

```text
RTSPause
RTSStep
RTSHistoryStart
RTSRun FieldOrders
RTSHistoryStop
RTSHistoryVerify
RTSStateHash
```

The [example script](../Scripts/FieldOrders.rts) lists bindings, trains FieldRig for 50 Metal, moves it one tick and stops it. The session remains paused. At tick 13 expect three recorded inputs and a verified history. Use `RTSResume` to continue playing.

For a manual comparison start a fresh match. Replace `RTSRun FieldOrders` with `RTSSelect 1`, `RTSProduce`, ten calls to `RTSStep`, then `RTSSelect 2`, `RTSMove 900 400 0`, `RTSStep`, `RTSStop` and `RTSStep`. The final state hash should match. The [Win64 comparison](CommandHistory.md#win64-order-comparison) also checks the editor and packaged game against each other.

## Discover and issue orders

`RTSOrders 301` lists bindings supported by the factory type. `RTSOrders 407` lists the worker's bindings. These are type capabilities. Acceptance also depends on the live selection, ownership, combat policy, visible targets, prices, queues, route and construction state. For example a stationary armed factory can stop an active attack. Stopping it while idle can return Restricted.

| Console or script example | Verb | Input |
| --- | --- | --- |
| `RTSOrder Deploy` | Produce | One factory |
| `RTSOrderOn Recall 1` | CancelProduction | Active queue item ID from `RTSProduction` |
| `RTSOrderAt Waypoint 800 100 0` | Rally | World position in cm |
| `RTSOrder ResetPoint` | ClearRally | One factory |
| `RTSOrderAt Advance 900 400 0` | Move | World position |
| `RTSOrderAt ContinueRoute 900 800 0` | AppendMove | Next waypoint |
| `RTSOrder Halt` | Stop | Current selection |
| `RTSOrderOn Extract 3` | Gather | Deposit entity ID |
| `RTSOrderOn Unload 4` | Deliver | Storage entity ID |
| `RTSOrderOn Engage 5` | Attack | Hostile entity ID |
| `RTSOrderAt RaiseForge 1800 900 0` | Build | Site for RelayForge |
| `RTSOrder AbortSite` | CancelBuild | Builder with an active site |

The last column describes the required context. Target numbers are examples. A new game starts with only the factory. Use `RTSSpawn 509` and `RTSSpawn 612` after the example script, then step once to create a deposit and storage. Use instance IDs from the log for `RTSOrderOn`. Type keys are used by `RTSOrders` and `RTSSpawn`.

## Author a binding

1. Open an [entity catalog](EntityCatalogs.md) in RTS Workspace. Under **Orders** add a row with a stable **Order ID** and one of the exact verbs in the table. IDs are case-insensitive within a catalog. Different IDs may use the same verb.
2. For Build, select a priced, buildable entity in the same catalog as **Building**. Leave that field empty for every other verb. At least one catalog type must support the action.
3. Run **Validate all**, save the affected assets and run `bash validate-content.sh`. Bindings enter the [manifest registry](Registries.md) by ID, verb and building key. Changing a binding changes compatibility. Row order does not matter.

Catalog orders are shortcuts to existing requests. An empty list preserves the native commands. The list does not restrict those commands or confer permission. Lifecycle, diagnostic and arbitrary console commands cannot be bound. To add a new simulation behavior, implement and test it in the engine first.

## Execution and verification

The portable `orderRules` table in `RTSModel.h` describes each action's channel, target form and capability. The command panel uses the capability checks. Movement and production RPCs check channel and arguments. The server identifies the issuer and resolves ownership. At execution the simulation checks the command shape and applies the live gameplay rules. The AI emits native actions directly. History records resolved inputs and replays the simulation without looking up display names.

Scripts validate syntax before dispatch. An unknown ID or a mismatched input form reports an error at dispatch and skips that order. Other script lines still run. A submitted order can fail later at the simulation tick.

`bash check.sh` covers rule lookup, malformed arguments, planner and direct orders, ownership and replay. `RTS.Foundation.Orders` checks catalog errors and the example definitions. Run that test with `-RTSCreateOrders` to create missing examples from ComposedFleet. Existing assets are skipped. The [architecture suite](Regression.md#architecture) compares native and scripted runs in both the editor and the packaged Development game.
