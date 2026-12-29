# Design decisions

[Authored outcomes](MissionOutcomes.md) replace elimination for missions that opt in. This lets a final delivery or rescue win on the same tick as a loss. Priorities and array order decide conflicts without depending on event arrival order.

[Architecture](Architecture.md) · [Roadmap](Roadmap.md) · [Contributing](../CONTRIBUTING.md)

These decisions explain the current implementation and the circumstances that would justify a change. The [architecture guide](Architecture.md) maps the decisions to source files.

## 1. Keep the model portable

The game module depends on one RTSCoreRuntime module. The C++17 model owns gameplay state. Unreal code handles player identity, asset conversion, input, rendering and networking. This lets the standalone suite exercise gameplay without starting the editor. It also means each Unreal adapter needs its own integration tests.

The [mission authoring tools](MissionAuthoring.md) use a separate editor module so Slate property forms and UnrealEd stay outside the game dependency graph.

**Revisit when** several game modes need a shared runtime service. Keep adapters outside the portable headers.

## 2. Apply gameplay commands on the authoritative tick

The server allocates a [match-local owner key](Runtime.md) and publishes it through PlayerState. Trades settle first. It ages entities, expires them and processes admitted commands in arrival order. A newly created entity starts at age zero. Removal on an expiry tick can therefore return Missing. Queued work survives a simulation pause.

The default 20 Hz gives a 50 ms interval. The eight-step catch-up cap limits burst work but can leave time debt. The 1,024-command queue limits pending work. Ordered processing alone cannot guarantee replay across machines.

**Revisit when** measuring backlog under load or designing command sequencing, rate limits, acknowledgements and replay.

## 3. Store full 3D transforms and constrain individual types

The model uses double-precision centimeters, Z up and unit quaternions. The adapter translates Unreal rotations and degree inputs. A fixed plane, an altitude band and unrestricted space share the same representation. Visual scale has no effect on spatial queries.

**Revisit when** movement needs terrain height, changing surfaces, obstacle clearance or navigation costs. A flat altitude constraint cannot answer those questions. See [spatial rules](Spatial.md).

## 4. Use stable IDs and publish final state

Every match allocates increasing 64-bit IDs. Controller diagnostics currently target positive signed 32-bit IDs. Events are drained once. During catch-up the presenter collects changed IDs and looks up their final state. An entity that spawns and expires within one frame can leave two log records and no visible mesh.

**Revisit when** implementing persistence, reconnection or snapshot replication. Preserve the match GUID and ID high-water marks when restoring state. Audit adapter ID widths before exposing larger IDs.

## 5. Batch meshes and keep picking independent of physics

A transient presenter groups parts by mesh and palette. Stable instance handles allow removal without confusing a surviving entity with a swapped instance. Collision and navigation are disabled. Click tests use transformed part bounds. A curved surface can therefore register a hit at an empty corner of its box.

**Revisit when** geometry demands finer picking or profiling shows linear scans are too costly. Compare identical traces at 1k, 10k and 50k entities before choosing an index or Mass. Record tick latency, pick latency, memory and backlog. Those are proposed test sizes.

## 6. Keep the camera and selection local

Each controller owns its camera, selected IDs and groups. Input stays responsive while the model is paused. The server supplies initial camera bounds and focus. Expiry and removal prune saved IDs. A selection conveys player intent only. Movement orders independently validate control rights at execution.

**Revisit when** adding filtered visibility or split-screen views. Each remote controller currently smooths and picks its local mesh set. The server checks authority independently.

## 7. Snapshot designer settings at match start

Game and entity Data Assets configure the catalog, bounds, spawn positions, lifetime, selection and appearance. Initialization validates the catalog and spatial settings. Designers restart play to apply changes. This keeps a running match insulated from edits to its definitions.

**Revisit when** live editing becomes necessary. Define how existing entities and connected players receive a consistent revision before enabling it.

## 8. Separate static navigation from presentation

Plan on the authoritative model using a small visibility graph of static exclusion columns. This keeps the empty entry map playable without an Unreal NavMesh or a physics scene. The same graph works at every altitude. Mesh dimensions have no gameplay effect. Designers choose a shared clearance in centimeters. In open space, the planner takes a direct segment.

Mouse orders preserve elevation so moving an aircraft never silently lands it. Explicit XYZ orders can climb or descend. Each group member retains its XY offset at submission. A rejected destination preserves any current route.

**Revisit when** terrain, dynamic blockers or many unit sizes require per-agent clearance and richer navigation. Benchmark large simultaneous orders before expanding the 32-barrier budget. See [navigation tests](Testing.md).

## 9. Publish stable IDs through GameState

Use a shared Fast Array in open-information matches. In [fog matches](Intelligence.md), publish public match facts on GameState and maintain an owner-only Fast Array per controller. This keeps unseen entities and other players’ sight maps out of the client data. A client joining mid-match can receive the current values without a command history. Stable simulation IDs survive array reordering. Unreal manages delivery and per-connection changes. The server never consumes a client copy as simulation input.

**Revisit when** scaling beyond small matches. Membership changes refresh the visible set to clear indirect references. Measure initial transfer size, change rate and engine Fast Array limits before selecting a partitioning strategy.

## Derive capabilities from validated type data

A separate role enum would duplicate the meaning of speed restrictions, product keys and gameplay attributes. The [catalog](Capabilities.md) derives capabilities from those fields. Only the native presentation uses reserved keys for prototype meshes. The portable tests cover forward product references and invalid combinations. Reconsider this design if gameplay needs temporary capability changes or multiple products per facility.

## Hold whole resource units at tick settlement

Use positive integer prices keyed by resource. Check an entire price against the latest available balances before transferring any part to held funds. Reservations stay within capacity so an exact refund cannot overflow after a deposit. The [ledger](Economy.md) keeps counts per type and accepts requests only in increasing sequence order per player. No currency or issuer fields come from a client. The portable tests exercise two competing debits and repeated refunds. Construction and [production](Production.md) identify holds by job kind and ID so a site and an order can share the same number without sharing funds. A blocked exit retains the hold and completed work. Charging on deployment allows a full refund until a unit exists.

## Keep stock, cargo and balances separate

During [harvesting](Harvesting.md), the authority transfers whole units from a shared deposit to one worker at a time. Ascending worker ID resolves simultaneous demand reproducibly, although lower IDs have priority. The portable competition test checks conservation and stops workers still traveling when another takes the last units. Open-information snapshots include cargo and source IDs. Fog strategies hide foreign harvesting orders and configure cargo disclosure separately.

## Treat depots as access points to player storage

A stationary [depot](Delivery.md) accepts the owner's cargo into the existing per-player account. No depot holds an independent balance. This makes destruction safe for previously delivered goods and prevents a new depot from bypassing capacity limits. At arrival the authority computes free space after held funds, credits only what fits, then removes exactly that amount from the worker. The portable two-worker test covers a partial second delivery and a subsequent refund. Revisit this choice if localized inventories or allied delivery become gameplay requirements.

Workers choose the closest reachable owned depot by 3D distance, with lower ID winning a tie. This deterministic rule can favor a longer detour around barriers. Reconsider route cost if maps with complex obstacles become common. Explicit unload orders end at storage so players can interrupt automatic return trips.

## Reserve by site and close the footprint at completion

[Construction](Construction.md) has two distinct commitments. The worker reserves land and the full price when a validated order starts. A cancellation before completion returns all held funds, even after partial work. No job can be refunded through the general trade API. The site becomes a building with the same ID when work is complete and the footprint is clear. This avoids trapping moving workers and lets clients keep stable visual handles.

Rebuild the visibility graph on completion and removal. Replan intersecting routes from the current position through each outstanding destination. Unreachable routes stop. The [portable tests](../Tests/model.cpp) verify route detours, queued destinations, cancellation and occupancy. Reconsider partial refunds when construction consumes materials progressively.

## Resolve explicit attacks in ID order

[Combat](Combat.md) measures 3D range between centers so altitude affects firing and pursuit consistently. Navigation obstacles limit movement. A separate visibility policy would be needed for cover. The server stores the earliest next firing tick on the unit so issuing another order cannot accelerate fire. Immediate damage gives lower IDs priority when both weapons could kill on the same tick. Revisit that choice if simultaneous fire becomes a game requirement.

## Resolve defeat at the end of the tick

[Match rules](Outcome.md) are opt-in so diagnostics and existing sandboxes remain usable. Capture eligible owners once. Evaluate all objectives from one state after movement, before removing defeated assets. This prevents cleanup order from choosing the winner. Zero survivors means a draw. The final tick stops both normal advancement and manual stepping. Clients display the server result even if they connect after the last entity disappears.

## Keep the reference match opt-in

Existing scripts depend on the starter vehicle and deterministic IDs. [Reference play](Reference.md) adds two bases to a fresh world only when requested. Practice uses the second roster slot for a passive owner. The [multiplayer test](../Tests/Regression/full/reference.sh) checks the same objective with two live connections. Revisit these fixed seats when implementing reconnect or lobby support.

## Validate a mission before admitting players

The server resolves one mission ID under `/Game/Missions` and copies the validated fields into the [portable runtime](MissionDefinitions.md). Data changes take effect on the next launch. Schema 1 consumes a slot after queuing a starter. Schema 2 reserves human seats before deployment. Additional logins have no account. The [rejection test](../Tests/Regression/quick/mission.sh) checks that an invalid ID cannot fall through to a sandbox start, even when Unreal continues calling the game mode. Revisit admission when reconnect identities are available.

## Deploy all schema 2 seats together

[Mission rosters](MissionRosters.md) use the same validated catalog and economy as live orders. The simulation holds at tick zero while players connect. The last human admission prepares a temporary copy of the empty model, opens all wallets and processes the ordered spawns. Only a complete first tick replaces the live model. The name table binds actual spawn IDs and remains separate from later spawns. The [roster regression](../Tests/Regression/full/roster.sh) uses the reference gameplay test to check the result. Revisit the seat reservation policy with lobby and reconnect support.

## Keep mission state on the simulation clock

[Timers](MissionTimers.md) count committed simulation steps so a long frame, a manual step and normal playback agree on the expiration tick. Fixed values use integer thousandths to preserve exact arithmetic. The server resolves the requesting controller's slot and filters [mission fields](MissionVariables.md) before sending a report. This keeps private runtime changes out of shared snapshots. Revisit update frequency when a persistent mission display needs live values.

## Count completed work for objectives

[Mission objectives](MissionObjectives.md) read committed delivery, construction and production events before the existing publisher drains them. Balance differences would obscure spending and entity counts would include administrative spawns. Dependency order makes failure propagation independent of asset order. A newly unlocked child starts counting on the following tick so a single delivery cannot complete successive steps in a chain.

## Follow actual movement segments through regions

A vehicle can enter and leave a [region](MissionRegions.md) between two tick snapshots. A straight line from the first to last position can also cut across a corner the unit never visited. Missions with regions record each accepted route segment in the model, then clip it against the filtered boxes. Teleports change membership at their destination. The next simulation tick clears the movement records. Missions without regions leave recording off.

## Evaluate triggers after collecting tick events

[Mission triggers](MissionTriggers.md) consume a fixed sequence of events from the committed tick. Due work runs before new rules. Later rules can observe successful writes immediately. Timer actions affect future countdowns. Reserving one-shot rules when scheduling prevents double payment during the delay. Applying one action list to a temporary mission state prevents partial updates when arithmetic overflows.

## Commit gameplay actions together

A rejected spawn must leave the wallet, flags and entity IDs intact. [Gameplay actions](MissionActions.md) work on a copy of the simulation and group bindings. Successful lists publish the draft and deliver notices to the owning controllers. The 16-list limit bounds the number of model copies per tick. Review copy costs before using dense waves in larger missions. Action-generated region entries update occupancy immediately and reach trigger evaluation next tick.

## Recording a change

Give the decision a descriptive heading. State the problem, chosen behavior, consequence, supporting test and condition for reconsideration. When replacing a decision, identify its successor so readers can follow the change.
