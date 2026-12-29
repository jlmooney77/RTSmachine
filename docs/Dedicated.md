# Dedicated server and client

Packaging now builds the editor and runs [content validation](ContentValidation.md) before cooking. Save your assets and close Unreal Editor first. A validation failure leaves any previous archive in place.

[Packaging](Packaging.md) · [Multiplayer](Multiplayer.md) · [Regression suite](Regression.md)

For separate versioned server and client ZIPs, see the [dedicated release steps](ReleaseEngineering.md#dedicated-targets).

## Phase 7.8 deployment

For a long-running server use the [deployment guide](../Deployment/Deployment.md) and [native recovery test](Regression.md#dedicated-deployment). The timed sandbox and mission checks below remain separate. The supervisor starts the inner executable directly so it can track the correct process.

## Phase 2.9.1 source workflow

The Win64 Development server and client were verified on one machine with UE 5.9.0. See the [verification record](DevelopmentStatus.md#verification-record). Use a trusted UE 5.9 source tree outside this repository on Windows with Visual Studio C++ build tools, a Windows SDK, Python 3.9+ and MSYS Bash. For private repository access follow [Epic's account linking instructions](https://www.unrealengine.com/ue-on-github) and accept the GitHub organization invitation. Check the refs visible to the Git account on this PC before choosing a release.

```bash
git ls-remote https://github.com/EpicGames/UnrealEngine.git 'refs/heads/5.9*' 'refs/tags/5.9*'
```

For a new directory use `bash source-build.sh D:/UE59 --clone 5.9.0-release` for the verified UE 5.9.0 tag. To use an existing checkout run the following instead.

```bash
bash source-build.sh D:/UE59 --check
bash source-build.sh D:/UE59
```

The [Bash launcher](../source-build.sh) starts the [build driver](../Tests/Regression/source_engine.py). The check only inspects version and layout. The build runs Setup.bat, generates project files, builds UnrealEditor and ShaderCompileWorker, then starts the dedicated suite. Setup downloads dependencies and may prompt for prerequisites. See [Epic's build guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/building-unreal-engine-from-source). The driver stops at a failed command and leaves the checkout for diagnosis. Rerun without --clone to reuse it.

Each source run prints a fresh .out/Native-* archive path. Use this path instead of .out/Dedicated in the manual commands below. Set RTS_DEDICATED_ARCHIVE to that absolute path to retest with --skip-build. Require PASS in results.json and dedicated/verified-binaries.json containing the SHA-256 digest of each inner executable. Native verification checks separate binaries and cooked paks, then runs the server and two clients. Hashes identify the tested binaries and do not cover the rest of the distribution.

## Test with the installed editor

From the project root in Bash, close other Unreal instances and set UE_ROOT to the engine installation.

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash regression.sh dedicated-editor
```

This builds the editor target and starts three isolated UnrealEditor-Cmd processes. One runs the Entry map with -server and the others join with -game. All use NullRHI and loopback. Use RTS_TEST_PORT to override 17861. This verifies network behavior. Native binary packaging requires the separate check below.

## Build native Win64 targets

Use a UE 5.9 source build or installed build containing Development Server and Client support. Point UE_ROOT to its root. Build the editor and cooking tools for that installation first. The launcher installation tested here lists only Game and Editor.

```bash
export UE_ROOT='D:/UnrealEngine'
bash regression.sh dedicated
```

The [build helper](../dedicated.cmd) uses AutomationTool to build, cook, stage and archive each role separately. To build one role independently use either command.

```bash
MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c dedicated.cmd server
MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c dedicated.cmd client
```

If you switch back to the Epic Launcher editor after native packaging, set `UE_ROOT` back to the Launcher installation and run `bash build.sh` before opening the project. The source build can replace the project's editor modules during cooking. This rebuild leaves the dedicated archives intact.

The default archive is .out/Dedicated. Set RTS_DEDICATED_ARCHIVE to an absolute Windows path to override it. Keep each complete role directory together. To test existing binaries run `bash regression.sh dedicated --skip-build`. The [test](../Tests/Regression/dedicated.py) requires distinct server and client launchers and inner binaries. A failed build blocks the launch stage.

## Manual local test

With both archives available, start the server in one Bash terminal. Run the client command in two more terminals.

```bash
./.out/Dedicated/WindowsServer/RTSmachineServer.exe -port=7777 -MULTIHOME=127.0.0.1 -log
./.out/Dedicated/WindowsClient/RTSmachineClient.exe 127.0.0.1:7777 -windowed -ResX=1280 -ResY=720
```

Expect a server without a playable window. Check that each client can move only its own vehicle and observes the other player's movement. The default native map assigns starters in login order, beginning at (0, 0, 0) and (-480, 0, 0) cm. The 8 × 8 layout cycles after 64 logins. Authored rule sets retain their configured spawn positions. Use [reserved profiles](Reconnection.md) to bind returning clients to their original slots. Guest slots cannot be reclaimed. Collision-aware spawning remains open.

The native server runs for 150 seconds, including client startup time. Each client runs for 35 seconds. Wait for orderly shutdown before interpreting the report. The editor server retains its 75-second lifetime.

The automated scenario checks distinct remote owners, rejection of another player's order, acceptance of each owner's move, arrival at opposite Y destinations and matching authoritative snapshot digests. Inspect server.log, first.log and second.log for native runs or the corresponding .txt files for editor runs under the stage directory in Saved/Regression. These tests cover local Development sessions only.

## Mission session

Both dedicated profiles then launch a fresh [Operation Northern Pass](MissionIntegration.md#standalone-and-dedicated-play) server on the same loopback port. Allow another 75 seconds for the editor server or 120 seconds for the native server. A single client runs for 35 seconds and submits the scout route through [gamepad input](Gamepad.md#automated-coverage). In the initial two-player session the first client uses gamepad selection and movement while the other uses ordinary commands. Rebuild pre-4.12 archives before testing. The test checks ordered progress, PassSecured, the winning slot, terminal tick and matching snapshots. Inspect `pass-server` and `pass-client` logs alongside the sandbox logs. Rebuild older archives before using `--skip-build` so the cooked mission and client test are present.
