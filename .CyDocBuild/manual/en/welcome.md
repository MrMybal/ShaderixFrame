---
id: welcome
title: Welcome to ShaderixFrame
description: Learn video editing, node compositing, animation and audio in ShaderixFrame. This manual works entirely offline.
section: User guide
previous:
next: quickstart#usage
order: 0
revision: 7
---

ShaderixFrame is a video editor for assembling clips, compositing images, animating titles and mixing stereo sound. Start with an example, make a small edit and export a movie before exploring the specialized workspaces.

## Choose a starting point {#start}

| Your goal | Start here | Continue with |
| --- | --- | --- |
| Make a first movie | [Your first edit](doc:quickstart#usage) | [Export and delivery](doc:export) |
| Organize footage and cuts | [Projects and media](doc:projects) | [Timeline](doc:timeline), [trimming](doc:editing) |
| Build an image or effect | [Composition](doc:composition#graphs) | [Layer Graph](doc:layers), [Shader Graph](doc:shaders) |
| Animate titles or layouts | [Motion design](doc:motion) | [Titles](doc:titles), [keyframes](doc:animation) |
| Balance picture and sound | [Color grading](doc:grading) | [Audio editing](doc:audio-edit), [mixer](doc:mixer) |
| Control the editor with an assistant | [Assistant, CLI and MCP](doc:mcp) | [Public API reference](doc:api-links) |
| Fix an unexpected result | [Troubleshooting](doc:troubleshooting#usage) | [Saving and recovery](doc:recovery) |

```callout
{"type": "note", "title": "Which version does this guide describe?", "body": "This manual accompanies **0.15.0-alpha.4**, including managed Windows/Linux installations and autonomous portables. Examples and screenshots may contain French project names and titles, independent of the interface language."}
```

## Read and navigate the manual {#usage}

Open **Help > User Manual** for this overview, or **Ctrl+F1** for help about the active panel. **F1** alone switches to the Edit workspace. The installed `Documentation/Documentation.html` opens directly from local files; keep its **DocData/** folder beside it.

Choose English or Français in the header to stay on the same topic in the other language. The tree groups related pages; the breadcrumb returns to a parent. **Previous/Next** follows a suggested learning path. Browser Back/Forward retraces your own navigation.

Use the header search or **Ctrl+K** to search the manual. Results can jump to the matching section; clear content and code-language filters if a topic seems absent. Browser **Ctrl+F** searches only the current page. Reading positions are retained within the viewer session.

Hover or focus an image to zoom, pan or enlarge it inside this window; **Escape** reduces it. Touch controls remain visible. Diagrams also have an enlargement button and a text alternative. In an interactive graph, start with its text view or choose **Explore graph**; **Escape** returns to ordinary page scrolling. These illustration controls do not edit your project.

**My space** stores bookmarks and personal notes locally when browser storage permits it. Export them to keep a copy, especially if storage is unavailable. **Print guide** opens the complete illustrated guide; browser **Ctrl+P** prints the current page.

## From source material to a finished movie {#workflow}

```diagram
{"type":"flow","title":"An editing workflow","description":"Import source media, arrange clips, process picture and sound, then render a separate delivery file. Saving the project preserves the edit; exporting creates the movie.","nodes":[{"id":"node-0","label":"Import / Source","x":20,"y":65,"width":155},{"id":"node-1","label":"Timeline / clips","x":240,"y":65,"width":160},{"id":"node-2","label":"Effects / graphs / audio","x":465,"y":65,"width":175},{"id":"node-3","label":"Export / delivery","x":705,"y":65,"width":175}],"edges":[{"from":"node-0","to":"node-1"},{"from":"node-1","to":"node-2"},{"from":"node-2","to":"node-3"}]}
```

[Start your first edit](doc:quickstart#usage) · [Choose a local MCP access profile](doc:mcp#permissions)
