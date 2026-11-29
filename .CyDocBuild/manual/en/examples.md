---
id: examples
title: Example projects and practice
description: Use the bundled examples to explore each workflow with reproducible media.
section: User guide
parent: quickstart
previous: quickstart#usage
next:
order: 35
revision: 4
---

Use the bundled examples to explore each workflow with reproducible media.

## Choose an example for your task {#usage}

| File in examples/ | Practice |
| --- | --- |
| FirstLight.sframe | Play the procedural title/light scene and original audio |
| CutStudy.sframe | Trim linked clips and compare ripple vs keep-gap |
| GraphStudy.sframe | Change the desaturation parameter and animate it |
| LayerGraphStudy.sframe | Trace warm/cool branches and their animated blend |
| MotionStudy.sframe | Change a widget anchor and title size |
| ClipStudy.sframe | Edit a nested timeline and Apply to Container |
| GradingStudy.sframe | Bypass each correction and compare scopes |
| DspStudy.sframe / ParallelEQ.json | Inspect two EQ branches and stereo sum |
| MixerStudy.sframe | Follow bus/send routing and effect tails |
| PrecisionStudy.sframe | Export a half-float frame with HDR values |
| TransitionStudy.sframe | Adjust overlap and transition duration |
| MaskStudy.sframe / VfxStudy.sframe | Inspect mask guides and effect processing |

Save a copy before changing an example. Some scenes fade in and out: seek to around four seconds to see a representative image. The supplied soundtrack is generated for demonstration; keep its relative file beside the projects when moving the example folder.


## Practice without starting from scratch {#practice}

1. Open **CutStudy.sframe**, save a copy and change one cut. Compare a trim that closes the interval with one that keeps the gap; undo between attempts. **Expected result:** you can recognize how clips after the cut move. See [editing](doc:editing#usage).
2. Open **GraphStudy.sframe** or **DspStudy.sframe**, save a copy and trace input to output. Change one parameter and compare bypass; apply the DSP draft. **Expected result:** you can identify the branch responsible for the picture or sound change. See [choosing a graph](doc:composition#graphs).
3. Export a short interval from your copy. **Expected result:** a separate file reproduces your change, and the original example remains available for another attempt. See [export](doc:export#usage).
