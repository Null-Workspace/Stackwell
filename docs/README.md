# Stackwell Documentation

Документация Stackwell / Stackwell documentation.

## Guides

| Document | Description |
|---|---|
| [User guide](user-guide.md) | Установка Windows x64 release, первый запуск, интерфейс, плагины и устранение проблем. |
| [Developer guide](developer-guide.md) | Сборка исходников, структура проекта, Plugin API v3 и создание DLL-плагинов. |
| [Release 0.2.0](releases/0.2.0.md) | Новые возможности, изменения и ограничения версии 0.2.0. |
| [Release 0.1.0](releases/0.1.0.md) | Заметки о первой опубликованной версии. |

## Project status / Состояние проекта

Stackwell 0.2.x is an extensible Windows host foundation, not a feature-complete administration suite.

Implemented:
- C++20 host core, configuration and rotating logging.
- Native plugin discovery and lifecycle with compatibility for Plugin API v1, v2 and v3.
- Plugin-registered desktop pages, separate plugin tabs and page actions (API v3).
- Windows desktop shell with Overview, Plugins and Settings pages.
- Windows x64 release packaging with SHA-256 manifests.

Not implemented:
- In-app plugin catalog browsing, downloading, installation or removal.
- Arbitrary plugin UI widgets, inter-plugin messaging or plugin sandboxing.
- A graphical settings editor or a standalone setup installer.
- Prebuilt Linux or macOS desktop applications.

Plugins are discovered at startup. Adding or removing a plugin file requires restarting Stackwell. The Settings page currently displays configuration information; it does not edit the configuration.

## Язык / Language

The guides use Russian and English terminology. User-facing and developer documentation will continue to expand in both languages.
