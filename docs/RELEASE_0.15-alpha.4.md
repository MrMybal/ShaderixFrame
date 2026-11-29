# ShaderixFrame 0.15.0-alpha.4

Experimental release for testing and feedback. This release brings together the
native Linux port, current editing/assistant integrations and CyDoc 0.2.0 manual.

## Changes

Packaging correction: Windows and `.run` setups now propose `ShaderixFrame` under
the same per-user programs parent, with custom destinations still available.
Version and application binaries are unchanged. Existing installations keep their
recorded location; see the controlled relocation procedure in the installation guide.

- Windows x64 setup and complete autonomous portable.
- Experimental native Linux x64 editor and CLI, Vulkan rendering, FFmpeg media,
  stereo audio, plugin workers, .run/.deb installers and a complete portable.
- CyInstaller GitHub-mode updates through HTTPS and SHA-256, without signing keys.
  The permanent app ID and installed Windows/XDG configuration locations remain.
- Startup confirmation, normal save/close/relaunch and available rollback;
  portable settings and state follow the moved copy in UserData/.
- CyUI 1.3.0, CyMCPSDK 0.7.5, shared CyModelHub GGUF selection and the bilingual
  CyDoc 0.2.0 manual with guided paths, expected results and clearer diagrams.

## Installation and migration

Use the platform setup or `*-portable.zip` from the
[release](https://github.com/MrMybal/ShaderixFrame/releases/tag/v0.15.0-alpha.4).
Portable payload ZIPs are updater inputs. Keep complete extracted folders together.
See [installation, verification policy and migration](CYINSTALLER.md).
Old alpha.2 copies need an explicit first installation or new portable extraction.
A development copy already using Ed25519 cannot take a normal downgrade to GitHub
mode; preserve data and explicitly reinstall using the documented procedure.

## Known limitations

- Alpha software: save independent project backups and retain original media.
- Windows 10/11 x64 and D3D11; executables are not Authenticode-signed.
- Linux x64 is experimental; the bundled runtime targets glibc 2.39+ and requires
  a desktop, XWayland, Vulkan driver and fonts. WSL/software GPU/dummy audio tests
  do not validate hardware video drivers or physical audio output.
- Stereo audio, 8-bit video decode/encode, RGBA16F internal composition; limited
  OFX host subset and SDR-display scopes, without a complete OCIO/ACES/HDR workflow.
- Windows plugins cannot run in the native Linux workers. Native plugin window
  accessibility has no Linux AT-SPI backend; parameter/state automation remains.
- Models, provider credentials and third-party plugins are supplied separately.
- GitHub mode checks HTTPS and SHA-256; it does not provide an Ed25519 signature.
  Online updates require release assets accessible without authentication.

Report reproducible problems through the
[issue tracker](https://github.com/MrMybal/ShaderixFrame/issues).
