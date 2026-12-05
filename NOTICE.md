# Component provenance and licences

ShaderixFrame is developed and maintained by Cyberalien. Original ShaderixFrame code
is licensed under GNU Affero General Public License version 3 (AGPL-3.0-only); see LICENSE.
Existing third-party copyright notices and licences remain applicable.

CyInstaller 0.1.1 supplies the separate installer/updater engine under MIT. The
trusted engine fingerprints are in `.cyinstaller/engine.lock.json`; its licence
and dependency notices are copied into `licenses/cyinstaller/` in application
packages. Application releases explicitly use GitHub mode (HTTPS and SHA-256), without
an Ed25519 publisher key or release signature. The engines retained from the verified 0.15.0-alpha.4 distribution are pinned
by their exact file and archive fingerprints in the platform locks.

- `vendor/shaderixel/`: owner-authorized copies of Shaderixel's theme, common/JSON
  types, EffectGraph compiler, document graph, NodeEditor, blending shaders and
  **406** effect/generator shaders. Deterministic adapters in `src/adapters` and
  `plugins/shaderixel-library` supply the video/D3D11 boundary and English labels.
  The original snapshots and the upstream project remain unchanged.
- `vendor/cydaw2/`: CyDAW v2 graph definitions, AudioGraph/AudioRenderPlan, buffers,
  analysis, DSP catalogue/processors, widget/theme and graph/mixer/arrangement
  references. CyDAW is licensed under AGPL v3; its licence is preserved in
  `vendor/cydaw2/LICENSE` and included as `CYDAW-LICENSE.txt` in Windows packages.
  The IPC-4 VST3 worker is rebuilt from the locked `PluginWorkerMain.cpp` and
  `PluginIsolation.h`, with JUCE 8.0.15, for this alpha. The test VST3 fixture is
  development-only and is not distributed in the Windows package.
- JUCE 8.0.15: used by the VST3 worker under its AGPL v3 option. Original notices
  are in `vendor/juce-license/LICENSE.md` and `JUCE-LICENSE.md` in the package.
  The matching source release includes the JUCE source used by the worker,
  including its dependencies and their notices. Unused Android Firebase demo
  configurations are omitted. See `docs/LICENSING.md`.
- `vendor/cyui/`: [CyUI](https://github.com/MrMybal/CyUI) 1.3.0, commit
  `1e9ed1f5fb6981fb54644184766c44a3cb93691e`, under [MIT](https://github.com/MrMybal/CyUI/blob/1e9ed1f5fb6981fb54644184766c44a3cb93691e/LICENSE). The licence is also provided locally in `vendor/cyui/LICENSE` and in the package. It supplies common
  controls, themes, fonts, canvases, nodes, curves, source timelines, plots,
  inspectors and code editing. Its own ImGui copy is omitted: the application
  provides the single ImGui target. CodeEditor includes the MIT TextEditor;
  Code includes Lexilla, Scintilla headers and SciTE syntax data under their
  permissive licences. Original licences and notices are preserved in the
  snapshot and copied to `licenses/cyui/` by the binary packager. See
  `vendor/cyui/THIRD_PARTY_NOTICES.md` and `cyui.lock.json`.
- `vendor/imgui/`: the Dear ImGui docking snapshot used by Shaderixel; MIT licence
  in `vendor/imgui/LICENSE.txt`, distributed as `IMGUI-LICENSE.txt`.
- `vendor/cymcp/`: CyMCPSDK 0.8.0 development sources, commit
  `721df76c33e49d7d7b05bb55dc388e2b2207184b`, MIT. The selected build snapshot and
  fingerprints are recorded in `cymcp.lock.json`. Core, Platform, Http, MCP, AI, Local
  and ChatUI are linked statically. The LocalEngine launcher opens shared GGUF files
  with a user-supplied llama-server. Engine/dependency installation, examples,
  benchmark and SDK test applications are disabled. nlohmann/json, cpp-httplib and
  PicoSHA2 retain their MIT notices under `licenses/cymcp/`. HTTP clients use
  libcurl (curl license, `licenses/cymcp/third_party/curl/COPYING`); the local
  Windows build uses static libcurl with Windows Schannel. ChatUI reuses the
  application's single ImGui context and CyUI DocumentViews; MD4C is MIT and
  JetBrains Mono is SIL OFL 1.1. Their notices accompany `licenses/cyui/`.
  Optional CodeMode embeds QuickJS-NG 0.18.0 (MIT), pinned to
  `d7215b0ad3fc2c562e8317fd9bca058fd4863804`; its license accompanies enabled builds.
  Optional tracing uses the process-wide shared CyInsightLib 0.1.1 runtime (MIT),
  pinned by the SDK to `bc844721f2c1be0d037cc506be4f7d0d921329a4`.
- `vendor/cymodelhub/`: CyModelHub client 0.1.2, commit
  `bda477b76f563fef6b02213fe630a87530399c9f`, MIT (`LICENSE-MIT`). Only the client
  and its MIT platform helper compile; the separate GPL service, desktop app, CLI
  and MCP relay are not built or bundled. nlohmann/json 3.12.0 is MIT. The source
  lock is `cymodelhub.lock.json`; packages retain notices in `licenses/cymodelhub/`.
- `.CyDocBuild/vendor/cydoc/`: CyDoc 0.2.0 and its C++ local-route helper, MIT licence, pinned
  at `9837f815cdaa67e3206f68e15d04f4700f040dbf`. Provenance and SHA-256 hashes are
  in `.CyDocBuild/cydoc.lock.json`. The offline reader exports image/gallery/graph modules and static
  SVG diagrams; no Three.js runtime is included. Licence copies accompany the
  source and the Windows package under `licenses/cydoc/` and `Documentation/DocData/licenses/`.
- `vendor/openfx/`: ASWF OpenFX headers/examples at commit
  `e40728885390ec16276d11e00025de9b4282060c`, recorded in `openfx.lock.json`.
  BSD 3-Clause licence in `vendor/openfx/LICENSE.md`, distributed as
  `OPENFX-LICENSE.txt`. The unmodified Basic example is a test fixture; the host
  worker and OfxGain example are ShaderixFrame code.
- Root logos were supplied for this project. The procedural imagery, local shaders
  and generated demonstration soundtrack were created for ShaderixFrame.
  Windows Segoe UI and Consolas fonts are loaded from the operating system and
  are not redistributed; Dear ImGui's font provides the fallback.

The native plugin ABI, its worker and Gain/Latency examples, and the video, DSP,
cache and export adapters are ShaderixFrame code. Third-party plugins loaded by
users retain their own licences and are not included in the release.

This licence grant concerns this distribution. It does not change the licensing
or ownership of the separate Shaderixel or CyDAW projects.

Native Linux build dependencies are recorded in `linux-dependencies.lock.json` and
`imgui-sdl2.lock.json`. DXVK Native 2.6.1 is built from source under Zlib; its
libdisplay-info dependency is MIT. The two local DXVK changes supply an unknown
SDL display refresh rate and reduce default native logging. vkd3d 2.2's native
HLSL compiler is LGPL-2.1-or-later; its optional conditional optimization is
bounded by the accompanying patch. The original compiler source and patch are
included in the Linux package. No Wine runtime is used. SDL2 is Zlib; Pango,
Cairo, FFmpeg and bundled distribution libraries retain their separate notices
in `licenses/linux/`. GPU drivers and glibc remain operating-system components.
