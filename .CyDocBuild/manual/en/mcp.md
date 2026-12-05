---
id: mcp
title: Integrated MCP automation
description: Use the integrated assistant, command line and MCP on the same application operations.
section: User guide
parent: welcome
previous: welcome#start
next: api-links
order: 33
revision: 14
---

Use the integrated assistant, command line and MCP on the same application operations.

## Using this feature {#usage}

Start ShaderixFrame.exe with --mcp-compact to expose the discovery gateway over standard input/output, one JSON-RPC message per line. --hidden supports background automation. Plain --mcp retains full-schema discovery with historical names. The client and that process’s interface share one sequence; this does not attach to a different already-running instance. All 163 business operations and 23 interface tools remain discoverable in the 0.15 editor. The standalone CLI exposes the business operations; category counts describe the connected instance.

```json
{
  "mcpServers": {
    "shaderixframe": {
      "command": "path/to/ShaderixFrame.exe",
      "args": ["--mcp-compact"]
    }
  }
}
```

```steps
{"items": [{"title": "Step 1", "body": "Replace command with the executable’s path in your local MCP client configuration. Use the client’s normal process-launch mechanism and a writable project/media location."}, {"title": "Step 2", "body": "Initialize the MCP connection and list gateway tools. Search for project.status with cy_tools_search, load its schema with cy_tools_describe, then invoke it through cy_tools_call. Query catalogues before choosing effect IDs or parameter names."}, {"title": "Step 3", "body": "Use stable clip/track IDs returned by imports or status. Time is in seconds; effect indexes start at zero. An omitted effect or -1 generally targets clip parameters when the tool contract permits it."}, {"title": "Step 4", "body": "Validate responses: isError reports a rejected operation. Save explicitly with save_project. For long work use start_export, export_status and cancel_export rather than blocking the client."}]}
```

| Area | Representative tools |
| --- | --- |
| Projects / edit | status, open_project, save_project, select_clips, move_clips, split_clips |
| Graphics | get_graph, set_graph, set_shader, add_effect, set_keyframe |
| Mixing | set_mix_channel, set_send, add_mix_effect, set_mix_keyframe |
| Delivery | render_frame, start_export, export_status, cancel_export |
| History | undo, redo |

```callout
{"type": "note", "title": "Alpha 0.15", "body": "The assistant and console companion are included with this alpha. Earlier 0.14 packages do not contain them. Providers, models and credentials are configured separately."}
```

On Linux, use `ShaderixFrame` and `ShaderixFrameCLI` without `.exe` in the commands below.

## Integrated assistant {#assistant}

Open **View > Assistant**, or start with `--assistant`. The panel uses CyMCPSDK ChatUI and native CyUI Markdown rendering. Open **Assistant settings**, detect installed providers, select a detected connection or enter its provider ID and settings, then choose **Connect / New chat**. Discovery runs on a worker and sends no prompt. No provider is silently substituted after an error.

Use an existing Ollama, LM Studio or llama.cpp service for local models, a compatible API endpoint, or an installed native CLI such as Codex. Select a model from the actual returned catalogue; a remote API requires an explicit model choice. API keys come from the named environment variable and remain outside conversation files. Executable arguments are a JSON array and are launched without a shell. Models, engines, CLIs and credentials are not bundled or installed automatically.

**AI may use application tools** attaches the shared registry on the next connection. Tool-capable transports include Codex dynamic tools and compatible API function calls. Other native agents need their own configured MCP connection; attaching tools to an unsupported transport reports an error. Native agent permissions remain separate from application permissions.

Messages stream into the transcript. Cancel interrupts an active turn while retaining its partial response. Errors remain visible. Attachments selected with the composer are loaded on its worker and transmitted only when you send. Their supported types depend on the provider/model. Enable **Save conversation history** for private atomic checkpoints under the assistant's conversation directory. Restore uses the selected history ID and the exact saved native session; it never automatically resends a turn. Reconnect preserves that session.

## Shared models with CyModelHub {#shared-models}

In Assistant settings, open **CyModelHub** to browse the shared catalogue. Select a text GGUF and choose **Use selected GGUF**. Under **Model connection settings**, supply your installed `llama-server`; the optional service executable overrides normal CyModelHub discovery (`CYMODELHUB_SERVICE` also works). Save these settings in the existing Assistant configuration. A missing service shows a link to the official setup.

Catalogue queries and engine startup run on a worker. The selected identity and GGUF/text compatibility are checked before the engine opens the returned shared entry directly. No model copy, automatic download or hash-verification claim is made. Install missing models in CyModelHub, then refresh. Other formats remain visible but are not loaded by this engine. Existing provider model selection remains available. Closing the application stops only its own local engine and leaves CyModelHub active.

## Command line {#cli}

`ShaderixFrameCLI.exe` is a console companion. `ShaderixFrame.exe --cli` accepts the same commands and bypasses window creation. Existing application launch options remain available outside CLI mode.

```powershell
ShaderixFrameCLI.exe help
ShaderixFrameCLI.exe list
ShaderixFrameCLI.exe describe set_sequence
ShaderixFrameCLI.exe invoke status --project=examples/CutStudy.sframe --warp
ShaderixFrameCLI.exe invoke set_sequence --json='{"name":"Scripted edit"}' --allow-changes --save=edited.sframe --warp
```

Use `--args=arguments.json` instead of inline JSON when shell quoting is inconvenient. Output is JSON with `ok` and `result`, `operations` or `operation`. Errors produce JSON on stdout plus diagnostics on stderr. Exit codes: 0 success, 2 invalid arguments/JSON/schema, 3 permission or confirmation required, 4 authentication, 1 another failure. A standalone invocation owns its sequence; use `--save` for durable edits. Standalone exports keep the process alive until its export jobs finish. They do not attach to a running editor implicitly.

## Connect to the open editor {#instances}

In Assistant settings, **Start local MCP** starts an HTTP server on `127.0.0.1`. Free is the default profile: use **Copy MCP address** and connect with that address alone. The address ends in `/mcp`; direct SDK JSON calls use `/v1`. No public-network interface is bound. Host and Origin checks remain active. The server is started only when requested.

CyMCPSDK 0.7.5 publishes `GET /.well-known/cymcp` on that same port. This public announcement contains only `protocol`, `path`, `name`, `version` and `requiresToken`, including in Protected mode without a token. The version matches the MCP server's SDK version; `status` returns the application version. Credentials and tool catalogues stay out of the announcement. CyMCPHub handles port scanning and verifies the MCP identity; ShaderixFrame does not scan other applications.

```powershell
ShaderixFrame.exe --mcp-http --mcp-info=private/instance.json --assistant
ShaderixFrameCLI.exe invoke status --connect=http://127.0.0.1:PORT/mcp
ShaderixFrameCLI.exe invoke set_sequence --json='{"name":"Address-only edit"}' --connect=http://127.0.0.1:PORT/mcp
```

Replace `PORT` with the actual address shown in Assistant settings. `--connect=private/instance.json` remains supported. Descriptors are removed on normal shutdown; token-bearing profiles store a private credential in that file. Keep such files out of Git and shared folders. `--mcp` uses stdio; `--mcp-compact` exposes the compact gateway. `ShaderixFrameCLI.exe mcp` and `serve --info=private/instance.json` provide standalone sessions.

## Permissions and editor state {#permissions}

| Profile | HTTP token | Operations |
| --- | --- | --- |
| Free (`free`, default) | None | All registered operations, without another confirmation |
| Local controlled (`local_controlled`) | None | Instance write permission and unsaved-work confirmation |
| Token only (`token_only`) | Required | All registered operations, without another confirmation |
| Protected (`protected`) | Required | Instance write permission and unsaved-work confirmation |

Set `"access_profile": "protected"` in the automation configuration, or use `--mcp-profile=protected` on either executable. Valid IDs are `free`, `local_controlled`, `token_only` and `protected` (`protected_access` is also accepted). An explicit choice is preserved. Existing configuration files without this field use Free; invalid values report an error. A command-line profile overrides the configured profile for that process.

Assistant settings also save a profile choice while preserving other configuration fields. Restart the application to apply it; a running server retains its current profile. Without `--automation-config`, the saved choice uses `automation.json` in this copy’s Assistant folder:

| Copy | Assistant folder |
| --- | --- |
| Windows installation | `%LOCALAPPDATA%/ShaderixFrame/Assistant` |
| Linux installation | `$XDG_CONFIG_HOME/ShaderixFrame/Assistant`, normally `~/.config/ShaderixFrame/Assistant` |
| Managed portable, either system | `UserData/config/Assistant` inside that portable’s folder |

A custom configuration remains the selected configuration file.

The assistant, CLI and MCP share the same operation registry. Free and Token only permit edits, Undo, saving and replacement of unsaved projects without a write toggle or discard confirmation. The 163 business operations and 23 GUI operations keep their argument schemas, project validation, rollback and owning-thread dispatch. Free does not install a shell or add unselected external tools.

In controlled profiles, **Allow application changes** or `--allow-changes` enables writes; a connected CLI cannot grant it. Replacing unsaved work additionally requires **Allow replacing once** or standalone `--confirm-discard`. Synthetic input cannot grant these permissions or change the saved profile. No operation is automatically replayed after a timeout, cancellation or expired reference. Provider account authentication and native agent permissions remain separate.

## Editor interface automation {#interface}

The assistant, connected CLI and MCP can inspect and operate the actual editor interface in addition to the 163 business operations. `get_ui_state` reports open panels, mode, monitor geometry, theme/language, navigation and the active nested editor. `list_ui_commands` discovers stable command IDs and their enabled state. Labels follow the selected UI language; IDs stay stable.

| Need | Operations |
| --- | --- |
| Command palette | `list_ui_commands`, `ui_command` |
| Modes and windows | `ui_workspace`, `ui_panel` (show/close/focus, resize, detach, dock with another panel) |
| View navigation | `ui_view` (timeline, composition, shader/layer/track/DSP graphs, motion) |
| Theme, language and shortcuts | `ui_preferences`, `list_ui_shortcuts`, `ui_shortcut` |
| Effect/channel/source selection | `ui_focus`, `ui_open_source` |
| Nested clip editing | `ui_clip_editor`, `get_ui_clip_project`, `ui_clip_invoke` |
| Visible controls | `get_ui_items`, `ui_input`, `get_ui_input`, `ui_cancel_input` |
| Native plugin controls | `get_ui_native_windows`, `get_ui_native_controls`, `ui_native_control` |
| File selection and help | `ui_file_list`, `ui_show_help` |

Free and Token only allow registered UI operations without an extra write prompt. In controlled profiles, modifying UI calls require **Allow application changes**, including clicks and keyboard input; synthetic input cannot grant that permission or approve the unsaved-project confirmation. Business validation and Undo remain active in every profile. File and folder commands accept `file_path`; omitting it reports `PathRequired` instead of opening a blocking native picker. The attachment picker accepts the same path during automated input. Directory discovery reads only the explicitly supplied directory, without recursion or file contents.

Prefer semantic commands and parameters. For a remaining visible control, query `get_ui_items` for its ID and current rectangle, then request a click, text replacement, key, wheel or drag with `ui_input`. The input is delivered across render frames entirely inside this application's ImGui context. Poll `get_ui_input` for the returned job before sending the next gesture, and inspect the resulting document/UI state. Completion confirms delivery, not the success of a business edit. Missing/disabled controls fail; cancellation, revoked permissions and application shutdown release synthetic keys/buttons. Input is never replayed. Only the latest input job is retained, privately for its caller. `include_active_text` optionally reads the focused standard text input; password fields are excluded.

Use `workspace: [containerClipId, ...]` to address an already-open nested clip editor. `ui_clip_invoke` accepts a business operation name and its usual JSON arguments. Changes stay in the real local draft until `ui_clip_editor` with `action: "apply"`; controlled profiles refuse reloading unsaved drafts; Free and Token only allow it. Panels, commands and views accept the same workspace path.

Native plugin control discovery is limited to this workspace's actual open VST3 worker processes. Windows accessibility provides invoke/value/range/toggle/selection/expand actions where the plugin supports them. Locked channels cannot be edited through this route. Custom plugin surfaces without accessible controls remain controlled through the plugin's exposed parameters and state API. Other applications, browser/account windows and credentials are outside this window bridge.

```powershell
ShaderixFrameCLI.exe invoke ui_workspace --json='{"mode":"audio"}' --connect=private/instance.json
ShaderixFrameCLI.exe invoke ui_panel --json='{"panel":"DSP Graph","visible":true}' --connect=private/instance.json
```

## Independent runtime options {#optimizations}

CyMCPSDK 0.8.0 adds categories, native result filtering, optional embedded JavaScript and a documentation index. The assistant and HTTP MCP expose five discovery/resource tools by default. Stdio `--mcp-compact` (CLI `mcp --compact`) selects this gateway; plain `--mcp` retains historical tool names and full schemas. In the gateway, domain prefixes such as `project.status`, `audio.*`, `timeline.*` and `ui.*` organize the same operations. Search with `cy_tools_search({view:"categories"})` for function counts, then `{category:"audio",query:"mix"}`; load the required schema with `cy_tools_describe` before `cy_tools_call`. Follow `nextCursor` with identical filters.

Add `grep:{text:"name",ignore_case:true,limit:2,context_lines:1}` to `cy_tools_call` to retain the complete result and send only matching lines. Continue through `cy_resources_grep` with the returned `resource.uri`, `nextCursor` and identical options. Pagination never replays the operation, and no external grep executable is used.

`code_mode:true` requires a build with `CYMCP_BUILD_CODE_MODE=ON`. The sixth tool, `cy_tools_execute`, runs an async JavaScript body inside the application: `const s=await tools.call('project.status',{}); return {name:s.project.name};`. Chain calls and return selected fields; intermediate results remain local. QuickJS needs no Node.js, shell or helper process. Policies, schemas, cancellation and private resource ownership remain enforced. Completed mutations are never retried or rolled back after a script error. Builds without Code Mode retain the five-tool gateway and reject an explicit activation.

The standard build enables Code Mode and `documentation.enabled` by default. Without custom `entries`, the index discovers the application’s AI guide, readable MCP reference and English/French CyDoc manuals through `cy_tools_search({view:"documentation"})`. Paths are calculated from the application folder, encoded and preserved after moving it. The optional `kind:"ai"` filter selects agent guides. Formats include CyDoc, Markdown, HTML, PDF, OpenAPI and custom labels. Links alone do not download documents: `readable:true` identifies an authorized registered resource for `cy_resources_read`. File contents load only on first access, up to 16 MiB each. Supply `entries` and an optional `directory` for a custom index, or `enabled:false` to disable it. Explicit settings remain authoritative.

Codex app-server and compatible APIs receive dynamic tools. Other CLI adapters, including codex-exec, Claude Code and ACP, use their native MCP configuration. When application tools are selected, the application opens its local endpoint for these clients; configure that endpoint and the access profile's credentials in the CLI before sending. No alternate route is tried after an error.

Optional `CYMCP_ENABLE_INSIGHT=ON` tracing uses one application-owned shared CyInsightLib session. Set `SF_CYMCP_TRACE_FILE` to an output path with an existing parent directory. Scope names are static; arguments, scripts, links and results are excluded. Code Mode is built and enabled by default; tracing remains off unless selected at build time. Windows and Linux remain the application's native targets; Android support belongs to the portable SDK modules.

Pass `--automation-config=FILE.json` to the application or CLI. Start from `docs/assistant-config.example.json`. Each option is independent: `access_profile`, `compact`, `disk_spooling`, `notifications`, `performance`, `inline_bytes`, `chunk_bytes`, `memory_bytes`, `disk_bytes`, `retention_seconds` and `cache_seconds`. Private files use the Assistant folder above by default; `private_directory` overrides it.

Compact chat discovery exposes five tools: search, describe, call, resource read and native literal grep. Search for a command, load its full schema, then call it. Full MCP discovery remains available. `shaderixframe://project` is a bounded immutable JSON snapshot of the current sequence. UI edits refresh that snapshot within about half a second; automation edits refresh it immediately. Resource manifests and `firstUri`/`nextUri` chunks preserve full content during retention. References are private to the calling principal; expired ones fail without rerunning an action. Disk spooling is off by default; when enabled its default quota is 512 MiB. No ripgrep process or arbitrary file tree is enabled.

Registry/resource changes feed the SDK change journal when notifications are enabled. Subscription support depends on the negotiated transport; clients must retain TTL and explicit-refresh fallbacks. Discovery caching uses the configured TTL; mutations are never cached. Opt-in `performance` writes private asynchronous JSONL containing operation names, times, byte counts, cache status and result status. Messages, arguments, results, credentials and caller IDs are excluded.

**Context budget (KiB, 0 = off)** limits the projected history of API providers on the next connection. Full history stays in the application; system instructions, the active turn and complete tool exchanges stay together. No automatic summarizer is installed. Native CLI agents retain their own context management.

## Selected tools from other applications {#remote}

Configure `remote_servers` in the host-selected automation file, then choose **Connect allowed remote tools**. Each entry requires an `id` and explicit `allow_tools` names, plus either `url`/`token_env` for HTTP or `executable`/`arguments` for stdio. Empty allowlists expose nothing. The SDK follows tool pagination and preserves schemas. Selected tools appear as `remote.ID.NAME` in the shared registry and chat. Remote business errors remain errors; a successful HTTP exchange does not imply a successful action. Mutation permission applies to these tools as well. Remote credentials are obtained from the environment, not saved with chat history.

An explicit `allow_resources` URI list also adds `remote.ID.read_resource`. Only those resources and their returned chunk links can be read. Compatible peers use SDK subscriptions to invalidate cached discovery/resource reads before the TTL; other peers retain TTL and explicit reconnection/refresh. Mutations clear the remote read cache. The SDK schema profile is deliberately bounded: unsupported validation keywords such as `$ref`, `pattern` and `format` are rejected rather than treated as supported.


```image
{"src":"assets/assistant.png","alt":"ShaderixFrame with the native Assistant panel beside the composition and timeline.","caption":"Free access profile, live composition and native Assistant settings in alpha 0.15.0-alpha.2."}
```
