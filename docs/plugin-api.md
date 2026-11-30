# Stackwell Plugin API — справочник

**Текущая версия ABI:** 3 · **Совместимость хоста 0.2.x:** API v1, v2 и v3

Канонический заголовок ABI в основном репозитории: `include/stackwell/plugin/plugin_api.h`. Публичная копия SDK находится в [Stackwell Plugins](https://github.com/Null-Workspace/Stackwell-plugins/tree/main/sdk/include/stackwell).

## 1. Модель плагина

Плагин — нативная динамическая библиотека с одним обязательным экспортом:

```cpp
const StackwellPluginDescriptor*
STACKWELL_PLUGIN_CALL stackwell_plugin_query(void);
```

На Windows хост ищет DLL-файлы в верхнем уровне настроенного каталога `plugins` и загружает экспорт `stackwell_plugin_query`. Подкаталоги рекурсивно не сканируются.

Текущий официальный desktop-релиз — Windows x64. DLL должна совпадать с архитектурой процесса хоста.

## 2. Версии API

| API | Возможности |
|---|---|
| v1 | Дескриптор, initialize/shutdown, host logging. |
| v2 | Всё из v1 + регистрация страниц через `register_page`. |
| v3 | Всё из v2 + действия страниц и callback `on_action`. |

Хост 0.2.x принимает версии 1, 2 и 3. Не указывайте более новую версию API, пока хост явно её не поддерживает.

## 3. Структуры ABI

### StackwellPluginDescriptor

Обязательные поля:
- `struct_size` — размер структуры, собранной плагином;
- `api_version` — версия Plugin API;
- `name` и `version`;
- `initialize` и `shutdown`.

Дополнительные поля, добавленные после первоначального ABI:
- `author`;
- `description`;
- `min_host_version`.

Хост проверяет `struct_size` до чтения дополнительных полей. Сохраняйте старые поля и их порядок: ABI расширяется добавлением полей в конец, а не перестановкой существующих.

### StackwellHostApi

Хост передаёт структуру в `initialize`:
- `api_version` и `struct_size`;
- `log_info` и `log_error`;
- начиная с API v2 — `host_context` и `register_page`.

Перед чтением любого необязательного поля проверяйте `host->struct_size`. Не предполагайте, что структура имеет размер последней версии.

### StackwellPluginPage

API v2 добавляет:
- `struct_size`;
- стабильный `id`;
- отображаемый `title`;
- callback `get_content`.

API v3 дополняет страницу:
- массивом `StackwellPluginPageAction` (`id` + `label`);
- `action_count`;
- callback `on_action`.

Страница регистрируется через `register_page(host_context, page)` во время `initialize`. Регистрация после завершения initialize не поддерживается.

## 4. Минимальный каркас

Используйте SDK header из Stackwell Plugins и официальный [minimal example](https://github.com/Null-Workspace/Stackwell-plugins/tree/main/examples/minimal). Упрощённая форма плагина:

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

Сборочная единица должна быть собрана с `STACKWELL_PLUGIN_BUILD`, чтобы SDK объявил экспортируемую функцию. Не копируйте каркас вслепую: сверяйте calling convention, поля и compile definitions с текущим SDK и примером.

## 5. Регистрация страницы

API v2/v3 плагины могут зарегистрировать страницу во время initialize. Упрощённый пример:

```cpp
static const char* STACKWELL_PLUGIN_CALL get_page_content()
{
    // Return UTF-8 text owned by the plugin.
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

Память строки, возвращаемой `get_content`, принадлежит плагину. Указатель должен оставаться действительным, пока хост читает содержимое; используйте статическую или долговременно хранимую строку. Содержимое — UTF-8 текст с переводами строк, а не HTML или произвольная разметка.

Текущие ограничения проверки хоста:
- ID страницы: непустая строка, максимум 96 байт;
- заголовок страницы: непустая строка, максимум 128 байт;
- ID страницы должен быть уникальным среди зарегистрированных страниц;
- регистрация разрешена только во время initialize.

## 6. Действия страницы — API v3

Плагин может объявить массив кнопок и callback. Хост передаёт callback строковый ID выбранного действия.

Ограничения текущей реализации:
- не более 16 действий на страницу;
- ID действия: непустая строка, до 48 байт;
- подпись: непустая строка, до 64 байт;
- callback `on_action` должен быть доступен, пока плагин загружен.

Не выполняйте длительную блокирующую работу внутри callback интерфейса. Проверяйте ID действия и аргументы на стороне плагина.

## 7. Метаданные и ограничения

| Поле | Ограничение текущего хоста |
|---|---:|
| Имя плагина | 1–128 байт |
| Версия плагина | 1–64 байта |
| Автор | до 128 байт |
| Описание | до 512 байт |
| Минимальная версия хоста | до 64 байт |
| ID страницы | 1–96 байт |
| Заголовок страницы | 1–128 байт |
| Действия на страницу | до 16 |

Имя плагина допускает ASCII-буквы, цифры, точку, дефис и подчёркивание. Имена плагинов сравниваются без учёта регистра. Версия плагина — непустая печатная строка без пробелов.

`min_host_version` должен быть в формате `major.minor.patch`, например `0.2.0`. Хост сравнивает три числовых компонента и отклоняет плагин, если текущая версия ниже минимальной.

## 8. Жизненный цикл и ошибки

1. Хост находит библиотеку и загружает её.
2. Ищет `stackwell_plugin_query`.
3. Получает дескриптор и проверяет размер, API version, обязательные поля и метаданные.
4. Проверяет `min_host_version`, если поле задано.
5. Создаёт Host API и вызывает `initialize`.
6. Возврат `0` означает успех. Любое ненулевое значение означает ошибку.
7. При штатном завершении вызывает `shutdown` у успешно инициализированных плагинов.

Плагины должны быть устойчивы к отказу: не предполагайте, что другие плагины загружены, и проверяйте все переданные указатели.

## 9. Правила ABI

- Экспортируйте C-функцию с именем `stackwell_plugin_query`.
- Используйте `STACKWELL_PLUGIN_CALL` во всех callback-функциях ABI.
- Сохраняйте порядок и типы существующих полей структур.
- Расширяйте структуры только добавлением полей в конец.
- Проверяйте `struct_size` перед доступом к новым полям.
- Не передавайте STL-типы, C++ исключения или владение памятью CRT через ABI.
- Не выбрасывайте исключения через границу плагин/хост.
- Строки метаданных и callback-указатели должны оставаться валидными всё время использования.
- Не сохраняйте указатели Host API для использования после shutdown.
- Соблюдайте архитектуру и соглашение о вызовах целевой платформы.

## 10. Загрузка и безопасность

Хост сканирует только непосредственные файлы в папке плагинов: `.dll` на Windows, `.so` на Linux и `.dylib` на macOS в коде загрузчика. Официальный готовый desktop-пакет в настоящее время Windows x64.

Плагины исполняются внутри процесса Stackwell с правами пользователя. Они не sandboxed. Проверка ABI защищает от части несовместимых структур, но не делает недоверенный код безопасным.

## 11. Сборка и распространение

Соберите плагин в отдельном репозитории Stackwell Plugins. Готовая Windows-библиотека — один DLL-файл. Не помещайте исходники и build-папки в дистрибутив пользователя.

Для публикации в community catalog см. [submission policy](https://github.com/Null-Workspace/Stackwell-plugins/blob/main/policies/submission.md). Каталог требует публичный исходный репозиторий, лицензию, версионированный релиз, описание требуемых разрешений, Plugin API/минимальную версию хоста и SHA-256 для бинарных файлов.
