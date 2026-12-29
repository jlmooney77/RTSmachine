# Phase 7.14 — Release engineering

Use [release.sh](../release.sh) to package a trusted annotated tag with Unreal Engine 5.9. Use [package.sh](../package.sh) for ordinary working-copy builds. Release commands write local artifacts only. They never commit, push, create a GitHub release or upload binaries.

## Build and check a desktop candidate

Install Git, Bash, Python 3.9+ and the native Unreal build prerequisites. Close running editors and games. Set `UE_ROOT` to the installation containing Engine. Use a short checkout path with space for an isolated editor build, cooked files, two copies of a ZIP and an extracted game.

```bash
bash release.sh build v0.7.13
candidate=.out/Releases/RTSmachine-v0.7.13-Windows-Development
bash release.sh verify "$candidate"
bash release.sh smoke "$candidate"
```

Replace Windows with Mac on macOS. Linux support awaits native verification. The example uses the first tagged revision with game definitions. Use a tag containing the current packaging wrappers, content checks and the games required by the smoke test. The release tool runs from your checkout and uses the selected commit's project, packaging scripts and assets.

1. **Build** resolves the local annotated tag once and exports its commit with Git into a fresh `.out/rel-*/src` directory. This leaves your branch, index and local edits alone. It runs the native editor build, content validation and Development packaging. A nonzero result stops the workflow. Check the printed job path for diagnostics.
2. **Bundle** runs automatically after a successful build. It checks the launcher, scripts and cooked pak, then creates the ZIP, inventory and checksum file. Each target has a separate directory. An existing different release is preserved. If a second cook produces different bytes, review the changes in a separate checkout before choosing the release candidate.
3. **Verify** reads the ZIP, compares its SHA-256 against `SHA256SUMS`, checks the embedded manifest against its external copy and verifies each member's name, mode, length and digest. You can run it offline without Unreal Engine. Retain the checksum from a trusted source separately. A checksum distributed alongside an archive cannot authenticate its publisher.
4. **Smoke** runs code. Use only trusted native desktop builds. It verifies the archive, extracts a fresh copy and launches IronFront and NorthernExpedition with isolated profiles. It checks their logs and rendered captures, then removes the temporary extraction. Find the matching checksum, logs and successful `result.txt` under `Saved/ReleaseTests/`. This focused check complements the full [package regression](Regression.md) and clean-machine acceptance.

## Reproduce the archive

Use the exact job path printed during the build. For example, if the build used `.out/rel-example`, run

```bash
bash release.sh bundle .out/rel-example
```

Keep the job's `archive/` directory and `build.json` together and unchanged. Game saves, logs and test screenshots belong elsewhere. Bundle rechecks the Git tag and package layout, writes a new archive in a temporary directory and compares it to the previous result. Expect `Identical archive reproduced` when the inputs match.

Reproducibility here means the same staged files, permissions and metadata yield the same ZIP bytes with the same tooling. Entries use sorted paths, fixed timestamps, normalized permissions and no compression. This trades disk space for consistent output. Fresh Unreal cooks may change executable, symbol, signature or UAT manifest bytes. Compare the two inventories to locate differences. Do not assume two independent builds are byte-identical.

## Release contents

- `RTSmachine-<tag>-<target>-Development.zip` contains the platform directory and `manifest.json`. Extract the whole ZIP. Keep the engine, binaries, scripts and cooked content together. Development archives can include debug symbols.
- `manifest.json` records schema 1, target, configuration, tag object, commit, engine build version, validation results and the size, mode and SHA-256 of each payload file. It is also available outside the ZIP.
- `SHA256SUMS` records the ZIP digest and filename. From its directory use `sha256sum -c SHA256SUMS` or `shasum -a 256 -c SHA256SUMS` on macOS.

## Dedicated targets

With a [server-capable Windows engine](Dedicated.md), run `bash release.sh build v0.7.13 --dedicated`. The workflow checks both launchers, their distinct inner binaries and the cooked paks. It archives WindowsServer and WindowsClient separately. Verify each directory with `bash release.sh verify`. The [deployment supervisor](../Deployment/Deployment.md) and native multiplayer regression have separate acceptance requirements.

Use the [release process](ReleaseProcess.md) for review, tags and publication. Retain your regression reports and smoke evidence with the matching artifact digest.

## Win64 verification

The first local build used UE 5.9.0 changelist 61469031 and annotated tag `v0.7.13` at `41699cb4768b4fb0215c94cb93a66d04f6c0dd83`. The editor, validation, game build, cook, stage and archive succeeded. Rebundling job `.out/rel-s1ne8nwg` reproduced all 100 payload files and the same ZIP digest. Independent `sha256sum -c` verification passed.

```text
216b829690ea085f5dd24dabbe873425b8fca3892d736b6a9e0619456ab5c822  RTSmachine-v0.7.13-Windows-Development.zip
```

The extracted copy passed the IronFront and NorthernExpedition checks. Local evidence is in `Saved/ReleaseTests/v0.7.13-fe69jttm`. The digest identifies this archive only. The test did not compare independent Unreal cooks or run on a clean machine.
