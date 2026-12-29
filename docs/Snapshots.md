# Phase 2.5.0 | Authoritative entity snapshots

[Project home](../README.md) · [Controls](Controls.md) · [Testing](Testing.md)

The server owns the simulation. Without fog, clients receive the same entity list through Unreal GameState replication. With fog, each commander receives an [owner-only view](Intelligence.md) of permitted entities. A late joiner receives the current set, including entities that existed before login. A [returning commander](Reconnection.md) also receives a fresh view, including allowed remembered contacts. The client does not replay the match.

[Match outcomes](Outcome.md) use the header with ID zero. It records the start and end ticks, objective key, winner ID and sorted participant and defeated lists. End tick zero means no final result. A finished match with winner ID -1 is a draw. The digest includes these fields even in an empty world. The server publishes a roster change even when no entity changed.

## Compare two windows

1. Use the [two-player PIE setup](Testing.md#two-player-authority-test) with the native game mode. Wait for both starters. Filter the editor Output Log by `LogRTS`.
2. Run `RTSNetStats` in each game console. `Snapshot pending` means the GameState or initial header has not arrived yet. Retry after connection. A ready view with `entities=0` is a valid empty world.
3. Run `RTSNetEntities` in each window. Compare IDs, player IDs, type keys, XYZ in centimeters and quaternion components in X, Y, Z, W order. Array order can differ. The server reads its publication state and the remote player reads locally received data. Neither command requests a fresh copy.
4. Choose the host's ID using the mint row on the host HUD. Assuming it is 1, run `RTSPause | RTSTeleport 1 120 -80 50 | RTSRotate 1 0 90 0 | RTSStep` on the host. Substitute the correct ID if necessary. After network delivery, both listings should show the new XYZ and matching orientation.
5. On the host, run `RTSSpawn 2 | RTSStep`. Confirm the new beacon on the client. Enter `RTSResume` on the host. At the default 20 Hz the beacon expires after about two seconds. Confirm its ID disappears.
6. Try `RTSRemove 1` from the remote client using the host's ID. Expect Forbidden and no change. Repeat from the host and verify the ID disappears on both sides.

## Reading the listing

```text
Snapshot tick=42 entities=2
Net #1 owner=P256 key=1 XYZ=(120.000,-80.000,50.000) Q=(0.000000,0.000000,0.707107,0.707107) tick=42
```

The header tick marks the last publication that changed the entity view. Each record carries its own publication tick. Idle ticks, age changes and rejected commands do not advance these counters. Use host `RTSStats` for the live simulation clock. Compare after movement settles because Unreal can combine several changes into one network update.

The [harvest state](Harvesting.md) travels with each entity. A late join receives the remaining deposit stock, cargo type and amount, source ID, [depot role and delivery destination](Delivery.md). These values enter the snapshot digest. Use `RTSHarvest` to inspect them. Balance and reservation details travel separately to the owning controller.

[Combat](Combat.md) adds the active target ID and absolute next firing tick to initial snapshots, deltas and the digest. Both fields are public. Clients display these values and the server applies damage. Clearing an order preserves the firing tick.

[Health](Health.md) uses two integers per entity for current and maximum HP. Both participate in the digest. Initial snapshots include existing wounds. Clients update HP immediately while interpolating transforms. Death removes the record.

[Production records](Production.md) include product key, ordered IDs, elapsed and required ticks, blocked state and optional rally coordinates. Initial snapshots, deltas and the comparison digest include these fields. Deployment updates the factory and adds a mobile entity with a new ID. Prices and balances stay outside these records.

[Construction records](Construction.md) include builder ID, work done and work required. Progress and completion update the same entity. Cancellation removes the site. Late joins receive current work. The digest covers all three fields. Balance changes and placement previews remain private.

## Scope and limits

- The walkthrough and complete field lists above describe shared sandbox snapshots. Fog matches withhold foreign orders, redact hidden references and use strategy settings for cargo and statuses. Observers receive public facts only.
- Clients [render and select received entities](Multiplayer.md) and submit movement, gathering and delivery requests. Removal still uses the existing ownership-checked server RPC.
- Routes, selection, camera state, age, asset definitions and pending commands are outside the snapshot. Entity IDs are unique within one match.
- The current implementation targets small prototype matches. Large initial transfers, sustained packet loss and bandwidth budgets require separate testing. There is no custom snapshot paging.

See the [loopback test](Testing.md#network-snapshot-test) for a reproducible late join, movement, expiry and removal check.
