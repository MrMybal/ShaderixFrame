<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/welcome">Documentation</a><br>
      <a href="https://mrmybal.github.io/ShaderixFrame/?lang=en">Showcase</a><br>
      <a href="https://github.com/MrMybal/ShaderixFrame">Repository</a><br>
      <a href="https://github.com/MrMybal/ShaderixFrame/issues">Issue tracker</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="40%" align="center" valign="middle">
      <img src="shaderixframe-logo-orange-sombre.png" alt="ShaderixFrame" width="192">
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Application license</sub><br><a href="LICENSE"><strong>GNU AGPL v3 only</strong></a></p>
      <p><sub>Version</sub><br><a href="docs/RELEASE_0.15-alpha.5.md"><strong>0.15.0-alpha.5</strong></a><br><strong>ALPHA</strong></p>
      <p><a href="https://github.com/MrMybal/ShaderixFrame/releases/tag/v0.15.0-alpha.5"><strong>Download</strong></a><br><sub>Windows / Linux x64 · install / portable</sub></p>
    </td>
  </tr>
</table>

<h1 align="center">ShaderixFrame</h1>
<p align="center">By <a href="https://github.com/MrMybal">Cyberalien</a></p>

A native Windows and experimental Linux video editor for video editing, HLSL-powered VFX, layered
compositing, motion design and audio processing. Assemble clips on a timeline,
build image and sound processing graphs, then animate and export the result.

> **ALPHA · 0.15.0-alpha.5**
>
> An experimental release for testing and feedback; features and compatibility
> remain subject to change. Alpha 0.15 includes an integrated assistant, a console CLI,
> live editor automation and four local MCP profiles, with Free as the default. Read the
> [version notes and known limitations](docs/RELEASE_0.15-alpha.5.md).

[![ShaderixFrame video editing workspace with composition preview, linked clips and a multitrack timeline](docs/screenshots/editing.png)](docs/screenshots/editing.png)

Workspace screenshots show **0.14.0-alpha.1** with bundled examples; the Assistant
capture shows **0.15.0-alpha.2**. Click an image
to inspect it at full size; project names and titles may be in French.

## The application

Import video, images and sound, arrange linked clips, trim or retime them, and add
titles, masks and transitions. A clip can contain its own timeline, effects and
graphs. Six workspaces cover **Edit**, **Effects**, **Motion**, **Color Grading**,
**Audio** and **Deliver**. Panels can be closed, docked or detached onto another
screen. The interface starts in English; French is available in **View > Appearance**.

Shaderixel's shader compiler and composition algorithms provide the image graph
foundation. Track graphs process individual tracks, the layer graph blends their
surfaces, and shader graphs define HLSL effects. CyDAW v2 supplies the DSP engine,
audio graph validation and signal analysis; CyUI supplies common interface components.

| Layer compositing | HLSL shader graph |
| --- | --- |
| [![Layer graph with track inputs, color corrections and compositing nodes](docs/screenshots/layer-graph.png)](docs/screenshots/layer-graph.png) | [![Shader graph with image input, desaturation, parameter and output nodes](docs/screenshots/shader-graph.png)](docs/screenshots/shader-graph.png) |
| Blend tracks and branch corrections with live node previews. | Build effects by connecting shader nodes and parameters. |

| Color grading | Audio DSP graph |
| --- | --- |
| [![Color grading panel with a correction chain and primary color controls](docs/screenshots/color-grading.png)](docs/screenshots/color-grading.png) | [![CyDAW DSP graph with two parallel EQ branches and a stereo sum](docs/screenshots/audio-dsp.png)](docs/screenshots/audio-dsp.png) |
| Stack corrections and adjust balance, exposure and contrast. | Route stereo audio through parallel processing branches. |

| Motion design | Nested clip editor |
| --- | --- |
| [![Motion design editor with a widget hierarchy and selected title on the canvas](docs/screenshots/motion-design.png)](docs/screenshots/motion-design.png) | [![Clip editor with its own composition preview, timeline and audio waveform](docs/screenshots/clip-editor.png)](docs/screenshots/clip-editor.png) |
| Arrange text and shapes with a hierarchy and canvas. | Edit a container's local timeline, composition and effects. |

## Features

- **Editing:** linked video/audio clips, filmstrips, waveforms, trimming, retiming,
  nested timelines, markers, regions, subtitles and keyframe curves.
- **VFX and compositing:** separate layer and shader graphs, track effects,
  406 Shaderixel effects and generators, masks and transitions.
- **Color:** primaries, wheels, curves, qualifiers, local masks, scopes and
  1D/2D/3D LUTs. Internal compositing uses RGBA16F; PNG16 and EXR half export are
  available. Video decoding and encoding currently remain 8-bit.
- **Audio:** CyDAW v2 DSP graphs, 50 stereo insert effects, mixer, buses, sends,
  automation, loudness analysis and latency compensation. Native/VST3 audio plugins
  and the supported CPU RGBA OpenFX subset use isolated workers.
- **Delivery and recovery:** background MP4/WAV/AVI/PNG/EXR/GIF export, EDL/SRT
  interchange, undo history, project versions and session recovery.
- **Automation and help:** native assistant, scriptable CLI and configurable local MCP;
  163 business operations plus 23 editor interface tools, with an English/French
  CyDoc manual and public MCP/C/C++ SDK references.

### Documentation

[Read the English manual](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/welcome)
or [ouvrir le manuel français](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/welcome).
Both open the same CyDoc 0.2.0 reader as the application, with task-based starting
points, guided learning paths, search, screenshots and a workspace gallery. The
bundled manual accompanies this release. The online manual follows the latest Pages deployment.

Start with [your first edit](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/quickstart/usage),
[choose the right graph](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/composition/graphs)
or [solve a problem](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/troubleshooting/usage).

**Help > User Manual** opens the bundled `Documentation/Documentation.html` through
`file://`; **Ctrl+F1** chooses help for the active panel. Keep the entire
`Documentation/` directory, including `DocData/`, beside the executable. Reading
works offline without a server, CDN or Node runtime. Search with **Ctrl+K**;
images and diagrams enlarge inside the window, and **Print guide** opens the
illustrated guide. Tutorials show expected results and troubleshooting for each
step. The parallel audio graph includes a text view and an optional exploration mode.

---

## Installation

ShaderixFrame 0.15.0-alpha.5 is available for **Windows 10/11 x64 (Direct3D 11)** and **experimental Linux x64 (Vulkan, glibc 2.39+)**. Linux needs an X11/Wayland desktop with XWayland, a Vulkan driver and fonts. The packages include the editor, CLI, workers, examples and complete offline manual.

| System | Install | Portable |
| --- | --- | --- |
| Windows x64 | [Per-user setup](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.5/ShaderixFrame-0.15.0-alpha.5-win-x64-setup.exe) | [Complete portable ZIP](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.5/ShaderixFrame-0.15.0-alpha.5-win-x64-portable.zip) |
| Linux x64 | [`.run` setup](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.5/ShaderixFrame-0.15.0-alpha.5-linux-x64-setup.run) · [local `.deb`](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.5/ShaderixFrame-0.15.0-alpha.5-linux-x64.deb) | [Complete portable ZIP](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.5/ShaderixFrame-0.15.0-alpha.5-linux-x64-portable.zip) |

1. Run the setup, or extract the **complete portable ZIP** into its own writable folder. Windows and `.run` installations default to the current user; installing the `.deb` with `sudo apt install ./FILE.deb` needs administrator rights. No publisher APT repository is added.
2. Start `ShaderixFrame.exe` on Windows or `./ShaderixFrame` on Linux. Open **File > Open Project** and choose `examples/CutStudy.sframe`, or import with **Ctrl+I**.
3. Use **Help > Check for Updates**. Each installed or managed portable copy uses its own `_cyinstall/` engine. Portable settings and assistant data live in **UserData/** and remain with that copy when moved. Keep personal projects/media outside program files, or in the portable `Projects/` or `Media/` folders.

Windows and `.run` setups propose a **ShaderixFrame** folder under the existing per-user programs parent and let you choose another permitted location. The corrected 0.15.0-alpha.5 packages reuse the validated application binaries. Existing installations keep their current directory; to change it, follow the [controlled uninstall/reinstall procedure](docs/CYINSTALLER.md#data-and-the-first-migration), retaining configuration and data. Never rename an installed folder or edit its receipt.

Updates use **GitHub mode: HTTPS and SHA-256**, without an Ed25519 release signature. Windows executables are not Authenticode-signed. `*-portable.zip` is the user download; `*-portable-payload.zip` and the platform payload ZIP are updater inputs. Keep all files in the extracted portable together.

For an old alpha.2 portable/legacy setup, or an unpublished development installation already using Ed25519, follow [installation and migration](docs/CYINSTALLER.md). Do not weaken an existing signed trust policy through an ordinary update. The [checksums](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.5/SHA256SUMS.txt) and [corresponding source with JUCE](https://github.com/MrMybal/ShaderixFrame/releases/download/v0.15.0-alpha.5/ShaderixFrame-0.15.0-alpha.5-source.zip) accompany the release. See the [known limitations](docs/RELEASE_0.15-alpha.5.md#known-limitations) and [Linux requirements](docs/LINUX.md).

## Assistant, CLI and MCP

ShaderixFrame 0.15.0-alpha.5 integrates **CyMCPSDK 0.7.5** (`35d2d4f`) for a native assistant,
headless `ShaderixFrameCLI.exe` and configurable loopback MCP access to an open
editor. The same registry retains the 163 editing operations. Open **View > Assistant**
or launch with `--assistant`; configure an installed provider or local model service.
Models and credentials are supplied separately. The assistant and console companion
are included in the alpha 0.15 packages.

The current sources also integrate the CyModelHub C++ client. In Assistant settings,
open **CyModelHub**, select a shared text GGUF and choose **Use selected GGUF**.
Configure an installed `llama-server` under Model connection settings. The engine
reads the shared entry directly; no model copy or download is made. See
[shared models](docs/CYMODELHUB.md).

The assistant can also operate the live editor: modes, detachable panels, view navigation,
preferences, shortcuts, nested clip drafts and visible controls. A connected CLI/MCP client
shares these UI tools and permissions; native plugin controls use Windows accessibility
when supported by the plugin. See **Editor interface automation** in the bundled manual.

[![Native Assistant panel beside the live composition and timeline in ShaderixFrame alpha 0.15](docs/screenshots/assistant.png)](docs/screenshots/assistant.png)

```powershell
ShaderixFrameCLI.exe list
ShaderixFrameCLI.exe describe set_sequence
ShaderixFrameCLI.exe invoke status --project=examples/CutStudy.sframe --warp
```

Use **Help > User Manual**, then **Integrated MCP automation**, for chat, permissions,
history, instance selection, JSON execution and independent runtime options. The
same guide is bundled with the application; `docs/assistant-config.example.json`
is the runtime configuration example. Existing `--mcp` and launch options remain.

Free is the default MCP profile: after **Start local MCP**, copy the MCP address and
connect without a token or another permission prompt. **Local controlled**, **Token
only** and **Protected** remain available through `access_profile` or `--mcp-profile`.
Explicit choices are preserved; configurations without a profile use Free. See the
bundled manual for the profile table.

## Source, build and required libraries

<details>
<summary>Build the Windows application from source</summary>

Use Windows x64, **Visual Studio 2022 with C++ x64 tools**, **CMake 3.24+**,
**Ninja**, **Python 3** and **Node.js 22+ / npm**. Node is used to generate help;
it is not needed by the installed application or reader.

```powershell
git clone https://github.com/MrMybal/ShaderixFrame.git
cd ShaderixFrame
npm ci --prefix .CyDocBuild --omit=peer --ignore-scripts
python tools/prepare_dependencies.py --audio-only
.\build.bat Release --safe-compile
```

This compiles Release without running test executables. The resulting application
is `build/Release/ShaderixFrame.exe`, with `ShaderixFrameCLI.exe`. CyMCPSDK, CyUI, Shaderixel, CyDAW v2, Dear ImGui and
OpenFX sources are pinned under `vendor/`; CyDoc uses a local archive and npm lockfile
under `.CyDocBuild/`. Their licenses are indexed below.

The optional VST3 worker requires JUCE 8.0.15. Restore the matching worker from the
published portable ZIP, or rebuild it from the complete corresponding-source asset.
Follow [Building ShaderixFrame](docs/BUILDING.md) for those steps, tests and packaging.
Native audio/DSP and OFX hosting can build without that optional worker.

To regenerate and check both documentation languages:

```powershell
python tools/build_cydoc.py --check --test
```

The same export ships locally and is deployed with the showcase by the GitHub Actions
workflow. See [documentation tooling](.CyDocBuild/README.md) for authoring and
[the native SDK](sdk/README.md) for plugin contracts. Build products, generated media
and optional downloads stay outside Git; Git LFS is not required.

To build the complete local English/French product showcase, including a copy of
that reader, run `node website/build.mjs`. See the [showcase build and preview guide](website/README.md).
Its standalone output is `dist/website/`. `node website/pages.mjs` also assembles
`dist/pages/` for publication, preserving the existing manual URLs.

</details>

---

## License

**ShaderixFrame's original code and documentation use [GNU AGPL version 3 only](LICENSE)
(`AGPL-3.0-only`).** Copyright © 2026 Cyberalien. Third-party components retain their
own terms. See [licensing and corresponding source](docs/LICENSING.md).

### Application and native components

| Library · source | License · terms | Use / scope |
| --- | --- | --- |
| [Shaderixel snapshot](vendor/shaderixel) | [Owner-authorized copies and provenance](NOTICE.md) | Shader compiler, graph/composition code and effect library; bundled source. |
| [CyDAW v2 snapshot](vendor/cydaw2) | [GNU AGPL v3](vendor/cydaw2/LICENSE) | DSP engine, graph validation, analysis and VST3 worker source. |
| [CyUI 1.3.0](https://github.com/MrMybal/CyUI) | [MIT](vendor/cyui/LICENSE) | Native interface modules; pinned source is bundled. Upstream source access may require permission. |
| [CyModelHub client 0.1.2](https://github.com/MrMybal/CyModelHub) | [MIT](vendor/cymodelhub/LICENSE-MIT) | Pinned C++ client only; the separate Hub service and model weights are not bundled. |
| [Dear ImGui](https://github.com/ocornut/imgui) | [MIT](vendor/imgui/LICENSE.txt) | Docking and native UI; the application supplies one shared target. |
| [CyUI text/syntax components](vendor/cyui/THIRD_PARTY_NOTICES.md) | [MIT and HPND-style permissive notices](vendor/cyui/THIRD_PARTY_NOTICES.md) | TextEditor, Lexilla, Scintilla headers and SciTE data used by the code editor. |
| [JUCE 8.0.15](https://github.com/juce-framework/JUCE) | [AGPL v3 / commercial dual license](vendor/juce-license/LICENSE.md); AGPL option used here | VST3 worker only; exact source and dependency notices accompany the corresponding-source asset. |
| [OpenFX](https://github.com/AcademySoftwareFoundation/openfx) | [BSD-3-Clause](vendor/openfx/LICENSE.md) | Native OFX headers and host integration; selected examples also serve as development fixtures. |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc) | [MIT](.CyDocBuild/vendor/cydoc/LICENSE) | Bundled offline image/gallery/graph reader and native route helper; generation tools remain separate. |
| [CyInstaller 0.1.0](https://github.com/MrMybal/CyInstaller) | [MIT](.cyinstaller/notices/LICENSE) | Installation and updates; GitHub/HTTPS/SHA-256 mode without a publisher key. |
| [CyMCPSDK 0.7.5](https://github.com/MrMybal/CyMCPSDK) | [MIT](vendor/cymcp/LICENSE) | Pinned development sources for operations, local MCP, providers and native ChatUI; see [provenance](cymcp.lock.json). |

Windows APIs provide D3D11, Media Foundation, WIC and system fonts. System fonts and
third-party user plugins are not redistributed. CyUI's optional CEF/browser and
Unreal integrations are not used; the manual includes no Three.js runtime.

### Documentation generation and checks

| Library · source | License · terms | Use / scope |
| --- | --- | --- |
| [marked 17.0.6](https://github.com/markedjs/marked) | [MIT](https://github.com/markedjs/marked/blob/v17.0.6/LICENSE.md) | Build-time Markdown compilation through the locked CyDoc package. |
| [PrismJS 1.30.0](https://github.com/PrismJS/prism) | [MIT](https://github.com/PrismJS/prism/blob/v1.30.0/LICENSE) | Build-time syntax highlighting. |
| [esbuild 0.25.12](https://github.com/evanw/esbuild) | [MIT](https://github.com/evanw/esbuild/blob/v0.25.12/LICENSE.md) | Documentation bundling during generation. |
| [Happy DOM 21.0.4](https://github.com/capricorn86/happy-dom) | [MIT](https://github.com/capricorn86/happy-dom/blob/v21.0.4/LICENSE) | Development-only DOM checks; not an application or reader runtime. |
| [Playwright Core 1.65.1](https://github.com/microsoft/playwright) | [Apache-2.0](https://github.com/microsoft/playwright/blob/main/LICENSE) | Development-only offline reader checks with an installed headless browser; not shipped. |

These tables index the main components, not every transitive dependency. Preserve
[NOTICE.md](NOTICE.md), [CyUI's component notices](vendor/cyui/THIRD_PARTY_NOTICES.md)
and all license files supplied with source and Windows packages.

## References and links

- [Interactive showcase](https://mrmybal.github.io/ShaderixFrame/?lang=en)
  · [Présentation française](https://mrmybal.github.io/ShaderixFrame/?lang=fr).
- [English documentation](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/welcome)
  · [Documentation française](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/fr/welcome).
- [Release notes and limitations](docs/RELEASE_0.15-alpha.5.md)
  · [Downloads](https://github.com/MrMybal/ShaderixFrame/releases/tag/v0.15.0-alpha.5).
- [MCP and SDK reference](https://mrmybal.github.io/ShaderixFrame/Documentation.html#/en/api-links)
  · [Build guide](docs/BUILDING.md).
- [Source repository](https://github.com/MrMybal/ShaderixFrame)
  · [Issue tracker](https://github.com/MrMybal/ShaderixFrame/issues).

Linux native build and validation: [docs/LINUX.md](docs/LINUX.md).
