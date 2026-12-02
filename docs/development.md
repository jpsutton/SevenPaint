# Development and releases

Changes go through two branches:

1. Each fix or feature gets its own branch, cut from `staging`, and a pull
   request into `staging`. Only the quick static checks run on it
   (`scripts/ci/check.sh`: shellcheck, the desktop entry, the AppStream
   metadata, the version, and actionlint).
2. When `staging` holds what the next release should have, bump the version in
   `CMakeLists.txt` (`project(sevenpaint VERSION x.y.z ...)`, plus the matching
   `<release>` in the metainfo and `default.nix`) and open one pull request from
   `staging` into `main`. It runs the static checks, a Linux build with the
   tests, and the `build` workflow: the AppImages, the Arch package, the
   Flatpak, and the Windows and macOS builds, each tested on its own OS, plus a
   check that every platform drew the same pixels. The x86_64 AppImage and the
   Arch package must build; the rest are best effort.
3. Merge it with **Create a merge commit**. The `release` workflow then takes
   that pull request's build without rebuilding, signs it, tags `v<version>`,
   publishes the GitHub Release and tells
   [jpsutton/arch-repo](https://github.com/jpsutton/arch-repo) to pick up the
   new package.

The release workflow uses these repository secrets:

| Secret | What it is |
| --- | --- |
| `SEVENPAINT_GPG_KEY` | The armored GPG private key (no passphrase) that signs every file and `SHA256SUMS` |
| `SEVENPAINT_CODESIGN_P12` | The code-signing certificate and its key, as a base64 PKCS#12 file. Signs the macOS app (`codesign`) and `SevenPaint.exe` (Authenticode, with `osslsigncode`). |
| `SEVENPAINT_CODESIGN_PASSWORD` | The PKCS#12 file's password |
| `ARCH_REPO_DISPATCH_TOKEN` | A fine-grained token with Actions: read and write on `jpsutton/arch-repo`, to start its publish workflow |

The public halves are in `packaging/`. Keep the private keys: a new code-signing
certificate changes the macOS app's identity, so the install script would refuse
it until it is updated too.

A pull request that only changes docs (Markdown files and `docs/`) runs only a
few-second `changes` job; every check and build job is skipped, which still
satisfies the required checks. Merging such a pull request into `main` releases
nothing, and it needs no version bump.

To refresh the README screenshots, build, then run the docs test once per theme
(`XDG_CONFIG_HOME` points at a `sevenpaint/settings.ini` with `Theme=light` or
`Theme=dark` under `[View]`):

```bash
SEVENPAINT_DOCS_SCREENSHOT=docs/screenshots/sevenpaint-light.png QT_QPA_PLATFORM=offscreen \
  ./build/tests/tst_mainwindow docsScreenshot
```

`release.yml` also has a manual dry run (Actions › release › Run workflow). It
signs the newest build of the chosen branch and uploads the result as an
artifact, without tagging or releasing.
