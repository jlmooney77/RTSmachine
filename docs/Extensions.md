# Phase 9.12 — Extensions

[Phase 9](Phase9.md) · [Module boundaries](Modules.md) · [Acceptance](Testing.md#phase-912-extensions)

## Try a conversion

Build the project, then run `bash play.sh manifest ExtensionKit`. [ExtensionKit](../Content/Manifests/ExtensionKit.uasset) selects [ExtensionLab](../Content/Games/ExtensionLab.uasset) and its Desk entry. Open the console in a fresh game and issue one command per line.

```text
RTSPause
RTSResources
RTSConvert 41
RTSStep
RTSResources
```

The account starts with 500 Ore and 500 Water. The receipt says `Converted` and the balances become 460 and 514. Run `RTSResume` to continue. In a running match the next tick settles the order automatically. Scripts accept the same conversion command.

## Author a catalog

Open [ExchangeDesk](../Content/EntityCatalogs/ExchangeDesk.uasset) under EntityCatalogs. It copies Market2 and adds one row to Extensions.

| Field | Example | Meaning |
| --- | --- | --- |
| Provider | Exchange | Case-insensitive ID of a registered native provider |
| Revision | 1 | Exact provider contract expected by the definition |
| Required | Off | Omit the command if this provider is absent |
| CommandId | 41 | Positive number unique within this catalog |
| Parameters | Input 1, Output 2, Units 20, Yield 7, Batches 2 | Two batches of 20 Ore for 7 Water each |

Exchange accepts exactly these five case-sensitive integer parameters. Resource keys must exist and differ. Quantities must be positive and each total must fit its resource cap. The account needs enough spendable input and room for the full output, including space occupied by held funds. A failed leg leaves both balances intact. Conversion has no refund operation.

## Add or remove a provider

Use only trusted C++ modules. A plugin runs with the privileges of the game. A catalog can select a registered provider by name. It cannot supply a library path or execute a script as a provider.

1. Follow the [RTSExchange descriptor](../Plugins/RTSExchange/RTSExchange.uplugin) and [module rules](../Plugins/RTSExchange/Source/RTSExchange/RTSExchange.Build.cs). Depend on RTSCore and RTSCoreRuntime. Load the runtime module at PostDefault before catalogs are resolved.
2. Implement [IRTSConversionProvider](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSExtensions.h). Register a unique ID, the supported API number, a positive recipe revision and the provider instance in StartupModule. IDs allow 1–48 ASCII letters, digits or underscores. API 1 requires a compatible engine build. Rebuild native modules when changing engine or interface versions.
3. In Compile, validate parameters and produce one fixed input and output. Use checked integer arithmetic. Avoid clocks, randomness and external state. Validation can compile the same catalog repeatedly. Change the revision when semantics change.
4. Unregister the same instance at shutdown. Registration, compilation and removal run on the game thread. Keep the provider alive throughout compilation. The simulation owns a copy of the rates, with no pointer back into plugin code.
5. Restart the editor game with `-DisablePlugins=RTSExchange` to try the fallback. To ship without the example, omit the RTSExchange plugin directory from a clean checkout and rebuild and cook. Keep the core catalog. No core source or asset class depends on the example module.

A catalog allows 32 commands and 32 parameters per row. Even skipped optional rows reserve their command IDs. A missing required provider, an installed revision mismatch or a rejected recipe fails catalog validation. Compilation publishes the complete result only on success.

## Authority and compatibility

The server derives the owner from the connection and settles commands in trade order. Negative trade types encode conversions internally, so command 41 appears as type -41. Positive types remain purchase keys. The client sends no rates. Stale requests and unavailable commands fail before settlement.

Resolved rates, normalized provider IDs and revisions contribute to the manifest registry, content fingerprint and state digest. Use matching configurations on peers. A save made with active rates requires matching content. The snapshot schema adds 32 for active conversions. Without rates, the prior archive layout remains in use.

`RTS.Foundation.Extensions` checks the registry and fixtures. Pass `-RTSCreateExtensions` to that editor test to create missing example assets. The architecture suite checks the enabled editor and packaged game, plus the editor with the example disabled.
