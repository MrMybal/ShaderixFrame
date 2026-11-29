---
id: troubleshooting
title: Troubleshooting and current limits
description: Check common causes before rebuilding an edit or discarding work.
section: User guide
parent: welcome
previous: welcome#start
next:
order: 36
revision: 5
---

Start with the symptom you see. Save a copy of your project before experimenting; use **Undo**, [history or recovery](doc:recovery) if a check changes the edit.

## Find the relevant check {#usage}

| Symptom | First check | What success looks like |
| --- | --- | --- |
| Black preview or missing media | [Picture and source files](doc:troubleshooting#preview) | The expected frame appears |
| No sound | [Audio output and routing](doc:troubleshooting#audio) | Meters move and you hear playback |
| Graph changes have no effect | [Target, output and draft](doc:troubleshooting#graphs) | Bypass changes the intended picture or sound |
| Slow preview | Enable [proxies](doc:media), reduce heavy effects or press Enter to cache the work area | Playback improves; final export still uses original media |
| Wrong shortcuts or missing panels | Focus the intended panel; use **View > Reset This Workspace** if needed | The intended panel responds and is visible |
| Plugin fails | Check x64 compatibility, worker, plugin path/version and [supported contracts](doc:plugins) | The worker loads and the effect processes signal |
| Export differs from the current edit | [Interval and launch-time state](doc:troubleshooting#delivery) | A new job contains the intended edit |
| Manual or illustration is missing | [Restore the complete reader](doc:troubleshooting#manual) | Text and illustrations open locally |

## The preview is black or media is missing {#preview}

1. Seek inside a visible clip, beyond its fade; in a bundled example, try around four seconds. Check track visibility, clip opacity and duration.
2. If media is offline, use **File > Relink Missing Media** and select the relocated folder. Check the actual picture and sound when filenames are duplicated.
3. Check the output connection in the [layer or track graph](doc:composition#graphs). For a nested clip, apply its draft to the container.

**Expected result:** the correct frame appears at the playhead. If it stays black, keep the exact decoding or graph error. On Windows, `--warp` can help isolate a GPU issue by using software D3D11; it is slower than hardware rendering.

## Playback has no sound {#audio}

1. Choose the intended device under **Sequence > Sound Output** and read any device error in the status bar.
2. Check clip/track mute, solo, gain and whether the media contains an audio stream.
3. Follow the signal through the [mixer](doc:mixer) to the master. Bypass a suspect device and inspect any worker error.

**Expected result:** audio meters respond and the chosen output plays sound. If meters move but nothing is audible, recheck the output device and system volume.

## A graph change does not affect the result {#graphs}

Check which [graph and signal type](doc:composition#graphs) you are editing. Select the intended clip, track, channel and graph instance. Trace every branch to its output and disable bypass. In **DSP Graph**, use **Compile and Apply** to commit the draft; in a nested clip, use **Apply to Container**.

**Expected result:** comparing bypass changes the intended picture or sound. A validation error must be resolved before the graph can be applied. A diagram in this manual only explains routing; changing its view does not change the application.

## The export contains an older edit or the wrong interval {#delivery}

Check **Work Area Only**, the chosen interval and the destination in [Exports](doc:export). Apply nested drafts and start a **new** job after changing the edit: existing jobs keep launch-time state. Keep source media available and unchanged until the job finishes.

**Expected result:** the completed file has the intended first/last frames, picture, sound and synchronization. Verify it in a player, not only in the editor.

## The manual or an illustration does not open {#manual}

Extract or restore the complete **Documentation/** folder from the application package. Open **Documentation.html** beside **DocData/**; copying only the HTML is insufficient. Reopen the entry file and retry the topic from the tree or search.

**Expected result:** the application name, navigation, page text and illustrations appear without a server. If only notes/bookmarks are missing, use the same browser and manual location; storage may be unavailable. Export your current notes from **My space** before closing a temporary session.

## Current limits and reporting a problem {#limits}

The application targets Windows x64 and experimental native Linux x64 (Vulkan, glibc 2.39+). Audio is stereo, video decoding/encoding remains 8-bit and internal composition uses RGBA16F. Scopes target SDR display evaluation, and OFX hosting supports a subset. A complete OCIO/ACES/HDR-monitor workflow is not provided. Advanced timeline and curve controls retain their application-specific interactions.

If the problem persists, keep the application version, affected panel, exact error, a small reproduction and the expected result. For help-reader issues, also include browser/version and whether the copy is local or online. Review shared screenshots and project paths before filing an issue through the application's usual support channel.
