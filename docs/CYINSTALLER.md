# CyInstaller installation and updates

[Français](CYINSTALLER.fr.md)

ShaderixFrame **0.15.0-alpha.4** uses the official CyInstaller **0.1.0**, revision
`410d520`, for Windows x64, native Linux x64 and autonomous portable releases.
The permanent application ID remains `mrmybal.shaderixframe`, the public release
repository remains `MrMybal/ShaderixFrame`, and the alpha channel is **beta**.

## Runtime

**Help > Check for Updates**, the command palette and `--check-updates` all use the
copy's own `_cyinstall/cyinstall` and `cyinstall-ui` (with `.exe` on Windows).
There is no application-owned release selector or downloader. CyInstaller handles
HTTPS, SHA-256 verification, cached downloads, normal closure, replacement,
relaunch, startup confirmation and available rollback. `--cy-updated-from VERSION`
is consumed on relaunch. Hidden transient SDK/MCP invocations do not count as GUI
startup attempts; `--installer-report=FILE` opts a hidden test instance into the
actual startup/confirm lifecycle.

The update window prepares files while the editor remains open. Save, Discard or
Cancel handles unsaved projects and nested drafts. A failed save or cancellation
keeps the editor open. Code 103 launches the engine's rollback handoff. A failed
check is reported as an error, rather than as “up to date”.

## Verification policy

The manifest explicitly contains `"signing": {"mode": "github"}`. This mode uses
the configured GitHub repository, HTTPS and SHA-256. There is **no Ed25519 release
signature**, no signing key and no signature workflow. The Windows application
and setup are **not Authenticode-signed**. The engine archives are checked against
their GitHub release digests and SHA256SUMS before execution; exact binary
fingerprints are retained in `.cyinstaller/engine*.lock.json`.

The published alpha.2 setup was a legacy C# extractor with no CyInstaller receipt
or adopted Ed25519 policy. It cannot update itself through CyInstaller and needs
the explicit first migration below. Alpha.3 signed development packages were not
published as an application release. If such a development installation adopted
Ed25519 or a root authority, it must refuse an ordinary downgrade to GitHub mode.
Do not edit its receipt or remove its trust policy. Back up documents, close the
editor, use that installation's trusted uninstaller while retaining configuration
and data, then explicitly run the new setup in an empty program folder. A manual
reinstall is a new trust choice, not a signed update.

## Data and the first migration

Installed Windows copies retain `%LOCALAPPDATA%/ShaderixFrame` for configuration,
its `data`, `cache` and `logs` children, and the existing Assistant layout.
Installed Linux copies retain `XDG_CONFIG_HOME/ShaderixFrame`,
`XDG_DATA_HOME/ShaderixFrame`, `XDG_CACHE_HOME/ShaderixFrame` and
`XDG_STATE_HOME/ShaderixFrame/logs`, with normal home-directory fallbacks.
These native XDG locations also apply to `.deb`: its package-owned receipt under
`/opt/mrmybal.shaderixframe` deliberately has no per-user paths. The shared manifest
declares the XDG alternatives as matching config/data/cache/log categories.

Windows and `.run` setups propose **ShaderixFrame** under the existing per-user
programs parent (`%LOCALAPPDATA%/Programs/ShaderixFrame` on Windows and
`~/.local/opt/ShaderixFrame` on Linux). The manifest omits `install.default_dir`
to use `{programs}/{app.name}` and keeps `install.allow_custom_dir: true`.
The folder page accepts another writable destination, subject to its permissions;
Program Files is not required. Shortcuts and the uninstall display name remain
**ShaderixFrame**. The native `.deb` retains its package-managed
`/opt/mrmybal.shaderixframe` root and is installed/removed through APT.

Changing this default does **not** relocate existing installations. An existing
`ShaderixFrame-CyInstaller` installation remains valid and its own engine keeps
using its recorded location. To change its location, use this controlled procedure:

1. Save and close the editor and back up projects, media, settings and any files
   stored in the program folder to a location outside both program directories.
2. Run that installation's trusted maintenance/uninstaller. Keep **configuration
   and data**. From the installation directory, use
   `.\_cyinstall\cyinstall.exe --yes uninstall --clean --keep config,data` on
   Windows or `./_cyinstall/cyinstall --yes uninstall --clean --keep config,data`
   on Linux.
3. Confirm the intended destination is empty without removing unidentified user
   files. Run the corrected setup, retaining the same per-user scope, and select
   the normal ShaderixFrame folder or another permitted location.
4. Reopen the saved project and verify the retained settings and data before
   retiring the backup. Never rename the installed folder or edit its receipt or
   registry to simulate relocation.

This packaging correction keeps version **0.15.0-alpha.4** and the validated
application binaries. Existing copies do not receive a version upgrade solely
from replacement release assets. Ordinary updates and repairs keep the recorded
program directory; changing it requires the procedure above.

An occupied first destination is refused. Preserve projects/media and back up
settings before migration. After extracting a new managed portable or installing
the new setup, explicitly copy known editing settings and recovery files:

```powershell
python tools/migrate_legacy.py --source path/to/old/ShaderixFrame --installation path/to/new/ShaderixFrame
```

The tool validates the destination receipt, supports relative portable paths,
does not overwrite target settings and leaves originals intact. It does not move
media, projects, credentials or shared Assistant profiles silently. Managed
portable Assistant settings/history are independent of an old shared profile;
configure the provider in the new copy or retain a private backup for explicit
manual transfer. Never put credentials in a release payload.

## Autonomous portables

Download `*-portable.zip`, extract all of it into a dedicated writable folder and
start the application there. `_cyinstall/portable.json` identifies the portable;
`app-install.json` has `portable: true` and `install_dir: "."`. The adapter checks
identity, local engines and path containment, including symbolic links. It resolves
paths from the actual executable folder, independently of the working directory,
and never searches for another installed copy by app ID.

Configuration, Assistant history, data, cache and logs live in `UserData/`.
`Projects/`, `Media/`, their lowercase variants and legacy editing/recovery paths
are declared preserved. Moving the folder retains this copy's updater, user data,
state and rollback history. External media/models/providers remain external and
may need relinking. `CyInstallerUpdate` can also open the embedded updater directly.
`*-portable-payload.zip` is an updater input, not the complete user download.

## Local release generation

Use the pinned native CLI/UI pair. No `--key` parameter is accepted by this
application's release wrapper; unrelated signing-key environment variables are
removed from the child engine environment. For a packaging-only correction, reuse
the validated release payload, refresh only its documents and pass `--app-dir`:

```sh
python tools/make_installer.py --app-dir path/to/payload --engine path/to/cyinstall --out dist/release/platform
```

Use `cyinstall.exe` on Windows. For a genuinely new application build:

```powershell
python tools/make_installer.py --build-dir build/Release --engine path/to/cyinstall.exe --out dist/release/windows
```

```sh
python3 tools/make_installer.py --build-dir build/LinuxRelease --engine /path/to/cyinstall --out dist/release/linux
```

The canonical manifest is `.cyinstaller/cyinstaller.json`; the former Linux
manifest remains byte-identical for existing command lines. Both declare all
supported platforms. Linux outputs include `.run` and `.deb`; APT installs the
verified local `.deb` and no publisher APT repository is configured. The wrapper
retains beta in the online setup and checks actual binary/runtime versions.

Combine platform assets under one release, keeping the shared manifest identical
and merging `update.json.assets`; validate every referenced SHA-256 and size and
regenerate SHA256SUMS. Publish complete user portables, portable payloads, normal
payloads, engines, manifest, update.json and installers together. Include the
corresponding-source archive and notices. Do not manufacture engine receipts.

## Acceptance test

Use fresh `CYI_SANDBOX` and `CYI_RELEASES_DIR` test roots and two real compiled
versions using GitHub mode. Exercise setup, startup/confirm, the application's own
update command, Later, unsaved-work closure protection, download, apply/relaunch,
`--cy-updated-from`, tampered payload rejection, retained settings/projects and
rollback. Test two portables beside an installed copy, including
move/update/move/rollback and the unaffected-copy check. Keep fixtures and control
reports under ignored build directories. For a packaging-only correction, verify
that `update --apply` reports the unchanged version as up to date and leaves its
receipt and program directory intact. Test default/custom destinations and an
explicit uninstall/reinstall retaining data to change a suffixed directory.

## Native Linux acceptance

Build/test in the existing Ubuntu WSL using Vulkan Lavapipe, Xvfb and dummy audio.
Install the actual `.run`, extract the actual portable and exercise a real local
`.deb` install/update where no existing ShaderixFrame package is present. Verify
package identity, XDG preservation and the absence of an editor APT source.
Software GPU/dummy-audio tests do not validate hardware drivers or physical audio.
See [Linux requirements](LINUX.md).
