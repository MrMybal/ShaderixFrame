---
id: quickstart
title: Your first edit
description: A complete path from an example or imported footage to a saved project and a rendered movie.
section: User guide
parent: welcome
previous: welcome#start
next: workspaces
order: 1
revision: 7
---

**Goal:** edit an example, add a title and produce a movie. **Before you start:** have a working ShaderixFrame installation with the complete `examples/` folder, or your own supported media. Menu names below follow the default English interface.

## Make your first edit {#usage}

```steps
{"items": [{"title": "Open a practice project", "body": "Choose **File > Open Project**, then `examples/CutStudy.sframe`. Save a copy under a new name. To use your own footage instead, start with **File > New from Template** and import with **Ctrl+I**.", "result": "Clips appear on the timeline and the composition shows a picture when you seek into a clip, around four seconds in the example.", "troubleshooting": "If the preview is black, seek beyond the fade and check [preview and media problems](doc:troubleshooting#preview)."}, {"title": "Play, trim and split", "body": "Press **Space** to play or stop. Select a clip and drag an edge to trim it. Place the playhead inside the clip and press **S** to split; **Ctrl+Z** undoes the experiment.", "result": "The clip edge or cut changes at the chosen time. Linked picture and sound stay together.", "troubleshooting": "Click the timeline before using shortcuts and check that its tracks are unlocked. See [linked editing](doc:editing#usage)."}, {"title": "Adjust the selected picture", "body": "Select a video clip, open **Properties** and change its position, scale or opacity. Make one change at a time and compare the composition.", "result": "Only the selected clip changes. Changing clip Scale changes the rendered content.", "troubleshooting": "If you only magnified the viewer, the export size has not changed. See [viewer zoom](doc:composition#usage)."}, {"title": "Add a readable title", "body": "Add a title from the timeline add menu. Edit its text in **Properties**, then move and trim the title clip to overlap the picture. For an animated value, use **K** beside that parameter at two different playhead times.", "result": "The title appears during its clip interval; a keyed parameter changes between the two times.", "troubleshooting": "Check the title interval, opacity and position. Continue with [titles](doc:titles) or [keyframes](doc:animation)."}, {"title": "Save and render a movie", "body": "Save with **Ctrl+S** as a `.sframe` project. Open **Exports**, choose **MP4 H264/AAC**, select a destination and start the job. After completion, play the resulting file.", "result": "You have an editable project and a separate movie with picture and sound.", "troubleshooting": "For an unexpected interval or result, check [export settings](doc:export#usage). Later edits require a new export job."}]}
```

```image
{"id": "quickstart-image-1", "src": "assets/editing.png", "alt": "A linked edit with titles, procedural images and an audio waveform.", "controls": "minimal"}
```

```callout
{"type": "note", "title": "Project and movie", "body": "Saving a project does not render a movie or copy all source media. Keep sources available, or [collect media](doc:projects#usage) before moving to another computer."}
```

## Installation and updates {#updates}

Windows and `.run` setups propose a **ShaderixFrame** folder under the usual per-user programs parent. The folder page lets you choose another location where you have permission to install. The `.deb` keeps its fixed APT-managed program location.

An existing installation, including one in `ShaderixFrame-CyInstaller`, stays at its recorded path. To change it, save and close the editor, back up projects, media and any files stored beside the program outside both installation folders, then use that copy's trusted uninstaller while keeping **configuration and data**. Install again into the empty normal ShaderixFrame folder or a chosen location and verify your saved project and settings. Do not rename an installed folder or edit its receipt. The corrected 0.15.0-alpha.4 packages reuse the same application binaries and do not cause an automatic version upgrade.

Installed copies and managed portables use **Help > Check for Updates**. The local **_cyinstall/** engine handles version selection, downloads, verification, normal closure, relaunch, startup confirmation and rollback. Choosing **Later** keeps the editor open. If unsaved work remains, choose **Save**, **Discard** or **Cancel**; saving includes open nested drafts, and a failed/cancelled save keeps the editor open.

The alpha uses the **beta** channel. Releases use **GitHub mode**, with HTTPS and SHA-256 verification and no Ed25519 signature. A missing engine requires repair or a fresh complete portable extraction. The portable keeps configuration, assistant history, data, cache and logs in **UserData/**. Its own updater follows the folder when moved and does not update another copy.

For an old alpha.2 portable, extract the new portable in a separate folder and explicitly copy known settings/recovery with the migration tool described in the installation guide; keep originals and media. No settings are silently moved. A development installation that already adopted Ed25519 cannot downgrade trust through an ordinary GitHub-mode update: back up, use its trusted uninstall while keeping configuration/data, then install the new setup explicitly.

[Choose another practice project](doc:examples) · [Export settings and formats](doc:export)
