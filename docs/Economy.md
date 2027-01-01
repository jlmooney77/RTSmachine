# Resources and economy

[Phase 3](Phase3.md) · [Entity types](Capabilities.md) · [Console](Diagnostics.md) · [Tests](Testing.md)

Use [RTSConvert](Extensions.md) to exchange resources at a catalog rate. The authority checks available funds and storage before changing either balance.

Phase 3.1 lets each player inspect costs, reserve funds for a type and refund a reservation. The server owns the balances. A reservation holds the full price until refunded. It creates no unit or building. [Construction](Construction.md) reserves its own price on acceptance and consumes it at completion. [Production](Production.md) reserves the product price until deployment. A normal trade refund cannot cancel a site or production order. Diagnostic spawns remain free.

## Resource catalogs

The [ExchangeKit manifest](../Content/Manifests/ExchangeKit.uasset) launches [Markets](../Content/Games/Markets.uasset). Each entry uses the same five [Workshop types](EntityCatalogs.md) and different resource definitions. Use a built editor or set `RTS_ARCHIVE` to a current Development package.

| Entry | Resources | Last component of the Surveyor price |
| --- | ---: | --- |
| [Market1](../Content/EntityCatalogs/Market1.uasset) | 1 | 1 Ore |
| [Market2](../Content/EntityCatalogs/Market2.uasset) | 2 | 2 Water |
| [Market6](../Content/EntityCatalogs/Market6.uasset) (default) | 6 | 6 Fuel |
| [Market15](../Content/EntityCatalogs/Market15.uasset) | 15 | 15 Ink |

Each resource starts at 500 with capacity 1,000. The price for type 102 includes every key from 1 through the catalog size. Each amount equals its key. Type 101 retains its shared cost of 150 units of key 1.

```bash
bash play.sh manifest ExchangeKit Markets Market15
```

Open the console and run each line separately in standalone play.

```text
RTSPause
RTSCost 102
RTSBuy 102
RTSStep
RTSResources
RTSSave Ledger
RTSStep
RTSLoad Ledger
RTSCost 102
RTSRefund 102
RTSStep
RTSResources
```

After loading, the quote should show one reservation. Ore has 499 available and 1 held. Ink has 485 available and 15 held. Refunding returns every row to 500 available and zero held. The sandbox HUD wraps larger balances across rows. `RTSResources` prints the full list.

For a listen server use `bash play.sh host-manifest ExchangeKit Markets Market15`. In a second instance run `bash play.sh join-manifest ExchangeKit 127.0.0.1`. Buy from the joining player. Only that player should see a reservation. The host keeps the original balances.

### Author a price override

Duplicate a market under `/Game/EntityCatalogs` and give it a unique ID. Populate **Resources** and **Types**. In **Price Overrides** select a type key present in this catalog. Supply the complete price as positive resource costs. The override replaces that type's entire cost list for this catalog. Other catalogs retain their own prices. Omit the row to use the entity's costs. Empty overrides, repeated types, missing types, repeated resource keys and amounts above capacity fail validation. Labels must be unique ignoring case and cannot contain line breaks or the vertical bar used between balances.

Add the catalog ID to a game entry, save the assets, validate and repackage. The registry includes effective catalog prices, opening amounts, capacities and labels for explicit resources or overrides. Maintain stable numeric keys across revisions. Save compatibility checks use the numeric ledger configuration.

### Campaign resources

[ReserveRoute](../Content/Campaigns/ReserveRoute.uasset) adds Parts to the native two resources. Use `bash play.sh campaign ReserveRoute`. Run `RTSRun FinalStand`, `RTSCampaignSave Parts` and `RTSCampaignNext`. The first mission opens with 80 Parts. The grant is capped at 30 and the next opening saturates at 100. Run `bash play.sh resume Parts` in a new process to verify the same opening. See [carry limits](MissionTransitions.md#authoring-and-state-rules) and [checkpoint compatibility](CampaignPersistence.md#compatibility-for-authors).

The seven assets are tracked. The optional editor flag `-RTSCreateResourceCatalogs` with `RTS.Foundation.ResourceCatalogs` creates missing examples only.

## Native examples

Each new player starts with 500 Metal (key 1, limit 2,000) and 250 Energy (key 2, limit 1,000). The HUD shows available units, the storage limit and the amount held. Available plus held cannot exceed the limit.

| Type | Key | Metal | Energy |
| --- | ---: | ---: | ---: |
| Worker | 3 | 100 | 25 |
| Factory | 4 | 600 | 200 |
| Soldier | 5 | 300 | 100 |
| Outpost | 11 | 100 | 50 |

These prices are provisional. The factory intentionally requires more Metal than the starting balance. [Harvesting](Harvesting.md) fills worker cargo. [Delivery](Delivery.md) credits that cargo when it reaches an owned depot. Types 1, 2, 6, 7 and 8 have no price and cannot be purchased.

## Try a double purchase

In a fresh standalone game use the console one command at a time. Only the host can pause or step the simulation.

```text
RTSPause
RTSResources
RTSCost 5
RTSBuy 5
RTSBuy 5
RTSStep
RTSCost 5
```

Both orders wait for the tick. The first reserves 300 Metal and 100 Energy. The second fails with Insufficient funds. The quote shows Reserved=1 and the HUD shows 200 Metal and 150 Energy available. Each receipt includes the latest published balance, which may reflect several orders.

```text
RTSRefund 5
RTSRefund 5
RTSStep
RTSResources
RTSResume
```

Only one refund succeeds. The other reports No reservation. Balances return to 500 and 250. In a running multiplayer session, omit pause and step and compare balances on both players.

## Configure the rules

Edit Resources on the match definition Data Asset. Each row needs a unique positive key, a distinct nonempty label, a positive storage limit and an initial amount from zero through that limit. An empty list selects the two native resources. On each entity definition, add Costs rows with a resource key and a positive integer amount no greater than its limit. Duplicate and unknown resource keys fail initialization. An empty price means unavailable. Authored types never inherit native prices implicitly.

## Authority and lifetime

The [simulation ledger](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSEconomy.h) uses whole units. It checks every price component before transferring funds. Orders settle in server arrival order at the start of a fixed tick. The bounded queue accepts at most 1,024 pending requests. Each account tracks its own increasing request numbers. Unknown types and stale requests cannot debit an account. A credit is atomic. Workers request only the amount that fits and keep the rest on board. Held resources still occupy storage so a refund always fits.

The [controller adapter](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSEconomy.cpp) derives identity from the server PlayerState. Clients submit a type key, operation and sequence. Only the owning controller receives balance and receipt messages. Resource balances stay outside public entity snapshots. The HUD uses the most recent server confirmation. New player IDs get independent accounts. Accounts last for the match. A [returning reserved player](Reconnection.md) gets the current balance and continues after the wallet’s last admitted trade. Persistent balances across matches and allied storage remain open.
