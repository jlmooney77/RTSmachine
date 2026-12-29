# Phase 7.5 — Player identity and sessions

[Runtime](Runtime.md) · [Multiplayer](Multiplayer.md) · [Acceptance checklist](Testing.md#phase-75-player-identity-and-sessions)

## Choose a session

Regular play uses **guest** sessions. The server gives each new participant an owner number in join order. A guest has no proof of an earlier identity.

A **reserved** game uses public keys chosen by the host. A player proves possession of the matching private key. Neither a player name, a session ID nor a URL option can claim a seat. Use a matching Phase 7.7 build on all machines.

## Host a two-player reference match

1. Each player runs `bash play.sh profile` on their own machine, then exits the sandbox. This creates a reusable Ed25519 key pair for the current Unreal user directory. Repeating the command exports the same public key. An existing malformed key file causes an error.
2. Find `Saved/Identity` under the current game profile. With the editor launcher this normally means the project’s `Saved/Identity`. For a packaged build use that build’s writable Saved directory. Use the same profile for enrollment and play.
3. **Keep profile.key private.** It is a raw, unencrypted 32-byte seed. Keep it in a directory accessible only to your OS user, outside version control, shared folders, logs and support bundles. Protect backups the same way. Share only `profile.pub`. Confirm each public key with the intended player through a trusted channel.
4. On the host, create `Saved/Identity/roster.txt` in plain UTF-8. Paste West’s public key on line 1 and East’s on line 2, including the host in the desired position. Each key is 64 hexadecimal characters. Use no labels or comments. Blank lines are ignored. A missing file, repeated key or wrong seat count prevents setup.
5. Start the host and then join from the other machine. Substitute the actual host address.

```bash
# Host
bash play.sh reserved host

# Client
bash play.sh reserved join 192.168.1.20
```

Open the console with **~** and run `RTSSessionInfo`. Expect `verified`, the owner, seat and a session ID. Compare the match GUID with `RTSMatchInfo`. A host listed second should see owner 2, East, even when it arrives first. The first listed player gets owner 1, West. A client omitting the reserved option cannot claim a seat on that host.

For an interactive setup, run `bash play.sh reserved lobby` with the same two-key roster. [Lobby rules](Lobby.md) keep the reserved sides fixed and disable observers. A disconnect before launch withdraws both approvals.

## Seat policy

| Mode | Roster order |
| --- | --- |
| Reference or `reserved host-strategy ID` | West, then East. Omit East when AI controls it. |
| `reserved host-mission ID` | Human slots in schema 2 definition order. Skip passive slots. |
| Native sandbox | One entry per reserved player, up to 64. Line 1 owns Sandbox1 and line 2 owns Sandbox2. |

For direct launches use `-RTSCreateProfile` once, `-RTSProfiles` on the authority and `-RTSUseProfile` on clients. A dedicated server needs the roster only. A listen host must also have its own enrolled key. The authority reads the roster once per world. Replace a lost key by verifying a new public key and updating the roster before starting another match. Reserved mode excludes spectators, legacy missions and campaign travel. Guest mode retains existing behavior.

## What admission guarantees

The server reserves owner numbers before connections arrive. It sends each joining controller a fresh random challenge and waits up to 20 game seconds. The client signs a domain-specific message with Unreal’s bundled OpenSSL. The server checks roster membership and the Ed25519 signature before assigning the owner, opening an account or deploying units. The session ID identifies this binding for diagnostics. It cannot authorize orders. The client receives only its own session details.

A disconnect marks the binding offline. The seat and existing simulation stay in the match. A [returning player](Reconnection.md) must prove possession of the same key again. The server refuses a second connection while the first is active. Starting a new match creates new bindings. The keys, proofs, challenges and session IDs stay outside match saves, command histories and state hashes.

This authenticates a player to a host after Unreal establishes the connection. It does not authenticate the server, encrypt traffic or prevent public replication during the handshake. Use trusted hosts and a protected network. A profile flag on a client alone cannot turn a guest host into a reserved game. Check for **verified** before playing.

## Troubleshooting

- **Guest** means the host did not enable reservations. Restart it in reserved mode.
- **Pending** means no binding has been confirmed. Check matching builds, the chosen user directory and the host log.
- **Admission denied** can indicate a missing key, mismatched public key, invalid signature, timeout or a reservation still connected to this match. The host does not log private material.
- **Configuration rejected** indicates an unsupported game mode, invalid key file or invalid roster. Verify the number and ordering of human slots and restart the host.
