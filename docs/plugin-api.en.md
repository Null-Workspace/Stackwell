# Stackwell Plugin API Reference

**Current ABI:** 3 · **Host 0.2.x compatibility:** API v1, v2 and v3

The canonical ABI header in the host repository is `include/stackwell/plugin/plugin_api.h`. The public SDK copy is maintained in [Stackwell Plugins](https://github.com/Null-Workspace/Stackwell-plugins/tree/main/sdk/include/stackwell).

## 1. Plugin model

A plugin is a native dynamic library with one required export:

```cpp
const StackwellPluginDescriptor*
STACKWELL_PLUGIN_CALL stackwell_plugin_query(void);
```

On Windows the host scans the top level of the configured plugin directory for DLL files and looks up `stackwell_plugin_query`. It does not recursively scan subdirectories.

The current official desktop release targets Windows x64. A plugin DLL must match the host process architecture.

## 2. API versions

| API | Capabilities |
|---|---|
| v1 | Descriptor, initialize/shutdown and host logging. |
| v2 | v1 plus page registration through `register_page`. |
| v3 | v2 plus page actions and the `on_action` callback. |

Host 0.2.x accepts API versions 1, 2 and 3. Do not advertise a newer API version until the host explicitly supports it.

## 3. ABI structures

### StackwellPluginDescriptor

Required fields:
- `struct_size`;
- `api_version`;
- `name` and `version`;
- `initialize` and `shutdown`.

Optional metadata appended after the original ABI:
- `author`;
- `description`;
- `min_host_version`.

The host checks `struct_size` before reading optional fields. Preserve existing field order and types. ABI structures are extended by appending fields, not by rearranging existing ones.

### StackwellHostApi

The host passes this structure to `initialize`:
- `api_version` and `struct_size`;
- `log_info` and `log_error`;
- from API v2 onward, `host_context` and `register_page`.

Check `host->struct_size` before accessing optional members. Never assume that the host provides the latest structure size.

### StackwellPluginPage

API v2 adds `struct_size`, stable `id`, display `title` and `get_content` callback.

API v3 appends an array of `StackwellPluginPageAction` entries (`id` and `label`), `action_count` and `on_action`.

A page must be registered with `register_page(host_context, page)` during `initialize`. Registration after initialization is not supported.

## 4. Minimal plugin skeleton

Use the SDK header from Stackwell Plugins and the official [minimal example](https://github.com/Null-Workspace/Stackwell-plugins/tree/main/examples/minimal). Simplified shape:

```cpp
#include <stackwell/plugin_api.h>

namespace {
int STACKWELL_PLUGIN_CALL initialize(const StackwellHostApi* host)
{
    if (!host || !host->log_info)
        return 1;

    host->log_info("Example plugin initialized");
    return 0;
}

void STACKWELL_PLUGIN_CALL shutdown()
{
}

const StackwellPluginDescriptor descriptor{
    sizeof(StackwellPluginDescriptor),
    STACKWELL_PLUGIN_API_VERSION,
    "example",
    "1.0.0",
    initialize,
    shutdown,
    "Example Author",
    "A minimal Stackwell plugin",
    "0.2.0"
};
}

const StackwellPluginDescriptor*
STACKWELL_PLUGIN_CALL stackwell_plugin_query(void)
{
    return &descriptor;
}
```

Compile the plugin with `STACKWELL_PLUGIN_BUILD` so the SDK declares the export. Do not copy this skeleton without checking calling conventions, fields and compile definitions against the current SDK and example.

## 5. Registering a page

API v2/v3 plugins can register a page during initialization:

```cpp
static const char* STACKWELL_PLUGIN_CALL get_page_content()
{
    return "Hello from my plugin.\\nStatus: ready";
}

static const StackwellPluginPage page{
    sizeof(StackwellPluginPage),
    "overview",
    "My Plugin",
    get_page_content,
    nullptr,
    0,
    nullptr
};

// During initialize():
if (host->api_version >= 2 &&
    host->struct_size >= sizeof(StackwellHostApi) &&
    host->register_page &&
    host->register_page(host->host_context, &page) != 0)
{
    return 1;
}
```

The returned content pointer is owned by the plugin and must remain valid while the host reads it. A static or persistent string is recommended. Content is UTF-8, newline-separated text, not HTML or arbitrary markup.

Current host validation limits:
- page ID: non-empty, up to 96 bytes;
- page title: non-empty, up to 128 bytes;
- page IDs must be unique;
- registration is only accepted during initialization.

## 6. Page actions — API v3

A plugin may declare an array of actions and an action callback. The host forwards the selected action ID as a string.

Current limits:
- up to 16 actions per page;
- action ID: non-empty, up to 48 bytes;
- label: non-empty, up to 64 bytes;
- the `on_action` callback must remain valid while the plugin is loaded.

Avoid long blocking work in UI callbacks. Validate action IDs and all plugin-side inputs.

## 7. Metadata limits

| Field | Current host limit |
|---|---:|
| Plugin name | 1–128 bytes |
| Plugin version | 1–64 bytes |
| Author | up to 128 bytes |
| Description | up to 512 bytes |
| Minimum host version | up to 64 bytes |
| Page ID | 1–96 bytes |
| Page title | 1–128 bytes |
| Actions per page | up to 16 |

Plugin names allow ASCII letters, digits, dot, hyphen and underscore. Names are compared case-insensitively. Plugin version is a non-empty printable string without whitespace.

`min_host_version` must use `major.minor.patch`, for example `0.2.0`. The host compares the three numeric components and rejects a plugin when the current host version is lower.

## 8. Lifecycle and failures

1. The host discovers and loads the library.
2. It looks up `stackwell_plugin_query`.
3. It validates descriptor size, API version, required fields and metadata.
4. It checks `min_host_version`, when provided.
5. It builds the Host API and calls `initialize`.
6. Return value `0` means success; any non-zero value means initialization failure.
7. On normal shutdown, successfully initialized plugins receive `shutdown`.

Plugins should fail gracefully. Do not assume that other plugins are present, and validate every pointer passed to your code.

## 9. ABI rules

- Export a C function named `stackwell_plugin_query`.
- Use `STACKWELL_PLUGIN_CALL` for ABI callbacks.
- Preserve the order and types of existing structure fields.
- Extend ABI structures by appending fields only.
- Check `struct_size` before accessing newly added fields.
- Do not pass STL types, C++ exceptions or CRT-dependent memory ownership across the ABI.
- Never throw an exception across the plugin/host boundary.
- Keep metadata strings and callback pointers valid for as long as they are used.
- Do not retain Host API pointers for use after shutdown.
- Match the target architecture and calling convention.

## 10. Loading and security

The loader scans immediate files in the plugin directory: `.dll` on Windows, `.so` on Linux and `.dylib` on macOS. The current official prebuilt desktop package is Windows x64.

Plugins execute inside the Stackwell process with the user's permissions. They are not sandboxed. ABI validation catches some compatibility problems; it does not make untrusted native code safe.

## 11. Build and distribution

Build plugins in the separate Stackwell Plugins repository. A finished Windows plugin is one DLL file. Do not put source trees or build directories in the user's runtime plugin directory.

For community catalog submissions, see the [submission policy](https://github.com/Null-Workspace/Stackwell-plugins/blob/main/policies/submission.md). The catalog requires a public source repository, a license, a versioned release, a description of required permissions, Plugin API/minimum host version information and SHA-256 for binaries.
