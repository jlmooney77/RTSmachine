# Dedicated server deployment

This bundle runs a Win64 Development server on a trusted local network. It needs Windows x64, Python 3.9 or newer and the Unreal 5.9 Windows runtime prerequisites. It does not require an Unreal installation, source checkout, Git, Bash, graphics window or game client. Use matching protocol 4 clients from the same build.

## Prepare a host

1. On the build PC, package both native targets with a Server and Client capable UE 5.9 source installation. Run these commands in MSYS Bash from the repository. Use fresh archive and destination directories for each build.

```bash
export UE_ROOT=D:/UE59
export RTS_DEDICATED_ARCHIVE=D:/projects/RTSmachine/.out/Native78
bash regression.sh deployment
python Deployment/server.py pack "$RTS_DEDICATED_ARCHIVE/WindowsServer" .out/Server78
```

2. Copy the whole Server78 folder to a short writable local path on the server, such as D:\RTS\Server78. Keep the WindowsClient archive on player machines. Install the Windows x64 UE prerequisites from the trusted build installation under Engine/Extras/Redist/en-us (vc_redist.x64.exe and GameInputRedist.msi in this source tree) and install Python. Use a separate standard account. Restrict writes to the operator. The included SHA-256 manifest detects changed payload files relative to this copy. Obtain the entire bundle from a trusted source.
3. Edit server.json while stopped. Defaults bind to 127.0.0.1 on UDP 7777. For LAN clients use the server's specific local IPv4 address, reserve the address and allow inbound UDP on that port from the intended peers through the private network firewall. No administration port is needed. Keep this Development build off the public internet.
4. Choose **lobby** for a two-commander match or **sandbox** for immediate starter units. Guest mode lets the first commander lead. To reserve seats set **reserved** to true and put roster.txt beside server.py. Enter one enrolled public key per line, 64 hexadecimal characters each, West then East for lobby or 1–64 in sandbox order. Keep private keys on player machines. Reserved clients use -RTSUseProfile with their enrolled profile. Guests cannot fill reserved seats.
5. Set **restarts** to 0–5. The default permits two replacement processes per supervisor run. Use separate bundles, state directories and ports for simultaneous servers.

## Run and inspect

In Command Prompt, change into the copied folder and run

```bat
cd /d D:\RTS\Server78
python server.py verify
python server.py run
```

Leave this foreground supervisor running. A second run in the same folder fails with a lock error (Windows may report permission denied). Check status before investigating folder permissions. From a second prompt in the same directory use

```bat
python server.py status
```

Exit code zero means a recent game-thread heartbeat on the configured port. Inspect match, mode, player count, attempt, process ID and log path. The first heartbeat must arrive within 120 seconds. A pulse older than 20 seconds is stale. Check network reachability separately. On each of two client computers run the following from WindowsClient, replacing the example address.

```bat
RTSmachineClient.exe 192.168.1.20:7777 -windowed -ResX=1280 -ResY=720
```

In the lobby choose settings and approve them on both clients. The leader selects Start match. Confirm status changes from lobby to game. Disconnect one client and check the server remains active. Reserved players can reconnect to the same running match with their profile.

## Stop and recover

Run `python server.py stop` in the second prompt or press Ctrl+C once in the supervisor. Wait for stopped and process exit before moving the directory or changing settings. The supervisor requests an orderly engine shutdown and allows 30 seconds before terminating its own unresponsive child. Closing the supervisor forcibly can leave a server running. Check the recorded PID and executable path before intervention. The server checks for stop.request beside its current server.log once a second.

A lost pulse, failed launch or unexpected exit triggers a new attempt after a delay of two seconds per attempt. Each attempt starts a **fresh world** with a new match ID. Players must reconnect and configure the next match. In-progress multiplayer state is held in memory and is lost on restart. No OS service or automatic startup at boot is installed.

If the retry budget runs out, inspect state/status.json and the referenced server.log. Check for an occupied port, wrong interface, missing dependencies, invalid roster or incompatible archive. Correct the issue and start again. Keep logs private. Each attempt has a separate directory under state. Archive or remove old attempts while stopped to manage disk usage. For upgrades verify a new bundle beside the old one, transfer only the configuration and public roster, stop the old supervisor and start the new one. Retain the old server and client pair for rollback.
