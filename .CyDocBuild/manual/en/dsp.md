---
id: dsp
title: DSP graph editor
description: Build stereo audio processing with CyDAW v2 graph validation and rendering.
section: User guide
parent: mixer
previous: devices
next: loudness
order: 26
revision: 4
---

Build stereo audio processing with CyDAW v2 graph validation and rendering.

## Build and apply a stereo processing graph {#usage}

```image
{"id": "dsp-image-1", "src": "assets/audio-dsp.png", "alt": "A parallel EQ graph: split, two EQ branches, stereo sum, output.", "controls": "minimal"}
```
A parallel EQ graph: split, two EQ branches, stereo sum, output.

```steps
{"items": [{"title": "Choose the channel and graph instance", "body": "Open DspStudy.sframe and DSP Graph. Choose the intended channel and graph instance. New Graph prepares a draft; an existing instance loads its embedded graph.", "result": "The intended instance or a new draft appears in the canvas.", "troubleshooting": "Changes to a different channel will not affect the sound being monitored."}, {"title": "Build the stereo path", "body": "Use Add DSP to search and add processors. Connect stereo ports from STEREO INPUT through processing to STEREO OUTPUT. Arrange or Fit All helps organize the canvas.", "result": "Input and output are joined through compatible stereo ports.", "troubleshooting": "Check that output is connected and that the graph has no feedback cycle."}, {"title": "Balance the parallel branches", "body": "For parallel EQ, feed two EQ nodes from the input, connect both to a stereo sum and connect the sum to output. Adjust branch gain to avoid clipping or an unintended doubled level.", "result": "Both EQ branches reach the sum without an unintended level increase.", "troubleshooting": "Reduce branch gain and compare bypass if the combined signal is too loud."}, {"title": "Compile and apply the draft", "body": "Select a node for its parameters; expose or automate the relevant values. Compile and Apply validates the draft and commits it as one undoable edit. Adding a new graph inserts it in the channel chain.", "result": "Validation succeeds and the graph becomes one undoable channel-chain edit.", "troubleshooting": "An unapplied draft does not change playback. Resolve the validation error before applying."}, {"title": "Listen and save", "body": "Listen to the processed output and compare bypass. Save the project to preserve topology and parameter automation. Use the supplied ParallelEQ.json to exchange a compatible graph.", "result": "Bypass changes the sound and reopening the saved project retains the graph.", "troubleshooting": "Recheck channel routing and output if bypass makes no difference."}]}
```

```callout
{"type": "note", "title": "Note", "body": "Edits in the DSP canvas are a draft until applied. Wheel zooms, middle-drag pans, Tab/double-click adds DSP and Delete removes selected nodes. The graph carries stereo audio, not video surfaces. Feedback cycles are not a supported way to build a delay."}
```

## Trace the two EQ branches {#parallel-eq}

This routing illustration does not process audio or edit the project. Open **Text view** to follow each connection; **Explore graph** enables pan and zoom. **Escape** returns scrolling to the page.

```graph
{"id": "dsp-parallel-eq", "title": "Parallel EQ", "controls": "minimal", "nodes": [{"id": "input", "title": "Stereo input", "description": "The same signal feeds both branches.", "x": 0, "y": 140, "inputs": [], "outputs": [{"id": "out", "label": "Stereo", "type": "data"}], "link": "doc:devices#usage"}, {"id": "eq-a", "title": "EQ A", "description": "First correction; adjust branch gain.", "x": 300, "y": 0, "inputs": [{"id": "in", "label": "Stereo", "type": "data"}], "outputs": [{"id": "out", "label": "Stereo", "type": "data"}], "link": "doc:dsp#usage"}, {"id": "eq-b", "title": "EQ B", "description": "Second correction of the same source signal.", "x": 300, "y": 280, "inputs": [{"id": "in", "label": "Stereo", "type": "data"}], "outputs": [{"id": "out", "label": "Stereo", "type": "data"}], "link": "doc:dsp#usage"}, {"id": "sum", "title": "Stereo sum", "description": "Adds the branches; watch the combined level.", "x": 600, "y": 140, "inputs": [{"id": "a", "label": "Branch A", "type": "data"}, {"id": "b", "label": "Branch B", "type": "data"}], "outputs": [{"id": "out", "label": "Stereo", "type": "data"}], "link": "doc:mixer#usage"}, {"id": "output", "title": "Stereo output", "description": "Processed signal returns to the channel chain.", "x": 900, "y": 140, "inputs": [{"id": "in", "label": "Stereo", "type": "data"}], "outputs": [], "link": "doc:loudness#usage"}], "links": [{"from": ["input", "out"], "to": ["eq-a", "in"]}, {"from": ["input", "out"], "to": ["eq-b", "in"]}, {"from": ["eq-a", "out"], "to": ["sum", "a"]}, {"from": ["eq-b", "out"], "to": ["sum", "b"]}, {"from": ["sum", "out"], "to": ["output", "in"]}]}
```

```diagram
{"type": "flow", "title": "Parallel routing summary", "description": "Both EQs receive the same input. Their outputs are added before the stereo output.", "nodes": [{"id": "input", "label": "Stereo input", "x": 0, "y": 140, "width": 180}, {"id": "eq-a", "label": "EQ A", "x": 300, "y": 0, "width": 180}, {"id": "eq-b", "label": "EQ B", "x": 300, "y": 280, "width": 180}, {"id": "sum", "label": "Stereo sum", "x": 600, "y": 140, "width": 180}, {"id": "output", "label": "Stereo output", "x": 900, "y": 140, "width": 180}], "edges": [{"from": "input", "to": "eq-a"}, {"from": "input", "to": "eq-b"}, {"from": "eq-a", "to": "sum"}, {"from": "eq-b", "to": "sum"}, {"from": "sum", "to": "output"}]}
```
