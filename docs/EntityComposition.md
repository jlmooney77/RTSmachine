# Phase 9.6 — Entity composition

[Phase 9](Phase9.md) · [Entity catalogs](EntityCatalogs.md) · [Acceptance](Testing.md#phase-96-entity-composition)

Run `bash play.sh manifest AssemblyKit` in a built checkout. The manifest opens AssemblyLab's Field entry with the ComposedFleet catalog. The match starts with a RelayForge. The remaining types are available to produce or spawn.

| Key | Entity | Capabilities | What to check |
| --- | --- | --- | --- |
| 301 | RelayForge | PulseGun, AssemblyLine, FoundationPad | A stationary building trains FieldRig in eight simulation ticks. |
| 407 | FieldRig | Treads, Extractor, ToolArm, PulseGun | A mobile worker gathers, builds and attacks. Both armed types use the same weapon. |
| 509 | AlloyVein | OrePocket | Holds 400 units of resource 1. |
| 612 | FieldDock | ReceivingDock | Accepts deliveries. |

## Verify a match

In a new standalone match, enter these commands one at a time in the Unreal console.

```text
RTSPause
RTSStep
RTSType 301
RTSType 407
RTSSelect 1
RTSProduce
```

Run `RTSStep` ten times to process the order and finish training. Use `RTSPosition 2` and `RTSResources` to check for type 407 and 450 Metal. Run `RTSStateHash`, `RTSSave Fleet`, `RTSStep`, `RTSLoad Fleet` and `RTSStateHash`. The restored tick and hash must match the first pair. Saving replaces any previous Fleet slot. Use `RTSResume` for continuous play.

## Compose a type

1. In the Content Browser create an **RTS Capability Definition** data asset in `/Game/Capabilities`. Set a unique stable Capability ID and select a kind. Only fields for that kind contribute to the result. All numeric capability values must be positive and finite.
2. Create an **RTS Catalog Entity** under `/Game/Entities`. Set its ID, display name, catalog key, max health, lifetime, spawn, optional altitude limits, costs and visual settings. A lifetime of zero makes the type permanent.
3. Add assets to **Capabilities** in any order. Each kind and ID can occur once. IDs ignore case. Multiple entities can reference the same asset. Editing it affects all users.
4. Keep inherited gameplay fields for attached capabilities at their defaults. Reset **all** flat capability fields before switching modes, including Stationary off, speed 500, production ticks 40, Storage off and other capability numbers zero. An empty list selects the original [flat fields](EntityCatalogs.md). A nonempty list starts stationary and gains movement only through Mobility.
5. For Production, set the entity's **Product** to a distinct mobile entity in this catalog. Its numeric key follows the referenced asset. Price products and buildable types using their own costs or [catalog overrides](Economy.md#resource-catalogs). Update numeric price overrides and scenario references yourself when changing keys.
6. Add the types to an entity catalog. The first type is the starter. Select this catalog in a game entry. In **Window → RTS Workspace**, follow the links from RelayForge to PulseGun and FieldRig. Run **Validate all**, save, then run `bash validate-content.sh` before cooking.

| Kind | Fields | Constraints |
| --- | --- | --- |
| Mobility | Speed in cm/s | Enables movement |
| Harvest | Cargo capacity and gather rate | Requires Mobility |
| Builder | Build rate | Requires Mobility |
| Weapon | Damage, cooldown ticks and range in cm | Mobile or stationary, excludes deposits |
| Production | Production ticks | Stationary, excludes deposits, requires Product |
| Deposit | Resource key and initial stock | Stationary, valid catalog resource |
| Storage | None | Stationary, excludes deposits |
| Construction | Work and footprint half width in cm | Permanent, stationary, excludes storage and deposits |

## Compatibility and tests

A catalog compiles the parts into the same simulation definition used by orders, snapshots and saves. Invalid combinations fail before launch. Shared assets do not add per-unit objects to the simulation. Prototype defaults now live in `RTSReference.h`. Scenario-specific selection of reference defaults remains scheduled for Phase 9.9.

[Manifest registries](Registries.md) include part IDs and kinds, resolved stats, production keys and effective prices. Reordering parts preserves their meaning. Preserve shipped keys for existing saves. Renumbering a new catalog does not migrate saves made with different rules.

`RTS.Foundation.Composition` checks the tracked examples and invalid drafts. To recreate missing fixtures, pass `-RTSCreateComposition` while running that editor automation test. Existing packages are skipped. The [architecture suite](Regression.md#architecture) checks production and restore in editor and cooked runs.
