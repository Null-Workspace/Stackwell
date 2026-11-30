# Stackwell — руководство разработчика

**Версия:** 0.2.x · **Язык:** C++20 · **Основная desktop-платформа:** Windows x64

Это руководство описывает сборку хоста, структуру исходников и рабочий процесс разработки. Контракт бинарного интерфейса плагинов вынесен в отдельный [Plugin API Reference](plugin-api.md).

## 1. Архитектура

Stackwell разделён на три основных слоя:

- **Core** — жизненный цикл приложения, загрузка конфигурации и журналирование.
- **Plugin runtime** — поиск нативных библиотек, проверка экспортируемого ABI-дескриптора, вызов initialize/shutdown и хранение зарегистрированных страниц.
- **Desktop** — Windows GUI на Win32, Direct2D и DirectWrite.

Хост намеренно не содержит необязательные системные инструменты. Плагины разрабатываются и публикуются отдельно в [Null-Workspace/Stackwell-plugins](https://github.com/Null-Workspace/Stackwell-plugins).

## 2. Структура репозитория

| Путь | Назначение |
|---|---|
| `app/desktop_main.cpp` | Точка входа Windows GUI (`wWinMain`). |
| `include/stackwell/core/` | Публичные объявления Core и конфигурации. |
| `src/core/` | Реализация запуска, конфигурации и логгера. |
| `include/stackwell/plugin/` | Публичный Plugin API и PluginManager. |
| `src/plugin/` | Загрузка DLL, ABI-валидация и жизненный цикл. |
| `include/stackwell/ui/suf/`, `src/ui/suf/` | Native desktop shell. |
| `resources/config/` | Конфигурация по умолчанию. |
| `resources/stackwell.ico` | Иконка приложения. |
| `cmake/` | Настройки предупреждений компилятора. |
| `docs/` | Пользовательская и техническая документация. |

## 3. Требования

Для воспроизведения текущей Windows x64 сборки:

- Windows 10/11 x64;
- Visual Studio 2026 с workload **Desktop development with C++**;
- CMake 3.25 или новее;
- Git;
- vcpkg;
- переменная окружения `VCPKG_ROOT`, указывающая на каталог vcpkg.

Используемые библиотеки из vcpkg manifest:
- `spdlog` — файловое журналирование;
- `nlohmann-json` — чтение JSON-конфигурации.

C++ standard: C++20. Для GUI используются системные Win32, Direct2D и DirectWrite API Windows SDK.

## 4. Получить исходники и собрать

Клонируйте репозиторий и перейдите в каталог проекта:

```powershell
git clone https://github.com/Null-Workspace/Stackwell.git
cd Stackwell
```

Установите vcpkg и задайте `VCPKG_ROOT`. Затем выполните конфигурацию preset для Visual Studio 2026 x64:

```powershell
cmake --preset "Visual Studio Community 2026 Release - amd64"
```

Собрать Release:

```powershell
cmake --build "out/build/Visual Studio Community 2026 Release - amd64" --config Release --parallel
```

Собрать Debug:

```powershell
cmake --build --preset "Visual Studio Community 2026 Release - amd64-debug" --parallel
```

Обрати внимание: слово `Release` в имени configure preset — часть его названия. Фактическая конфигурация выбирается build-командой: первая команда выше собирает Release, preset с суффиксом `-debug` — Debug.

### Результат

```text
out/build/Visual Studio Community 2026 Release - amd64/
└── dist/
    ├── bin/
    │   └── stackwell.exe
    ├── resources/
    │   └── config/
    │       └── config.json
    └── plugins/
```

Windows target `stackwell` — графическое приложение. Отдельная консольная версия в текущий Windows distribution не входит.

## 5. Запуск из build tree

Запускайте `dist/bin/stackwell.exe`. Хост вычисляет корень дистрибутива как каталог на два уровня выше EXE, затем читает:

- `resources/config/config.json`;
- каталог плагинов из `plugins.directory`;
- каталог данных из `storage.directory`;
- файл журнала из `logging.file`.

Относительные пути конфигурации разрешаются относительно корня дистрибутива, а не текущего каталога процесса.

## 6. Жизненный цикл приложения

При инициализации хост:
1. определяет корневой каталог по пути EXE;
2. загружает и валидирует JSON;
3. создаёт каталоги плагинов и данных;
4. инициализирует rotating file logger;
5. сканирует каталог плагинов;
6. загружает кандидатов, проверяет ABI и вызывает initialize.

При завершении вызывается shutdown для успешно инициализированных плагинов, после чего останавливается логгер. Не рассчитывайте на hot reload: сканирование плагинов выполняется при старте.

## 7. Конфигурация и логирование

Схема конфигурации описана в [руководстве пользователя](user-guide.md#6-конфигурация). Важные ограничения валидации:
- имя и версия приложения не могут быть пустыми;
- уровень логирования должен быть одним из поддерживаемых значений;
- `max_size_mb`: 1–1024;
- `max_files`: 1–100;
- каждый раздел конфигурации должен быть JSON object.

Логгер использует spdlog rotating file sink. По умолчанию — `logs/stackwell.log`, 5 MiB на файл и 3 архивных файла. Вывод в stdout не используется как основной пользовательский канал, поскольку Windows GUI-приложение не открывает консоль.

## 8. Разработка плагинов

SDK и примеры находятся в отдельном публичном репозитории:

[https://github.com/Null-Workspace/Stackwell-plugins](https://github.com/Null-Workspace/Stackwell-plugins)

Там доступны:
- SDK header `sdk/include/stackwell/plugin_api.h`;
- минимальный пример `examples/minimal`;
- Diagnostics plugin;
- CMake-конфигурация для сборки DLL;
- каталог и правила публикации плагинов.

Начни с [Plugin API Reference](plugin-api.md), затем изучи [официальный пример](https://github.com/Null-Workspace/Stackwell-plugins/tree/main/examples/minimal) и [руководство разработки плагинов](https://github.com/Null-Workspace/Stackwell-plugins/blob/main/docs/plugin-development.md).

## 9. Сборка плагинов

В репозитории Stackwell Plugins:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
```

Собранные библиотеки размещаются в `build/dist/plugins`. Для установки в локальный дистрибутив Stackwell скопируйте готовую DLL в `dist/plugins` хоста.

Плагин должен быть собран для той же архитектуры, что и хост. Не кладите исходники, промежуточные объектные файлы или ZIP в runtime-папку.

## 10. Проверка перед выпуском

Перед публикацией новой версии хоста или плагина:

- соберите конфигурацию Release;
- проверьте чистый запуск с пустой папкой plugins;
- проверьте загрузку минимального API v1 плагина;
- проверьте регистрацию страницы API v2/v3;
- проверьте обработку невалидного или несовместимого модуля;
- проверьте shutdown и отсутствие ошибок в журнале;
- проверьте package layout и SHA-256 manifest;
- убедитесь, что документация не обещает функций, отсутствующих в текущей сборке.

## 11. Совместимость и безопасность

Хост принимает Plugin API v1, v2 и v3. API v1 предоставляет lifecycle/logging; API v2 добавляет регистрацию страниц; API v3 добавляет действия страниц. Подробности и правила расширения структур — в [Plugin API Reference](plugin-api.md).

Плагины — нативный код внутри процесса Stackwell. Они не изолированы и получают права процесса. ABI-валидация, минимальная версия хоста и SHA-256 не являются песочницей и не доказывают безопасность стороннего кода.

## 12. Публикация релиза

Workflow `.github/workflows/release.yml` собирает Windows x64 при push в `main` и при push тега `v*`. Для тега workflow создаёт ZIP дистрибутива, файл SHA-256 и GitHub Release.

Для выпуска:
1. обнови версию проекта и документацию согласованно;
2. убедись, что CI для commit завершился успешно;
3. создай версионный тег вида `vX.Y.Z` на нужном commit;
4. проверь tagged workflow;
5. проверь наличие ZIP и checksum в GitHub Release.

Не считай push в main или успешный branch artifact опубликованным релизом: релизные assets создаются tagged workflow.
