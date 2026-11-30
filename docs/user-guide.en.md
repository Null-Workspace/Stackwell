# Stackwell — User Guide

**Documentation version:** 0.2.x · **Prebuilt desktop platform:** Windows x64

Stackwell is an application host. It starts the desktop shell, loads plugins and provides a shared environment. Optional tools are installed separately.

## 1. Download and install

1. Open the [Stackwell Releases page](https://github.com/Null-Workspace/Stackwell/releases).
2. Download the Windows x64 archive for the release you want, for example `Stackwell-v0.2.0-windows-x64.zip`.
3. Optionally download the matching `.sha256` file and verify the archive.
4. Extract the ZIP completely into its own folder.
5. Launch `bin\\stackwell.exe`.

Do not run the executable from inside the ZIP or move it away from the `resources` and `plugins` folders.

### Package layout

```text
Stackwell/
├── bin/stackwell.exe
├── resources/config/config.json
├── plugins/README.txt
└── SHA256SUMS.txt
```

The application creates `logs` and `data` directories when needed. Optional plugins are not bundled with the host archive.

## 2. First launch

At startup Stackwell locates its installation directory, reads `resources/config/config.json`, validates the configuration, creates the plugin and data directories, initializes file logging and scans the plugin directory. The desktop window is then shown.

An empty plugin directory is valid. Stackwell is designed to work as a minimal host without optional modules.

## 3. Desktop interface

- **Overview** — a summary of host state and plugin counts.
- **Plugins** — discovered modules, metadata and load state.
- **Settings** — configuration and path information. Editing settings in the GUI is not available in 0.2.x.
- **Plugin tabs** — API v2/v3 plugins can register their own pages. API v3 can additionally provide page action buttons.

Plugin states:

| State | Meaning |
|---|---|
| `Discovered` | A candidate file was found. |
| `Loaded` | The library loaded and its descriptor/metadata passed validation. |
| `Initialized` | The plugin initialization callback returned success. |
| `Failed` | Loading, validation or initialization failed. |

## 4. Install or remove a plugin

Official SDK, examples and Diagnostics are maintained in [Stackwell Plugins](https://github.com/Null-Workspace/Stackwell-plugins).

1. Obtain a Windows x64 DLL from a source you trust.
2. Close Stackwell.
3. Copy the DLL directly into the configured `plugins` directory.
4. Launch Stackwell again.
5. Open Plugins and confirm that the state is `Initialized`.

No per-plugin folder or sidecar manifest is required. The host scans at startup, so a restart is required after adding or removing a module. To remove a plugin, close Stackwell and delete its DLL.

## 5. Diagnostics plugin

Diagnostics is a separate plugin, not part of the host archive. When installed, it registers a **System Diagnostics** page.

It reports Windows version/build and uptime, total CPU load, logical processor count, physical memory usage, process name/PID/CPU sample/working-set memory, and capacity/free space for supported fixed drives.

The process list supports sorting by Name, CPU, Memory and PID. Selecting a process exposes:
- **End task** — asks for confirmation and blocks known critical processes and Stackwell itself;
- **Open folder** — opens the executable location;
- **Properties** — opens executable file properties.

Windows may deny access to protected processes. Per-process CPU or memory values may temporarily be zero or unavailable. Startup-app management, services, GPU sensors and detailed per-resource graphs are not included.

## 6. Configuration

The configuration file is `resources/config/config.json`. Relative paths are resolved from the distribution root (the parent directory of `bin`), not from the current working directory.

| Key | Purpose |
|---|---|
| `application.name`, `application.version` | Host identity; neither may be empty. |
| `logging.level` | One of `trace`, `debug`, `info`, `warn`, `error`, `critical`, `off`. |
| `logging.file` | Log file path. |
| `logging.max_size_mb` | Rotating log size, 1–1024 MiB. |
| `logging.max_files` | Number of archived log files, 1–100. |
| `plugins.directory` | Plugin search directory. |
| `storage.directory` | Application data directory. |

Absolute paths are accepted. Close Stackwell and back up the JSON file before editing it. Invalid JSON or value types may prevent startup.

## 7. Logs and checksums

The default log is `logs/stackwell.log`. It includes timestamps, severity, logger name and host/plugin messages. Log files rotate automatically.

The package contains `SHA256SUMS.txt`; the release ZIP has a separate `.sha256` asset. SHA-256 verifies that a file matches a published digest. It does not prove that the publisher or code is trustworthy.

PowerShell example:

```powershell
Get-FileHash .\\Stackwell-v0.2.0-windows-x64.zip -Algorithm SHA256
```

Compare the resulting hash with the matching release checksum file.

## 8. Troubleshooting

**The application does not start**
- Extract the entire archive.
- Check that `bin/stackwell.exe` and `resources/config/config.json` exist.
- Check access to the configuration and working directories.
- Review the startup message and `logs/stackwell.log`, if created.

**No optional features appear**
- An empty plugin folder is expected for a host-only installation.
- Check the Plugins page and the configured plugin directory.

**A plugin is missing or Failed**
- Place the DLL directly in the plugin directory and restart.
- Check architecture, the `stackwell_plugin_query` export, API version and minimum host version.
- Read the plugin error and host log.
- Ensure the DLL's dependencies are available.

**A plugin initialized but has no tab**
- API v1 does not register pages.
- Pages require API v2 or v3 and must be registered during `initialize`.

**Diagnostics cannot end a process**
- The process may have exited.
- Windows may restrict access.
- Critical processes and Stackwell itself are intentionally protected.

## 9. Current limitations

The 0.2.x prebuilt desktop release targets Windows x64. Plugin installation is manual; there is no in-app catalog, updater or setup installer. Settings are informational, plugin UI is text-and-actions based, and native plugins are not sandboxed.
