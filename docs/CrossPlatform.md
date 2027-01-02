# Phase 4.11 — Cross-platform Compatibility

[Roadmap](Roadmap.md) · [Testing](Testing.md#phase-411-desktop-compatibility) · [Regression](Regression.md) · [Windows packaging](Packaging.md) · [macOS setup](macOS.md)

**Phase 4.11 verified.** Windows x64 and macOS on Apple silicon passed native editor builds, packaged rendering, regression suites and LAN multiplayer with each platform hosting. See the [verification record](DevelopmentStatus.md#verification-record).

**[Phase 4.11.1 — Native Linux verification](Testing.md#phase-4111-native-linux-verification) is deferred** until a Linux development machine is available. The Linux instructions below describe the planned checks. Portable CI covers scripts and the model. Native Unreal builds, Vulkan rendering and packaged gameplay still require a Linux host.

## Prepare a checkout

Use the same revision of `feature/phase-4` on each computer. Record `git rev-parse HEAD` and `git status -sb`. Each machine needs its own checkout, engine binaries and build output. Do not copy Intermediate, Binaries, Saved or .out between platforms. Start in the repository root. Use Bash and Python 3.9+ with a C++17 compiler for the model tests. Point `UE_ROOT` at the installation containing Engine. Use absolute paths, including for archives.

| Desktop | Build prerequisites | Example shell setting |
| --- | --- | --- |
| Windows x64 | [Windows instructions](../README.md#build-on-windows), Git Bash or MSYS, Visual Studio C++ and Windows SDK | `export UE_ROOT="C:/Users/JohnM/Epic Games/UE_5.9"` |
| macOS | [Xcode setup](macOS.md), UE 5.9 Mac editor and command line tools | `export UE_ROOT="/Users/Shared/Epic Games/UE_5.9"` |
| Linux x86-64 | Native UE 5.9 Linux editor with its matching toolchain, c++ or clang++, a graphical session and working Vulkan drivers | `export UE_ROOT="$HOME/UE_5.9"` |

On Linux run as the desktop user. Verify `"$UE_ROOT/Engine/Binaries/Linux/UnrealEditor"` starts before project testing. Confirm `Engine/Build/BatchFiles/Linux/Build.sh` and `Engine/Build/BatchFiles/RunUAT.sh` exist. Use `export CXX=clang++` if needed for the portable model. Keep the case of project paths, script filenames and mission IDs exactly as checked in.

## Build and play

Run these separately. Close the game before packaging or building again. Keep `RTS_ARCHIVE` unset for editor play.

```bash
unset RTS_ARCHIVE
bash regression.sh selftest
bash regression.sh portable
bash build.sh
bash play.sh mission OperationNorthernPass
```

`build.sh` compiles the Development Editor target. To build the standalone Development game and launch it without the editor, use a fresh archive directory.

```bash
export RTS_ARCHIVE="$PWD/.out/Desktop-$(date +%Y%m%d-%H%M%S)"
bash package.sh
bash play.sh mission HoldTheLine
```

| Platform | Launcher relative to the archive |
| --- | --- |
| Windows | `Windows/RTSmachine.exe` |
| Mac | `Mac/RTSmachine.app` or the staged bundle in `Mac/RTSmachine/Binaries/Mac/` |
| Linux | `Linux/RTSmachine.sh` |

The default root is `.out/Packages`. Preserve the entire platform directory and executable permissions. The [path resolver](../Tests/Regression/desktop.py) runs the Mac bundle executable so it can pass arguments and wait for exit. If a launcher is missing, check the archive path and UAT result before retrying. Use `unset RTS_ARCHIVE` to return to editor play.

## Switching Unreal installations

A checkout has one set of editor binaries per platform. `UE_ROOT` selects the Unreal installation for the current shell. A source build and an Epic Launcher build can have different `BuildId` values even when both say 5.9. The scripts never change your shell profile, delete files or switch engines automatically.

To use existing binaries, point `UE_ROOT` at the installation that built them. For example, in Windows Bash run

```bash
unset RTS_ARCHIVE
export UE_ROOT="C:/Users/JohnM/Epic Games/UE_5.9"
bash play.sh ThoseInfernalFey
```

To switch deliberately, close the editor and game, choose the new root and build before launching. For a prepared source checkout, for example, run

```bash
unset RTS_ARCHIVE
export UE_ROOT="D:/UE59"
bash build.sh && bash play.sh ThoseInfernalFey
```

- `play.sh` stops before starting Unreal when the engine and project build IDs disagree or a required project module is missing. A packaged launch with `RTS_ARCHIVE` bypasses these checks.
- `build.sh` warns about incompatible or missing binaries and proceeds so it can repair them. It preserves compiler failures and checks the outputs again after a successful build. A first build can start without existing manifests.
- The [checker](../Tests/Regression/engine_modules.py) compares `UnrealEditor.modules` in the engine, project, RTSCore and RTSExchange binary directories and checks the four project module files. Update its module list if the required plugins change. It cannot detect every stale source change or missing DLL dependency. Rebuild after changing C++.
- On Windows, a missing engine manifest prevents verified launch. On Mac and Linux, a missing standard engine manifest produces a warning and leaves verification to Unreal. The scripts use `RTS_PYTHON` when specified, then Unreal's bundled Windows Python 3.13 if present, then a system Python. Use Python 3.9 or newer.
- An Unreal log ending in `FailedDueToEngineChange` after an in-editor rebuild request can mean the selected engine needs files updated. Check the engine path before troubleshooting Live Coding.

## Automated verification

Run these sequentially with the editor closed. Use a fresh archive for a release run. For a package already built from these exact sources use `bash regression.sh package --skip-build`.

```bash
bash regression.sh full --timeout full-display=600
bash regression.sh dedicated-editor
bash regression.sh package --timeout package-smoke=1200
```

The full suite exercises the model, editor automation, rendered scenes and networking. Windows tests request DX11. Mac and Linux use the native renderer. The package run checks staged scripts and cooked data, a 1600 × 900 screenshot, mission outcomes and a loopback match. Separate native Server and Client builds through `dedicated.cmd` remain Windows-specific.

The [portable CI workflow](../.github/workflows/portable.yml) runs shell syntax checks, framework tests and the C++ model on macOS and Ubuntu. It requires no Unreal installation. Mock engine commands exercise quoting and path layouts. Native Unreal acceptance still requires the checks above.

## Windows–Mac match

Use two compatible Development game archives built from the same project revision and matching UE 5.9 builds. Use a trusted LAN. Allow the game on the host's private network for the chosen UDP port. Each side sets `RTS_ARCHIVE` to its own local archive root. Both set `RTS_HOST_IP` to the host's private IPv4 address. Replace the example below. Use the same port.

```bash
export RTS_HOST_IP=192.168.1.20
export RTS_TEST_PORT=17860
```

1. On Windows run `bash regression.sh lan-host`. This uses the existing archive without building. Watch `lan-host.log` in the printed report directory for **Host ready**. The host runs for 150 seconds.
2. Promptly run `bash regression.sh lan-client` on the Mac. The rendered client runs for 40 seconds. Wait for both reports to finish.
3. Require both reports to pass. The client must select and move its units, gather, deliver, construct, produce, attack, remove units and match the server snapshot. The host must log the orders, deaths and removals. Save both result directories from `Saved/Regression` with the OS, engine build and revision.
4. Swap roles, update the IP on both machines and repeat. For a single-machine rehearsal only, use `127.0.0.1` and two terminals. This does not verify cross-platform networking.

For manual play, use `bash play.sh host` on one computer and `bash play.sh join 192.168.1.20:7777` on the other with the actual host address. The manual session uses the game's default port. The automated test port applies only to regression runs.

On the Mac, check [Local Network access](macOS.md#local-network-access) for the exact app being tested. Close manual game sessions and run the suites sequentially to avoid contention while the client starts.

If the client cannot connect, check host readiness, address, port and firewall scope. Inspect both game logs for network version mismatches and align engine builds before retrying. Keep Unreal's version checks enabled.
