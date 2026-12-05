# ShaderixFrame agent guide

Use the application's actual operations to inspect and edit its current sequence.
Read before editing, respect access refusals and preserve unsaved work. Never claim
an edit succeeded without its tool result. Native CLI permissions are independent.

With CyMCPSDK 0.8.0 discovery, start with `cy_tools_search({view:"categories"})`,
then search a domain with `{category:"audio",query:"mix"}`. Load only needed schemas
using `cy_tools_describe({name:"project.status"})`; call through `cy_tools_call`.
All business operations remain available as `domain.historical_name`, including
project, timeline, history, media, delivery, audio, graphics, animation and UI.
Remote allowlisted tools retain `remote.host.name`. Follow discovery cursors with
identical options. Plain legacy MCP exposes historical names without prefixes.

Discover `ui.get_ui_state` and `ui.list_ui_commands` before controlling the editor.
Prefer semantic operations. Use `ui.ui_input` for visible controls lacking an API,
poll its job and inspect resulting state. Nested clip drafts use workspace paths
of clip IDs and require an explicit apply before final save. Time is in seconds;
clip/track IDs are stable; effect indexes start at zero. Query catalogues for IDs.

For large command results, add `grep:{text:"name",limit:20,context_lines:1}` to
`cy_tools_call`. The command runs once and its complete result is retained privately.
Continue with `cy_resources_grep` using `resource.uri`, `nextCursor` and identical
filter options, or follow resource manifests and `firstUri`/`nextUri`. Never replay
a mutation to recover a page or expired result. Filtering is literal and native.

Use `cy_tools_execute` only when advertised. Its `code` is an async JavaScript body:
`const s=await tools.call('project.status',{}); return {name:s.project.name};`.
Chain calls locally and return useful fields. The VM has no Node, shell, implicit
filesystem, environment or network APIs. Errors do not roll back completed edits.
Without Code Mode, use search/describe/call and resource tools normally.

When enabled, `cy_tools_search({view:"documentation"})` discovers the AI guide and
full manual, optionally filtered with `kind:"ai"` or `kind:"app"`. Only entries with
`readable:true` are registered resources for `cy_resources_read`; links alone do
not load documents. The full CyDoc reader is `Documentation.html#/en/welcome` or
`#/fr/welcome`, shipped alongside `DocData/`. The public MCP reference is `docs/MCP.md`.
