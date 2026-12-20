# RTS Engine | Phase 1 development design

## Decision

Proceed with the lifecycle prototype. Draft 0.1.0 sections 4, 10 and 15 agree on a useful foundation. A server-owned, fixed-step model allows tests, AI and players to exercise the same rules. The milestone is a server log and passing tests. A visible battlefield belongs to Phase 2.

Three issues affect the order of work.

* Section 15 delays validation until Phase 2. Even the first remote command needs an authenticated source and an ownership check. Prove this with removal before adding movement.
* Section 12 lists many plugins before their dependencies are known. Start with RTSmachine depending on one RTSCoreRuntime plugin module. Keep the model independent of Unreal headers. Split editor tools when asset validation needs editor APIs. Extract a world subsystem when multiple modes need the same service.
* Section 16 tests flexibility across games but gives no scale budget. Before selecting Mass, benchmark 1k, 10k and 50k active entities with identical command traces. Record p95 step duration, peak memory and backlog on named hardware. At 20 Hz the entire step has 50 ms. The ordered map is a reference implementation. No scale claim is established.

## Build and run

Use either the extracted ZIP or run the standalone installer from a writable directory with bash setup-rts.sh ./RTSmachine. It refuses an existing destination. No downloads or admin changes. The installer writes all source and can run tests and build with CHECK=1 BUILD=1. External prerequisites are a C++17 compiler for tests and an existing Unreal Engine 5.5 installation with its platform C++ toolchain for the editor. Version 5.5 is a chosen baseline. For a different engine review the project association and target build settings together.

On Windows start Git Bash from an x64 Visual Studio 2022 developer prompt with C++ tools and Windows SDK installed. On native Linux use a C++ compiler and a configured Unreal Linux toolchain. Use the path to your actual installation.

    cd RTSmachine
    bash check.sh
    export UE_ROOT='C:/Program Files/Epic Games/UE_5.5'
    # Linux example instead
    # export UE_ROOT="$HOME/UE_5.5"
    bash build.sh

Open RTSmachine.uproject with that engine. Use a blank level with the project default game mode and Play In Editor. Expect an empty view. Filter Output Log for LogRTS. Run Automation RunTests RTS.Foundation in the editor console. A successful editor build, passing automation test and the following manual checks are required before signing off.

## Delivery sequence and acceptance

1. Model and time. Run check.sh. Each match owns one model on the game thread. Accept a nonempty catalog of unique positive integer keys, nonnegative lifetimes and 1 to 120 Hz. Freeze it at initialization. IDs start at 1 and never recycle during a match. Each step ages existing entities, expires them in ID order, then applies queued commands in arrival order. New entities start at age zero. Eight steps per frame maximum, carrying time debt forward. Sustained overload can accumulate debt. Measure it before load testing.
2. World integration. ARTSMatch owns the clock and creates one starter per login. Default key 1 persists. To test configuration, create a Data Asset of class RTSEntityDefinition with key 7 and lifetime 40. Create an RTSmachineDefinition at 20 Hz with that asset first in Types. Create a Blueprint subclass of RTSMatch, set Rules in Class Defaults and select it in World Settings as GameMode Override. Restart PIE. Expect creation at tick T and expiry at T+40. A duplicate key should fail initialization. Asset changes take effect next match.
3. Trust boundary. Restore the native mode. Start two PIE players as listen server and client. Record both creation IDs and players from the server log. From the client console issue RTSRemove 1 and RTSRemove 2 using the actual IDs. Expect Forbidden for the other player and Removed for the caller. Repeat the successful command and expect Missing. Confirm the server can still remove its own entity. The controller RPC accepts only a positive signed 32-bit ID subset. The server reads PlayerState and checks ownership at execution. No client spawn RPC exists.
4. Event contract. Each drained record contains tick, result, entity ID and player (issuer for commands, owner for expiry). Results 0 through 5 mean Created, Removed, Expired, Invalid, Missing and Forbidden respectively. Admission failure at 1024 queued commands returns false immediately. Drain once per frame. Future consumers should receive copies from this point.

## Exit risks

This is a development prototype. No replicated entity view, acknowledgements, per-client throttling, disconnect cleanup, persistent identity or replay guarantee. Treat issuer IDs as trusted only inside server code. Before public multiplayer define reconnect ownership, per-player quotas, command sequence numbers, snapshot format and visibility filtering. Keep camera, navigation, combat and mission tooling outside this milestone. Test long stalls and player departure before adopting a retention policy.
