# Stackwell — Developer Guide

**Version:** 0.2.x · **Language:** C++20 · **Prebuilt desktop target:** Windows x64

This guide covers building the host, navigating the source tree and the plugin development workflow. The binary plugin contract is documented separately in the [Plugin API Reference](plugin-api.en.md).

## 1. Architecture

Stackwell has three main parts:

- **Core** — application startup/shutdown, configuration and logging.
- **Plugin runtime** — native library discovery, ABI descriptor validation, lifecycle callbacks and registered page storage.
- **Desktop** — native Windows UI built with Win32, Direct2D and DirectWrite.

Optional system tools are not bundled into the host. SDK, examples and community plugins are maintained in [Null-Workspace/Stackwell-plugins](https://github.com/Null-Workspace/Stackwell-plugins).

## 2. Repository map

| Path | Purpose |
|---|---|
| `app/desktop_main.cpp` | Windows GUI entry point (`wWinMain`). |
| `include/stackwell/core/` | Core and configuration declarations. |
| `src/core/` | Startup, configuration and logger implementation. |
| `include/stackwell/plugin/` | Public Plugin API and PluginManager declarations. |
| `src/plugin/` | Native library loading, ABI validation and lifecycle. |
| `include/stackwell/ui/suf/`, `src/ui/suf/` | Native desktop shell. |
| `resources/config/` | Default configuration. |
| `resources/stackwell.ico` | Application icon. |
| `cmake/` | Compiler warning configuration. |
| `docs/` | User and developer documentation. |

## 3. Requirements

To reproduce the current Windows x64 build:

- Windows 10/11 x64;
- Visual Studio 2026 with **Desktop development with C++** workload;
- CMake 3.25 or newer;
- Git;
- vcpkg;
- `VCPKG_ROOT` environment variable pointing to the vcpkg directory.

vcpkg dependencies:
- `spdlog` for file logging;
- `nlohmann-json` for JSON configuration.

The project uses C++20. The desktop UI uses Windows SDK Win32, Direct2D and DirectWrite APIs.

## 4. Clone and build

```powershell
git clone https://github.com/Null-Workspace/Stackwell.git
cd Stackwell
```

Install vcpkg and set `VCPKG_ROOT`. Configure the Visual Studio 2026 x64 preset:

```powershell
cmake --preset "Visual Studio Community 2026 Release - amd64"
```

Build Release:

```powershell
cmake --build "out/build/Visual Studio Community 2026 Release - amd64" --config Release --parallel
```

Build Debug:

```powershell
cmake --build --preset "Visual Studio Community 2026 Release - amd64-debug" --parallel
```

The word `Release` in the configure preset name is only part of its name. The build configuration is selected by the build command: the first command builds Release, while the preset ending in `-debug` builds Debug.

### Output

```text
out/build/Visual Studio Community 2026 Release - amd64/
└── dist/
    ├── bin/stackwell.exe
    ├── resources/config/config.json
    └── plugins/
```

The Windows `stackwell` target is a GUI application. A separate console executable is not included in the current Windows distribution.

## 5. Run from the build tree

Launch `dist/bin/stackwell.exe`. The host derives the distribution root as the directory two levels above the executable, then loads:

- `resources/config/config.json`;
- the plugin directory from `plugins.directory`;
- the data directory from `storage.directory`;
- the log file from `logging.file`.

Relative paths are resolved from the distribution root, not the process working directory.

## 6. Application lifecycle

Initialization determines the distribution root, loads and validates JSON, creates plugin/data directories, initializes the rotating file logger and scans the plugin directory. Candidate libraries are loaded, their ABI descriptors are validated and their initialization callbacks are invoked.

During shutdown, successfully initialized plugins receive their shutdown callback before the logger stops. Plugin scanning occurs at startup; hot reload is not available.

## 7. Configuration and logging

See the [user guide](user-guide.en.md#6-configuration) for the configuration keys. Validation includes:
- non-empty application name and version;
- supported log level;
- `max_size_mb` from 1 to 1024;
- `max_files` from 1 to 100;
- configuration sections must be JSON objects.

The logger uses spdlog's rotating file sink. Defaults are `logs/stackwell.log`, 5 MiB per file and 3 archived files. File logging is the primary diagnostic channel because the Windows GUI application does not open a console.

## 8. Plugin development

The public SDK and examples live in [Stackwell Plugins](https://github.com/Null-Workspace/Stackwell-plugins). The repository contains the SDK header, a minimal example, Diagnostics, CMake build configuration, catalog metadata and submission policy.

Start with the [Plugin API Reference](plugin-api.en.md), then review the [minimal example](https://github.com/Null-Workspace/Stackwell-plugins/tree/main/examples/minimal) and the [plugin development guide](https://github.com/Null-Workspace/Stackwell-plugins/blob/main/docs/plugin-development.md).

## 9. Build a plugin

From the Stackwell Plugins repository:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
```

The plugin libraries are written to `build/dist/plugins`. Copy the finished DLL into the host distribution's `dist/plugins` directory.

Build for the same architecture as the host. Do not place source files, object files or ZIP archives in the runtime plugin directory.

## 10. Release verification checklist

Before publishing a host or plugin release:

- build Release;
- test a clean launch with an empty plugin directory;
- test a minimal API v1 plugin;
- test API v2/v3 page registration;
- test invalid and incompatible modules;
- verify shutdown and log output;
- inspect the package layout and SHA-256 manifest;
- ensure documentation does not promise unavailable features.

## 11. Compatibility and security

The host accepts Plugin API v1, v2 and v3. API v1 provides lifecycle/logging, API v2 adds page registration and API v3 adds page actions. See the [Plugin API Reference](plugin-api.en.md) for structure-size and ABI rules.

Plugins are native in-process code. They are not isolated and run with the host process permissions. ABI validation, minimum host version checks and SHA-256 do not sandbox code or prove that a third-party plugin is safe.

## 12. Publishing a release

The `.github/workflows/release.yml` workflow builds Windows x64 on pushes to `main` and on pushes of `v*` tags. For a tag, it creates the distribution ZIP, a SHA-256 file and a GitHub Release.

1. Update the project version and documentation consistently.
2. Ensure CI for the commit succeeds.
3. Create a version tag such as `vX.Y.Z` on the intended commit.
4. Verify the tagged workflow.
5. Confirm the ZIP and checksum are attached to the GitHub Release.

A push to main or a successful branch artifact is not itself a published release. Release assets are created by the tagged workflow.
