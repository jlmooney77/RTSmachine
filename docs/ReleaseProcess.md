# Release process

[Contributing](../CONTRIBUTING.md) · [Status](DevelopmentStatus.md) · [Regression guide](Regression.md)

## Choose the scope

Review `git status -sb`, `git log -1 --oneline` and `git tag --list --sort=-version:refname`. Choose the release version from the changes being delivered. Several milestones can share one tag. For example, `v0.2.4` includes both 2.4 and 2.4.1.

Keep ongoing changes under **Unreleased** in the [changelog](../CHANGELOG.md). When preparing a release, group only the intended changes under the chosen version. Keep the [README](../README.md), [roadmap](Roadmap.md) and [development status](DevelopmentStatus.md) consistent. Describe any outstanding manual checks or skipped stages.

## Verify the candidate

1. Close running game instances and Unreal Editor. Set UE_ROOT as shown in the [regression guide](Regression.md).
2. Run [production integration](ProductionIntegration.md) and keep the audit report with the candidate. Run `bash regression.sh full --list` to check coverage, then `bash regression.sh full --rebuild` for a fresh editor build and full editor suite. Confirm results.json reports PASS, every planned stage completed and the build mode is rebuild. Archive the full results directory with the candidate revision.
3. Exercise the affected [manual cases](Testing.md), especially physical input, HUD layout and multiplayer ownership. Review the [content validation report](ContentValidation.md) and investigate unexpected warnings. For a binary release, run `bash regression.sh package` from the repository root and verify the [archive](Packaging.md) on a separate PC.
4. Review changes with `git diff --check` and `git status --short`. Stage the intended files explicitly, including new source, tests and guides. Inspect `git diff --cached --check` and `git diff --cached`. Exclude generated artifacts, local credentials and unrelated work.

## Commit and tag

Use a short subject and a separate body. Multiple `-m` arguments produce actual paragraph breaks. This example illustrates formatting only.

```bash
git commit -m "feat: support independent multiplayer orders" \
  -m "Validate ownership and queued movement on the server." \
  -m "Cover remote selection, rejected orders and state convergence."
git log -1 --format=full
git status -sb
```

After creating the local tag, use the [release engineering workflow](ReleaseEngineering.md) to build it. Record the manifest commit and ZIP digest, verify the archive, reproduce it from the same staging directory and test the extracted desktop games before distribution. Keep build logs and acceptance results for each platform.

Confirm the tested code matches the commit before tagging. If code or content changed after testing, repeat the relevant checks. For a release, set VERSION to the chosen unused tag, then create and inspect an annotated tag.

```bash
git tag -a "${VERSION:?Set VERSION to the release tag}" -m "RTSmachine $VERSION" HEAD
git show --no-patch "$VERSION"
git rev-parse HEAD "$VERSION^{commit}"
```

The two commit IDs should match. Publish only when authorized. Verify the destination branch and tag first, then use an explicit push such as `git push --atomic origin HEAD:refs/heads/feature/phase-2 "refs/tags/$VERSION"` if that is the intended branch and the remote supports atomic pushes. Confirm the remote branch and peeled tag with `git ls-remote origin refs/heads/feature/phase-2 "refs/tags/$VERSION^{}"`. Investigate conflicts before changing any published history.
