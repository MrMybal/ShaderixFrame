---
id: layers
title: Layer compositing graph
description: Combine track surfaces through explicit branches, blends and corrections.
section: User guide
parent: composition
previous: composition#graphs
next: track-graphs
order: 10
revision: 4
---

Combine track surfaces through explicit branches, blends and corrections.

## Connect track surfaces to the composition output {#usage}

```image
{"id": "layers-image-1", "src": "assets/layer-graph.png", "alt": "Layer Graph is the composition graph, separate from shader compilation.", "controls": "minimal"}
```
Layer Graph is the composition graph, separate from shader compilation.

Each video track produces a transparent surface from its timeline clips. The layer graph connects these surfaces to blend, correction, effect, LUT, Shader Graph and output nodes. The automatic stack follows track order, blend modes and opacity; an explicit graph allows branches, shared inputs and local corrections before blending.

```steps
{"items": [{"title": "Frame the intended composition", "body": "Open Layer Graph and frame the graph with Fit All. Rebuild from Tracks constructs a graph from the current stack; use Undo if you wanted to keep an existing custom arrangement.", "result": "The current nodes and composition output are visible.", "troubleshooting": "Rebuild from Tracks replaces custom routing; use Undo if you need the previous graph."}, {"title": "Connect foreground and background", "body": "Connect an output port to a compatible input. For a blend, connect the background image and the foreground layer; supply a mask when needed. End the composition at the output node.", "result": "A connected branch reaches the composition output.", "troubleshooting": "Check the two blend inputs and their order if a layer covers the wrong image."}, {"title": "Adjust one branch", "body": "Select a node to edit its properties. Add corrections, LUTs or a Shader Graph node where processing belongs. Animate exposed parameters with keys in sequence time.", "result": "The selected branch changes while the other input remains a comparison.", "troubleshooting": "Verify the selected node and playhead time before editing an animated value."}, {"title": "Inspect the routed image", "body": "Wheel zooms, middle-drag pans and right-click offers node actions. Right-click an input to disconnect it. Inspect live previews and the final image to confirm routing.", "result": "Live node previews and the final image agree with the intended route.", "troubleshooting": "For a black output, trace the connections from the track input to output; see [graph checks](doc:troubleshooting#graphs)."}]}
```

```callout
{"type": "note", "title": "Note", "body": "Layer Graph decides how images are composed. Shader Graph builds an image-processing shader. DSP Graph processes audio. They share interface components but serve different signal types; they are not interchangeable."}
```
