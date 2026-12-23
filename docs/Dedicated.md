# Dedicated server and client

[Packaging](Packaging.md) · [Multiplayer](Multiplayer.md) · [Regression suite](Regression.md)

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

The default archive is .out/Dedicated. Set RTS_DEDICATED_ARCHIVE to an absolute Windows path to override it. Keep each complete role directory together. To test existing binaries run `bash regression.sh dedicated --skip-build`. The [test](../Tests/Regression/dedicated.py) requires distinct server and client launchers and inner binaries. A failed build blocks the launch stage.

## Manual local test

With both archives available, start the server in one Bash terminal. Run the client command in two more terminals.

```bash
./.out/Dedicated/WindowsServer/RTSmachineServer.exe -port=7777 -MULTIHOME=127.0.0.1 -log
./.out/Dedicated/WindowsClient/RTSmachineClient.exe 127.0.0.1:7777 -windowed -ResX=1280 -ResY=720
```

Expect a server without a playable window. Check that each client can move only its own vehicle and observes the other player's movement. The default native map assigns starters in login order, beginning at (0, 0, 0) and (-480, 0, 0) cm. The 8 × 8 layout cycles after 64 logins. Authored rule sets retain their configured spawn positions. Reconnect identity, slot reclamation and collision-aware spawning remain open.

The automated scenario checks distinct remote owners, rejection of another player's order, acceptance of each owner's move, arrival at opposite Y destinations and matching authoritative snapshot digests. Inspect server.txt, first.txt and second.txt under the stage directory in Saved/Regression. These tests cover local Development sessions only.
