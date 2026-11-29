---
id: composition
title: Composition viewer and comparison
description: Inspect the final image without changing the scale of the clips.
section: User guide
parent: welcome
previous: welcome#start
next: layers
order: 8
revision: 4
---

Inspect the final image without changing the scale of the clips.

## Inspect and compare the final image {#usage}

Wheel zooms around the pointer. Fit shows the whole image, 1:1 shows source pixels and the menu offers 25–1600%. Ctrl+0 fits, Ctrl+1 sets 100%, Ctrl with plus/minus zooms. H over the image selects Hand; middle-drag, Space-drag, Shift+wheel, horizontal touchpad scroll and the margin drag pan the view. The minimap indicates and moves the visible area.

Preview rendering follows the viewing zoom up to sequence resolution. Above 200%, pixel display becomes sharp for inspection. Viewer zoom is a navigation setting: use the clip’s Scale property to resize actual content. Guides can show safe action/title areas, thirds, center and a target aspect ratio.

```steps
{"items": [{"title": "Step 1", "body": "Choose Snapshot to store image A. Enable A/B and drag the wipe to compare against the current B image. A snapshot is a reference, not a new clip."}, {"title": "Step 2", "body": "Right-click the viewer to export the current frame as PNG or EXR half. Copy Image (Ctrl+Shift+C) puts a sequence-resolution image on the Windows clipboard."}, {"title": "Step 3", "body": "For grading comparisons, use Color Grading’s before/after and reference controls. Judge numeric HDR data with the precision and scope limitations in mind."}]}
```


## Choose the right graph {#graphs}

Before adding nodes, identify the signal and target. Screenshots show the real editor; diagrams in this manual explain the signal path.

| Graph | Input and output | Use it to |
| --- | --- | --- |
| [Layer Graph](doc:layers) | Surfaces from several tracks → final composition | Blend layers and branch corrections |
| [Track Graph](doc:track-graphs) | One track’s image → that track’s surface | Process a whole track before blending |
| [Shader Graph / HLSL](doc:shaders) | Image inputs and parameters → processed image | Define how an image effect works |
| [DSP Graph](doc:dsp) | Stereo audio → stereo audio | Route audio processors on a channel |

Choose the clip, track or channel first. Connect the output, compare bypass and apply drafts where required. Image and audio graphs are not interchangeable.
