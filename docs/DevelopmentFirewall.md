# Windows firewall for packaged development tests

[Regression suite](Regression.md) · [Independent packages](IndependentPackages.md) · [Packaging](Packaging.md)

Windows Firewall application rules use full executable paths. A new archive directory can produce another consent prompt. The Windows regression runner can reuse two fixed paths for temporary test copies. This keeps the new rules independent of the number of builds. See [Microsoft's rule guidance](https://learn.microsoft.com/en-us/windows/security/operating-system-security/network-security/windows-firewall/rules).

## Set up once per Windows user

From a normal MSYS Bash prompt in a trusted checkout, run `bash firewall.sh status` and then `bash firewall.sh install`. Review the printed commands before approving Windows elevation for Microsoft netsh. The helper checks for enabled firewall profiles and default inbound blocking. It requires English Windows netsh output, a local profile with a supported ASCII path and permission to manage local rules. A managed PC may enforce additional policy.

Use `bash firewall.sh status` again. Expect `Verified 4/4 rules. Staging enabled: True`. Run builds and regression tests as your normal user. No privileged background process, scheduled task or elevated game is required.

## Rules and boundaries

The two executable paths are under `%LOCALAPPDATA%\RTSmachineTests`. Each ends in `RTSmachine\Binaries\Win64\RTSmachine.exe` under the named folder.

| Folder | Inbound policy |
| --- | --- |
| Local | Block all profiles. Used by local tests, including loopback, independent games and the LAN client. |
| LanHost | Block all protocols on Domain and Public. Block TCP on Private. Allow only UDP local port 17860 from LocalSubnet on Private. Other ports use the firewall defaults. |

Only `lan-host` uses LanHost. It requires the packaged game binary to match the current project's Win64 Development executable. Custom LAN host ports require a different policy. The managed runner rejects them. Check that the intended network is trusted before hosting. LocalSubnet can include multiple connected interfaces.

The runner checks the rules before staging. It copies the Windows package, runs the test with the existing isolated user directory and discards the copy on normal completion or a handled test failure. Allow extra disk space for one package per active slot. On cleanup, a temporarily locked copy gets up to two minutes to close. The runner verifies the directory identity before every rename attempt. A busy or replaced slot causes an error. After a crash, stop any remaining test process and inspect the folder before moving it aside.

Windows enforces these rules by path. Only use a private local profile and trusted builds. Do not use these folders for other programs. The rules persist between tests. An executable placed at the LAN path could receive the same access. Existing firewall settings for other paths are unchanged. Opening a new archive directly, running an editor or starting a dedicated server may still trigger its own Windows prompt. The Mac and Linux runners do not stage through this helper.

## Maintenance and rollback

- `bash firewall.sh status` lists missing legacy build paths eligible for cleanup and checks the four scoped rules.
- `bash firewall.sh prune` removes only matching legacy UnrealGame TCP/UDP inbound consent pairs for absent game executables under this checkout's `.out`. Review the exact paths. This separate administrative operation does not remove existing builds, custom rules or blocked entries. Old permissions for a pruned path would need to be granted again if the old build returns.
- `bash firewall.sh remove` disables staging and removes the four managed rules. Stop tests first. Confirm `0/4` and `False` with `status`. No global firewall defaults or notifications are changed.
- If Windows rejects a change or reports a conflict, inspect the named rules in `wf.msc`. The helper refuses to overwrite conflicting rules. Do not disable the firewall.

The [helper](../Tests/Regression/windows_firewall.py) uses Microsoft's [netsh advfirewall](https://learn.microsoft.com/troubleshoot/windows-server/networking/netsh-advfirewall-firewall-control-firewall-behavior). Run `bash regression.sh selftest` for policy, staging and cleanup checks. The unit tests use temporary files and simulated rule data. To test real builds after installation, run `bash regression.sh reference-games --skip-build` with current binaries.
