# Phase 7.6 — Reconnection and late join

[Set up profiles](PlayerSessions.md) · [Intelligence](Intelligence.md) · [Acceptance checklist](Testing.md#phase-76-reconnection-and-late-join)

[Network play](MultiplayerUI.md) offers Retry after a menu connection ends. Retry repeats the connection attempt with the displayed endpoint. A guest seat has no ownership guarantee. Use the reserved profile procedure below to recover a running army.

## Return to a running match

Use the same Phase 7.7 build on both machines. Start with the [two-player setup](PlayerSessions.md#host-a-two-player-reference-match). For a match with fog of war, the host can run `bash play.sh reserved host-strategy SilentWatch`.

1. Keep the original server running. On the remote machine use the same OS account, game directory and Unreal profile as the first connection.
2. Join again with the original address. Replace the example address with the host's address.

   ```bash
   bash play.sh reserved join 192.168.1.20
   ```

3. Run `RTSSessionInfo` and `RTSMatchInfo`. A successful return shows **verified** and **rejoined=1**. Expect the same match GUID, owner and seat, with a new session ID. A first admission shows **rejoined=0**.
4. Check `RTSResources`, select a surviving unit and issue an order. In a fog match, run `RTSIntelligence` and compare an idle view with `RTSNetCompare`. Wait for replication if the snapshot is pending.

Rejoining is manual. After a network interruption the original connection may still be active on the server. Wait for the host log to show `RTS session disconnected reservation retained`, then try again. The server denies concurrent connections. Do not replace the enrolled key or regenerate the roster to retry.

## What survives

The server keeps the simulation running unless paused. Movement, production, research, combat and the economy can progress during an absence. Previously accepted orders execute once. A command that never reached the server is not retried. Rejoining neither revives a defeated player nor reverses a match outcome.

The server restores the original owner, current account, command panel, faction and permitted mission or fog view. The next order and trade numbers continue from server records. A new controller starts at the seat's home camera. Local selection, control groups, previews, message history and the previous camera position are not transferred.

## Late arrivals

| Connection | Result |
| --- | --- |
| Enrolled player returning after logout | Fresh proof and session for the original seat. No second starter, deployment or account. |
| First connection with an enrolled key | Only the reserved seat while admission remains open. A started match cannot gain a new competitor. |
| Guest on a guest host | Normal admission rules apply. A full reference match or started sandbox allows observation. Mission rules can prohibit observers. |
| Guest or spectator on a reserved host | No seat or observer access. |
| Another connection for a currently occupied profile | Denied. The active player keeps control. |

A late client receives the current [snapshot](Snapshots.md). In fog matches, a returning owner receives current contacts and retained intelligence for that seat. Observers receive public match facts only. Without fog, the shared entity snapshot remains visible. The handshake authenticates seat ownership and does not encrypt transport.

Reservations last for the running match. Restarting the host, ending the listen host's game or changing worlds ends recovery for that match. This feature does not migrate servers or resume a campaign over a disconnected network session.
