# Licensing and corresponding source

Copyright (c) 2026 Cyberalien.
ShaderixFrame's original code is licensed under **GNU AGPL version 3 only**
(SPDX: `AGPL-3.0-only`). The complete licence is in [LICENSE](../LICENSE).
Third-party code retains its copyright and licence; see [NOTICE.md](../NOTICE.md).
There is no warranty; the alpha is supplied for evaluation and feedback.

## Sources for the Windows alpha

The release `v0.15.0-alpha.1` provides the portable ZIP, per-user installer,
`ShaderixFrame-0.15.0-alpha.1-source.zip` and `SHA256SUMS.txt` from the same release.
The source ZIP contains the complete ShaderixFrame source and the exact JUCE
8.0.15 source used to build its VST3 worker, including bundled SDK/dependency
notices. The source pack omits three unused Android demo `google-services.json`
configurations; the worker source and all build dependencies are unchanged. GitHub's automatic source ZIP contains the repository alone; use the
explicit **source.zip** asset when rebuilding the JUCE worker offline.

The JUCE snapshot is upstream commit `91ad83ae34a81e0833b1a2b0866f54846370ae53`.
The worker uses the locked CyDAW IPC-4 source. VST2, AU, LADSPA, web browser and
CURL hosting are disabled in this build; VST3 hosting is enabled.

Extract the source ZIP, open an x64 Visual Studio 2022 developer terminal in
`ShaderixFrame-source`, and run:

```powershell
python tools/prepare_dependencies.py --audio-only
cmake -S . -B build/Release -G Ninja -DCMAKE_BUILD_TYPE=Release -DSF_BUILD_VST3_WORKER=ON -DSF_JUCE_SOURCE_DIR="$PWD/juce"
cmake --build build/Release --target ShaderixFrame ofx_gain
python tools/package.py --archive-only
python tools/make_installer.py
```

The source archive's `SOURCE-MANIFEST.json` identifies the repository commit,
JUCE commit and hashes of the supplied files. Build products and generated media
are deliberately outside Git and Git LFS. They are produced locally by the build
and example soundtrack generator.

The native plugin SDK is covered by the project's AGPL licence. No separate
proprietary-plugin linking exception is granted. Third-party plugins are supplied
by their users under their own terms; none are licensed or redistributed by this
release. See the AGPL text for the actual permissions and conditions.

## CyUI

CyUI 1.3.0 is pinned at commit `1e9ed1f5fb6981fb54644184766c44a3cb93691e`.
The upstream repository is [CyUI](https://github.com/MrMybal/CyUI).
Its [upstream MIT licence](https://github.com/MrMybal/CyUI/blob/1e9ed1f5fb6981fb54644184766c44a3cb93691e/LICENSE)
is reproduced in the source tree at `vendor/cyui/LICENSE` and in Windows packages
at `licenses/cyui/LICENSE`. Public availability of the repository does not affect
the bundled licence copy. Its TextEditor, Lexilla/Scintilla and SciTE dependencies
retain their respective notices under the same package directory.

## CyDoc

The offline help reader and native route helper use CyDoc 0.2.0 under MIT, pinned
to commit `9837f815cdaa67e3206f68e15d04f4700f040dbf`. Its locally built archive, helper and licence
are in `.CyDocBuild/vendor/cydoc/`; hashes are in `.CyDocBuild/cydoc.lock.json`.
Windows packages include `licenses/cydoc/LICENSE` and
`Documentation/DocData/licenses/CyDoc-LICENSE.txt`. ShaderixFrame and its original
documentation remain under AGPL-3.0-only. The human licence page identifies the
application and component licences. Only image/gallery/graph readers are exported;
Three.js is not part of the manual.

## CyMCPSDK and native chat

CyMCPSDK 0.8.0 development sources are included at
`721df76c33e49d7d7b05bb55dc388e2b2207184b`, under MIT. The source lock is
`cymcp.lock.json`; Windows packages contain its licence, dependency notices and
nlohmann/json, cpp-httplib and PicoSHA2 notices under `licenses/cymcp/`.
HTTP clients use libcurl under the curl license, copied to
`licenses/cymcp/third_party/curl/COPYING`. The local Windows build links static
libcurl with the system Schannel TLS backend; another curl build must include
the notices of any additional dependencies it uses.
Native ChatUI reuses the application's ImGui context and CyUI DocumentViews.
MD4C is MIT; JetBrains Mono is SIL OFL 1.1. Their notices accompany `licenses/cyui/`.
Provider CLIs, local model engines, model weights and third-party plugins are
separately installed components with their own applicable terms.

## CyModelHub client

The C++ client 0.1.2 is pinned to `bda477b76f563fef6b02213fe630a87530399c9f`
from [CyModelHub](https://github.com/MrMybal/CyModelHub). Its client header,
`src/client.cpp`, `src/platform.*`, CMake and bundled nlohmann/json are MIT.
Only these client targets compile in ShaderixFrame. The GPL service, GUI, CLI and
MCP relay remain separate installations and are not redistributed. Packages
include `licenses/cymodelhub/LICENSE-MIT` and the nlohmann/json notice.

## Native Linux runtime

`linux-dependencies.lock.json` identifies the DXVK Native 2.6.1 (Zlib),
vkd3d 2.2 (LGPL-2.1-or-later) and JUCE sources actually built. Local patches
remain separate from upstream archives. Linux packages include the vkd3d source
archive and compiler patch, DXVK/libdisplay-info notices, the original JUCE
notices and the copyright inventory of bundled Ubuntu libraries and tools.
These shared libraries remain dynamically linked and replaceable. GPU drivers
and glibc are system requirements. QA packages are local validation artifacts;
public redistribution must provide the corresponding sources of bundled
copyleft distribution libraries alongside the exact application sources.

Embedded Code Mode uses QuickJS-NG 0.18.0 under MIT. Optional shared tracing uses
CyInsightLib 0.1.1 under MIT. Enabled builds ship their notices in `licenses/cymcp/`;
the release source bundle includes the exact dependency sources used for the build.
