# Phase 9.11 — Dynamic interfaces

[Phase 9](Phase9.md) · [Command HUD](HUD.md) · [Gamepad](Gamepad.md) · [Acceptance](Testing.md#phase-911-dynamic-interfaces)

[InterfaceKit](../Content/Manifests/InterfaceKit.uasset) opens [InterfaceLab](../Content/Games/InterfaceLab.uasset). Its three entries use the same [Ledger HUD](../Content/HUDs/Ledger.uasset) with different catalogs. Exit the current game before launching another entry.

## Try the 15-resource market

```bash
bash play.sh manifest InterfaceKit
```

1. Select the Assembly Bay with a click, the **Next** button or `RTSSelect 1` in the development console.
2. The strip at the top shows three resources at a time, ordered by numeric resource key. Each tile shows the available amount, capacity and amount held. When an order has a cost, the second line shows the amount for that resource. Use the arrows or **[** and **]** to move between pages. Both ends wrap.
3. Hover over **Recruit Surveyor** to see the explanation. On page 5 of 5, Ink costs 15 per unit. The price comes from the Market15 override. Select Recruit once. The queue shows the production progress. After completion, Ink reads 485/1000 and Ore on page 1 reads 499/1000.
4. Queue another unit and use **Refund** before it completes to return the reservation. Pause with `RTSPause` and use `RTSStep` to examine individual ticks.

![Ledger showing the final three resource costs and the Recruit Surveyor controller selection](images/LedgerOrders.png)

## Compare the other catalogs

```bash
bash play.sh manifest InterfaceKit InterfaceLab Field
bash play.sh manifest InterfaceKit InterfaceLab Research
```

**Field** starts with RelayForge. Choose **Recruit Field Rig**. Select the new rig, choose **Place Relay Forge**, click a site and confirm the preview. The first catalog Build binding supplies building type 301. A HUD construction key supplies the fallback when no Build binding exists.

![Field Rig selected with the Place Relay Forge command and its 120 Metal cost](images/LedgerField.png)

**Research** uses TrialRules. Select RelayForge and hover over the disabled Recruit order. It requires the licensed rule. On a fresh standalone run, use the console to enter `RTSResearch Permit` after the opening condition becomes true. Check `RTSRules` and `RTSTechTree`. The requirement comes from [catalog rules](Rules.md). The HUD leaves the rule and payment decisions with the authority.

## Controller controls

With default Xbox Series S bindings, open **Orders** with D-pad Up. Use D-pad Up/Down or tilt and release the left stick to change rows. Use **LB / RB** to cycle resource pages while the list is open. **A** accepts, **B** backs out. PlayStation-style labels use L1 / R1, Cross and Circle. The footer follows button remapping. For movement, rally or construction, aim with the camera and confirm at the reticle.

The list uses the same command slots as the mouse panel. Disabled rows carry a dash and show the reason when highlighted. Selection or target changes invalidate stale button presses. The server checks the actual order again. Local authority views explain unmet production rules and missing funds. Remote clients show replicated balances, catalog prices and queue state, and receive authority feedback when a request fails.

## Author an interface

1. Duplicate Ledger in `/Game/HUDs`, give it a unique **Hud Id**, and enable **Dynamic**. Assign the asset to **Presentation → Command HUD** on a game that uses catalog entries or [composed scenarios](Scenarios.md).
2. Add **Controls** rows for existing panel verbs. Each row needs a unique verb, a caption of 1–24 characters and help of 1–96 characters. Use `Produce`, `CancelProduction`, `Build`, `CancelBuild`, `Rally`, `ClearRally`, `Move`, `Gather`, `Deliver`, `Attack` or `Stop`. AppendMove remains a separate queued movement command.
3. A control changes the caption and help for an existing action. Other verbs use the first matching catalog order name or the standard caption. Product and building names come from catalog display names. Choose short labels so the text fits at smaller resolutions.
4. Run [content validation](ContentValidation.md) and inspect the examples in normal, compact and high contrast modes. The standard HUD and radial controller menu remain available when Dynamic is off.

## Automation

`bash check.sh` verifies paging, hit regions, controller row mapping and disabled or stale input. `RTS.Foundation.DynamicInterfaces` checks assets and invalid control definitions. The [architecture suite](Regression.md#architecture) renders Exchange and Research on both targets. It exercises the paging hit boxes and controller menu handler, checks the 15-resource payment and rejects a locked training order. Physical controller acceptance is separate.
