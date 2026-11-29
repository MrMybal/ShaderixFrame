# Shared models with CyModelHub

ShaderixFrame's assistant normally selects provider model IDs from HTTP or CLI
catalogues. That path remains available. The CyModelHub browser adds selection
of shared local models; it does not treat a local file path as a cloud model ID.

Open **View > Assistant**, expand Assistant settings and click **CyModelHub**.
The catalogue loads on a worker. Search, refresh and page through the installed
models. Select a text GGUF, configure an installed `llama-server` under **Model
connection settings**, then choose **Use selected GGUF**. Its API model alias is
read from the launched engine before the existing chat controller connects.
Other formats can be browsed but are not loaded by the GGUF engine.

The C++ client discovers the service address, token and executable and starts the
service if needed. Leave the service executable field empty for normal discovery,
or configure it there / through `CYMODELHUB_SERVICE`. If unavailable, the browser
shows an error and a button to the [official setup](https://github.com/MrMybal/CyModelHub/releases/latest).
Opening that link requires an explicit click. Closing ShaderixFrame leaves the
Hub service running; only the llama-server child owned by ShaderixFrame is stopped.

Settings are stored inside the existing Assistant `automation.json`:

```json
{"modelhub": {
  "service_executable": "C:/optional/path/CyModelHubService.exe",
  "engine_executable": "C:/your/llama-server.exe",
  "engine_arguments": []
}}
```

Save model settings preserves the MCP profile, private directory and unknown
configuration fields. Engine arguments are a JSON string array, launched without
a shell. Connection, model, key, context and GPU-layer flags are owned by the SDK
launcher (default context 4096, CPU execution). Do not put those flags in this array.
No service token or engine credential is saved in these settings.

The browser uses `Client::list`. Before loading, `Client::check` requires the
selected exact ID, format `gguf`, type `model` and modality `text`. Only `ready`
is accepted, using `entry` or `path` exactly as returned. For an arbitrary
user-selected model no publisher size/hash contract is known, so integrity is
explicitly `none`; this is an identity/layout check, not a hash-verification claim.
Incomplete, invalid, absent and incompatible entries are refused. The engine
performs its own model loading validation. Shared weights are never copied into
the application's workspace, modified or removed.

The previous application had no model-download flow. Installation is still
performed in CyModelHub; install there and refresh the catalogue. ShaderixFrame
does not introduce a second installer or an automatic download. Catalogue,
resolution, checks and engine startup run outside rendering on one serialized
worker. Service requests are bounded; closing cancels engine startup and joins
the worker. Existing providers, chat history, business tools, MCP and SDK/CLI
commands remain available.

## Dependency and local checks

The MIT client is copied from the immutable local commit
`bda477b76f563fef6b02213fe630a87530399c9f` (0.1.2), not the uncommitted 0.1.3
service/application work in the neighbouring checkout. `tools/sync_cymodelhub.py`
imports only client sources and records SHA-256 fingerprints. No upstream files
are modified. Only `CyModelHub::Client` and its MIT platform helper are built.
The SDK Local launcher is used; its dependency downloader is not invoked.

```powershell
python tools/sync_cymodelhub.py --check
cmake -S . -B build/Release -DSF_MODELHUB_TEST_SERVICE=PATH_TO/CyModelHubService.exe
cmake --build build/Release --parallel 4
$env:SF_FORCE_WARP = '1'
ctest --test-dir build/Release --output-on-failure
```

The optional integration test uses a real service executable with a temporary
profile and redirects all known model stores/home directories to test data. It
registers a synthetic metadata-only GGUF, checks catalogue/resolution, absence
and unavailability, then exercises direct shared-entry loading and chat with a
protocol fixture. It also drives the real GUI. The application leaves the private
service running; only test teardown shuts down that private service. No personal
models or production service are inspected or stopped. Actual inference with
real weights and a real llama-server remains a separate manual validation.
