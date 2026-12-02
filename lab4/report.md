# 1. ТЕОРЕТИЧНІ ВІДОМОСТІ



Системний реєстр Windows (Windows Registry) — це централізована ієрархічна база даних параметрів конфігурації операційної системи, апаратного забезпечення, профілів користувачів і встановлених програм. Реєстр замінює розрізнені INI-файли та забезпечує єдиний програмний інтерфейс доступу через WinAPI (`advapi32.dll`).



## 1.1. Логічна структура реєстру



Ієрархія реєстру складається з чотирьох рівнів:



1. **Вулик (Hive)** — логічний блок ключів, підключів і значень, що зберігається на диску у вигляді окремого файлу (наприклад, `SYSTEM`, `SOFTWARE`, `SAM`, `SECURITY`, `NTUSER.DAT`).

2. **Ключ (Key)** — контейнер у дереві реєстру, аналогічний каталогу у файловій системі. Кореневі ключі називаються визначеними дескрипторами (`HKEY_*`).

3. **Підключ (Subkey)** — вкладений ключ усередині іншого ключа.

4. **Значення / Параметр (Value)** — іменований елемент даних у ключі, що складається з імені, типу даних і безпосередньо даних. Кожен ключ також може мати безіменне значення за замовчуванням (`(Default)` або `@` у `.reg`-файлах).



## 1.2. Основні кореневі гілки реєстру



- `HKEY_LOCAL_MACHINE` (`HKLM`) — глобальні налаштування обладнання, драйверів, операційної системи та програм, спільні для всіх користувачів комп'ютера.

- `HKEY_CURRENT_USER` (`HKCU`) — налаштування поточного активного користувача (проєкція відповідного розділу з `HKEY_USERS\<SID>`).

- `HKEY_CLASSES_ROOT` (`HKCR`) — асоціації розширень файлів із програмами, типи MIME, дані COM/OLE-об'єктів (об'єднане подання `HKLM\Software\Classes` та `HKCU\Software\Classes`).

- `HKEY_USERS` (`HKU`) — профілі всіх завантажених користувачів системи (ідентифікуються за SID) та профіль `.DEFAULT`.

- `HKEY_CURRENT_CONFIG` (`HKCC`) — відомості про поточний апаратний профіль (посилання на `HKLM\SYSTEM\CurrentControlSet\Hardware Profiles\Current`).



## 1.3. Типи значень у реєстрі



- `REG_SZ` — нуль-термінований рядок фіксованої форми (текстові параметри, шляхи до файлів).

- `REG_EXPAND_SZ` — нуль-термінований рядок, що містить змінні середовища (наприклад, `%SystemRoot%`, `%ProgramFiles%`).

- `REG_DWORD` — 32-бітне беззнакове ціле число (прапори, лічильники, булеві перемикачі `0`/`1`).

- `REG_QWORD` — 64-бітне беззнакове ціле число.

- `REG_BINARY` — довільні двійкові дані у вигляді масиву байтів.

- `REG_MULTI_SZ` — масив нуль-термінованих рядків, що завершується подвійним нульовим символом.



## 1.4. Інструмент RegEdit і `.reg`-файли



Стандартний редактор реєстру `regedit.exe` дозволяє переглядати дерево ключів, виконувати пошук за іменами ключів, параметрів і значень (`Ctrl+F`), створювати та видаляти ключі й параметри, редагувати їхні дані, а також експортувати вибрані гілки у текстові файли з розширенням `.reg` або імпортувати їх назад (через інтерфейс RegEdit або консольну утиліту `reg import` / `reg export`).



# 2. СТРУКТУРА РЕЄСТРУ: АВТОЗАВАНТАЖЕННЯ ТА ПЛАНУВАЛЬНИК ЗАДАЧ



## 2.1. Розділи автозавантаження (Startup)



Операційна система Windows автоматично запускає програми, зареєстровані у відповідних ключах реєстру:



- `HKEY_LOCAL_MACHINE\Software\Microsoft\Windows\CurrentVersion\Run` — програми, що запускаються при кожному вході в систему для всіх користувачів.

- `HKEY_LOCAL_MACHINE\Software\Microsoft\Windows\CurrentVersion\RunOnce` — програми одноразового запуску для всіх користувачів (запис видаляється після виконання).

- `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run` — програми автозапуску для поточного користувача.

- `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\RunOnce` — одноразовий автозапуск для поточного користувача.

- `HKEY_LOCAL_MACHINE\Software\Microsoft\Windows\CurrentVersion\RunServices` — історичний ключ автозапуску служб.



## 2.2. Розділи планувальника задач (TaskCache)



Метадані зареєстрованих завдань планувальника Windows (Task Scheduler) зберігаються безпосередньо в реєстрі без звернення до COM API:



- `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Schedule\TaskCache\Tasks` — завдання для всіх користувачів (підключі ідентифікуються за GUID `{...}` і містять параметри `Path`, `Author`, `Description`, `Actions`, `Triggers` тощо).

- `HKEY_USERS\<SID>\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Schedule\TaskCache\Tasks` — завдання, прив'язані до конкретного облікового запису користувача за його SID.



# 3. ПРИЗНАЧЕННЯ І СТРУКТУРА ПРОГРАМИ



Утиліта `RegistryTool` (C++ / WinAPI) призначена для безпечної програмної роботи із системним реєстром Windows. За замовчуванням програма працює в режимі лише для читання (`readOnly = true`), а запис у реєстр виконується лише за явним зазначенням прапора командного рядка `--set-autostart`.



Програма підтримує такі режими роботи:



- `--enumerate` — перелік усіх записів автозавантаження з ключів `HKLM\...\Run`, `HKLM\...\RunOnce`, `HKCU\...\Run`, `HKCU\...\RunOnce`.

- `--taskcache` — перелік підключів завдань планувальника у `HKLM\...\TaskCache\Tasks`.

- `--export ROOT\SubKey file.reg` — експорт зазначеного ключа (з підтримкою префіксів `HKLM\`, `HKCU\`, `HKCR\`) у файл формату `.reg`.

- `--set-autostart path` — додавання параметра `MyAutoStartApp` типу `REG_SZ` у ключ `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`.



Додатково до складу проєкту входять:



- `src/registry.php` — PHP-інспектор реєстру через COM-об'єкт `WScript.Shell`, який також працює у режимі читання за замовчуванням і підтримує `--set-autostart=path`.

- `reg/ttt-association.reg` — `.reg`-файл для ручного або командного імпорту асоціації файлів `.ttt` із програмою `notepad.exe`.



## Структура модулів проєкту



| Файл | Призначення |

| --- | --- |

| `src/main.cpp` | Розбір аргументів командного рядка та диспетчеризація режимів роботи |

| `src/RegistryTool.h`, `src/RegistryTool.cpp` | Структура `RunEntry`, клас `RegistryTool` для читання/переліку ключів автозапуску та додавання запису `MyAutoStartApp` |

| `src/TaskCache.h`, `src/TaskCache.cpp` | Клас `TaskCache` для переліку підключів завдань планувальника у `TaskCache\Tasks` |

| `src/RegExport.h`, `src/RegExport.cpp` | Клас `RegExport` для експорту ключів і значень у формат `Windows Registry Editor Version 5.00` |

| `src/utils.h`, `src/utils.cpp` | Простір імен `utils`: конвертація UTF-8/UTF-16 (`ToWide`, `ToNarrow`), розбір аргументів (`SplitArgs`), форматований вивід (`PrintHeader`, `PrintValue`) |

| `src/registry.php` | Допоміжний PHP-скрипт для інспекції реєстру через `COM("WScript.Shell")` |

| `reg/ttt-association.reg` | Файл реєстру для асоціації розширення `.ttt` з `notepad.exe` |

| `build.bat` | Скрипт збірки `RegistryTool.exe` з підключенням `advapi32.lib` |



Глобальних змінних із мутабельним станом у програмі не використовується (у `RegistryTool.cpp` оголошено лише допоміжний `static const char* roots[]`). Основною прикладною структурою даних є `RunEntry` (поля `std::string name` та `std::string value`), а операції згруповані у статичні методи класів `RegistryTool`, `TaskCache` та `RegExport`.



# 4. ДЕТАЛЬНИЙ РОЗБІР ФУНКЦІЙ WINAPI



Усі функції роботи з реєстром оголошені в заголовковому файлі `winreg.h` (підключається через `windows.h`) та реалізовані в бібліотеці `advapi32.lib`. Успішне виконання більшості функцій позначається константою `ERROR_SUCCESS` (`0`).



## 4.1. Константи кореневих ключів, типів значень і прав доступу



Перед розглядом функцій наведемо ключові константи WinAPI, які передаються їм як параметри:



**Кореневі дескриптори (`HKEY`):**



- `HKEY_LOCAL_MACHINE` (`HKLM`) — глобальна конфігурація системи та програм.

- `HKEY_CURRENT_USER` (`HKCU`) — налаштування поточного користувача.

- `HKEY_CLASSES_ROOT` (`HKCR`) — асоціації файлів і COM-класи.

- `HKEY_USERS` (`HKU`) — профілі всіх користувачів за їхніми SID.

- `HKEY_CURRENT_CONFIG` (`HKCC`) — поточний апаратний профіль.



**Типи значень реєстру (`dwType`):**



- `REG_NONE` (0) — невизначений тип даних.

- `REG_SZ` (1) — нуль-термінований рядок.

- `REG_EXPAND_SZ` (2) — рядок із нерозгорнутими змінними середовища.

- `REG_BINARY` (3) — довільні двійкові дані.

- `REG_DWORD` (4) — 32-бітне число (little-endian).

- `REG_MULTI_SZ` (7) — масив нуль-термінованих рядків.

- `REG_QWORD` (11) — 64-бітне число (little-endian).



**Права доступу (`REGSAM samDesired`):**



- `KEY_READ` — комбінація прав для читання (`STANDARD_RIGHTS_READ | KEY_QUERY_VALUE | KEY_ENUMERATE_SUB_KEYS | KEY_NOTIFY`).

- `KEY_WRITE` — комбінація прав для запису (`STANDARD_RIGHTS_WRITE | KEY_SET_VALUE | KEY_CREATE_SUB_KEY`).

- `KEY_ALL_ACCESS` — повний доступ до ключа (читання, запис, створення підключів, зміна безпеки).

- `KEY_QUERY_VALUE` — право читати значення ключа.

- `KEY_SET_VALUE` — право створювати або змінювати значення ключа.

- `KEY_ENUMERATE_SUB_KEYS` — право перелічувати підключі.

- `KEY_CREATE_SUB_KEY` — право створювати підключі.



## 4.2. RegOpenKeyExA



### Синтаксис:



```cpp

LSTATUS RegOpenKeyExA(

  HKEY   hKey,

  LPCSTR lpSubKey,

  DWORD  ulOptions,

  REGSAM samDesired,

  PHKEY  phkResult

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Відкриває існуючий ключ реєстру з указаними правами доступу.



### Параметри:



- `hKey` (`HKEY`) — дескриптор відкритого батьківського ключа або одна з кореневих констант (`HKLM`, `HKCU`, `HKCR`, `HKU`, `HKCC`).

- `lpSubKey` (`LPCSTR`) — ім'я підключа для відкриття (наприклад, `"Software\\Microsoft\\Windows\\CurrentVersion\\Run"`).

- `ulOptions` (`DWORD`) — додаткові параметри відкриття (зазвичай `0`; може бути `REG_OPTION_OPEN_LINK` для символічних посилань).

- `samDesired` (`REGSAM`) — маска бажаних прав доступу (`KEY_READ`, `KEY_WRITE`, `KEY_ALL_ACCESS` тощо).

- `phkResult` (`PHKEY`) — вказівник на змінну `HKEY`, у яку записується дескриптор відкритого ключа.



### Повернені значення:



Повертає `ERROR_SUCCESS` (`0`) у разі успіху або ненульовий код помилки (наприклад, `ERROR_FILE_NOT_FOUND`, `ERROR_ACCESS_DENIED`).



## 4.3. RegCreateKeyExA



### Синтаксис:



```cpp

LSTATUS RegCreateKeyExA(

  HKEY                  hKey,

  LPCSTR                lpSubKey,

  DWORD                 Reserved,

  LPSTR                 lpClass,

  DWORD                 dwOptions,

  REGSAM                samDesired,

  const LPSECURITY_ATTRIBUTES lpSecurityAttributes,

  PHKEY                 phkResult,

  LPDWORD               lpdwDisposition

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Створює вказаний ключ реєстру або відкриває його, якщо він уже існує.



### Параметри:



- `hKey` (`HKEY`) — дескриптор батьківського або кореневого ключа.

- `lpSubKey` (`LPCSTR`) — шлях до створюваного/відкриваного підключа.

- `Reserved` (`DWORD`) — зарезервовано, має дорівнювати `0`.

- `lpClass` (`LPSTR`) — рядок класу об'єкта (зазвичай `NULL`).

- `dwOptions` (`DWORD`) — параметри створення: `REG_OPTION_NON_VOLATILE` (`0`, ключ зберігається на диску) або `REG_OPTION_VOLATILE` (ключ існує лише в пам'яті до перезавантаження).

- `samDesired` (`REGSAM`) — права доступу (`KEY_WRITE`, `KEY_ALL_ACCESS` тощо).

- `lpSecurityAttributes` — атрибути безпеки (може бути `NULL`).

- `phkResult` (`PHKEY`) — отримує дескриптор створеного або відкритого ключа.

- `lpdwDisposition` (`LPDWORD`) — необов'язковий параметр, що отримує `REG_CREATED_NEW_KEY` або `REG_OPENED_EXISTING_KEY`.



### Повернені значення:



`ERROR_SUCCESS` у разі успіху або системний код помилки.



## 4.4. RegCloseKey



### Синтаксис:



```cpp

LSTATUS RegCloseKey(

  HKEY hKey

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Закриває дескриптор відкритого ключа реєстру та звільняє пов'язані з ним ресурси.



### Параметри:



- `hKey` (`HKEY`) — дескриптор ключа, отриманий від `RegOpenKeyExA` або `RegCreateKeyExA`.



### Повернені значення:



`ERROR_SUCCESS` у разі успіху або код помилки.



## 4.5. RegEnumKeyExA



### Синтаксис:



```cpp

LSTATUS RegEnumKeyExA(

  HKEY      hKey,

  DWORD     dwIndex,

  LPSTR     lpName,

  LPDWORD   lpcchName,

  LPDWORD   lpReserved,

  LPSTR     lpClass,

  LPDWORD   lpcchClass,

  PFILETIME lpftLastWriteTime

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Перелічує підключі вказаного відкритого ключа реєстру за індексом `dwIndex`.



### Параметри:



- `hKey` (`HKEY`) — дескриптор ключа (має бути відкритий із правом `KEY_ENUMERATE_SUB_KEYS` або `KEY_READ`).

- `dwIndex` (`DWORD`) — індекс підключа (починаючи з `0` і збільшуючи на 1 у циклі).

- `lpName` (`LPSTR`) — буфер для імені підключа.

- `lpcchName` (`LPDWORD`) — на вході розмір `lpName` у символах, на виході — довжина імені без нульового символу.

- `lpReserved` (`LPDWORD`) — зарезервовано, передається `NULL`.

- `lpClass`, `lpcchClass` — клас ключа та його розмір (можуть бути `NULL`).

- `lpftLastWriteTime` (`PFILETIME`) — час останньої модифікації підключа (може бути `NULL`).



### Повернені значення:



`ERROR_SUCCESS` при успішному читанні чергового підключа; `ERROR_NO_MORE_ITEMS` — коли всі підключі перелічено; `ERROR_MORE_DATA` — якщо буфер замалий.



## 4.6. RegEnumValueA



### Синтаксис:



```cpp

LSTATUS RegEnumValueA(

  HKEY    hKey,

  DWORD   dwIndex,

  LPSTR   lpValueName,

  LPDWORD lpcchValueName,

  LPDWORD lpReserved,

  LPDWORD lpType,

  LPBYTE  lpData,

  LPDWORD lpcbData

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Перелічує параметри (значення) всередині відкритого ключа реєстру за індексом `dwIndex`.



### Параметри:



- `hKey` (`HKEY`) — дескриптор ключа (право `KEY_QUERY_VALUE` / `KEY_READ`).

- `dwIndex` (`DWORD`) — індекс параметра, починаючи з `0`.

- `lpValueName` (`LPSTR`) — буфер для імені параметра.

- `lpcchValueName` (`LPDWORD`) — розмір буфера імені (на виході — довжина без `\0`).

- `lpReserved` (`LPDWORD`) — має бути `NULL`.

- `lpType` (`LPDWORD`) — отримує тип даних (`REG_SZ`, `REG_DWORD` тощо).

- `lpData` (`LPBYTE`) — буфер для даних параметра.

- `lpcbData` (`LPDWORD`) — на вході розмір буфера `lpData` в байтах, на виході — фактична кількість записаних байтів.



### Повернені значення:



`ERROR_SUCCESS` при успіху, `ERROR_NO_MORE_ITEMS` після останнього параметра, `ERROR_MORE_DATA` при недостатньому буфері.



## 4.7. RegQueryValueExA



### Синтаксис:



```cpp

LSTATUS RegQueryValueExA(

  HKEY    hKey,

  LPCSTR  lpValueName,

  LPDWORD lpReserved,

  LPDWORD lpType,

  LPBYTE  lpData,

  LPDWORD lpcbData

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Читає тип та дані конкретного іменованого параметра у відкритому ключі реєстру.



### Параметри:



- `hKey` (`HKEY`) — дескриптор відкритого ключа (`KEY_QUERY_VALUE` / `KEY_READ`).

- `lpValueName` (`LPCSTR`) — ім'я параметра (або `NULL` / `""` для значення за замовчуванням).

- `lpReserved` (`LPDWORD`) — зарезервовано (`NULL`).

- `lpType` (`LPDWORD`) — вказівник на змінну для типу параметра.

- `lpData` (`LPBYTE`) — буфер для отримання даних.

- `lpcbData` (`LPDWORD`) — розмір буфера в байтах (на виході — фактичний розмір даних).



### Повернені значення:



`ERROR_SUCCESS` при успіху, `ERROR_FILE_NOT_FOUND` якщо параметр не існує, або інший код помилки.



## 4.8. RegSetValueExA



### Синтаксис:



```cpp

LSTATUS RegSetValueExA(

  HKEY       hKey,

  LPCSTR     lpValueName,

  DWORD      Reserved,

  DWORD      dwType,

  const BYTE *lpData,

  DWORD      cbData

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Створює новий або перезаписує існуючий параметр у відкритому ключі реєстру.



### Параметри:



- `hKey` (`HKEY`) — дескриптор ключа, відкритого з правом `KEY_SET_VALUE` або `KEY_WRITE`.

- `lpValueName` (`LPCSTR`) — ім'я параметра (якщо `NULL` або `""`, змінює значення за замовчуванням).

- `Reserved` (`DWORD`) — має дорівнювати `0`.

- `dwType` (`DWORD`) — тип даних (`REG_SZ`, `REG_DWORD`, `REG_QWORD`, `REG_BINARY`, `REG_MULTI_SZ` тощо).

- `lpData` (`const BYTE*`) — вказівник на буфер із даними.

- `cbData` (`DWORD`) — розмір даних у байтах (для `REG_SZ` обов'язково враховувати завершальний нульовий символ `size + 1`).



### Повернені значення:



`ERROR_SUCCESS` у разі успіху або код помилки (наприклад, `ERROR_ACCESS_DENIED`).



## 4.9. RegDeleteValueA



### Синтаксис:



```cpp

LSTATUS RegDeleteValueA(

  HKEY   hKey,

  LPCSTR lpValueName

);

```



Заголовковий файл: `windows.h` (`winreg.h`), бібліотека: `advapi32.lib`.



### Опис:



Видаляє вказаний іменований параметр із відкритого ключа реєстру.



### Параметри:



- `hKey` (`HKEY`) — дескриптор ключа, відкритого з правом `KEY_SET_VALUE` або `KEY_WRITE`.

- `lpValueName` (`LPCSTR`) — ім'я параметра, який потрібно видалити (якщо `NULL` або `""`, видаляє значення за замовчуванням).



### Повернені значення:



`ERROR_SUCCESS` у разі успіху або системний код помилки (наприклад, `ERROR_FILE_NOT_FOUND`).



# 5. ПОВНИЙ ТЕКСТ ПРОГРАМИ



Нижче наведено точні тексти файлів з поточного каталогу проєкту.



## Файл `src/RegistryTool.h`



```h

// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - RegistryTool

#ifndef REGISTRY_TOOL_H
#define REGISTRY_TOOL_H

#include <windows.h>
#include <string>
#include <vector>

struct RunEntry {
    std::string name;
    std::string value;
};

class RegistryTool {
public:
    static std::vector<RunEntry> EnumerateRunKeys();
    static bool SetAutoStart(const std::string& appPath);
    static bool ReadValue(HKEY root, const std::string& subkey, const std::string& name, std::string& out);
};

#endif // REGISTRY_TOOL_H
// END OF FILE

```



## Файл `src/RegistryTool.cpp`



```cpp

// Author: Цимбалюк Р. І.

// Lab 4: Windows Registry tools (WinAPI) - RegistryTool



#include "RegistryTool.h"

#include "utils.h"

#include <iostream>

#include <cstring>



static const char* roots[] = { "HKLM", "HKCU" };

static HKEY rootHandle(const char* r) {

    return strcmp(r, "HKLM") == 0 ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;

}



static void enumKey(HKEY root, const char* sub, std::vector<RunEntry>& out) {

    HKEY hKey = nullptr;

    if (RegOpenKeyExA(root, sub, 0, KEY_READ, &hKey) != ERROR_SUCCESS) return;

    char name[256]; BYTE data[1024]; DWORD nameLen, dataLen, type;

    for (DWORD i = 0; ; ++i) {

        nameLen = sizeof(name); dataLen = sizeof(data);

        LONG r = RegEnumValueA(hKey, i, name, &nameLen, nullptr, &type, data, &dataLen);

        if (r == ERROR_NO_MORE_ITEMS) break;

        if (r != ERROR_SUCCESS) break;

        std::string val;

        if (type == REG_SZ || type == REG_EXPAND_SZ) val = (char*)data;

        else val = "<binary/dword>";

        out.push_back({ name, val });

    }

    RegCloseKey(hKey);

}



std::vector<RunEntry> RegistryTool::EnumerateRunKeys() {

    std::vector<RunEntry> out;

    const char* subs[] = {

        "Software\\Microsoft\\Windows\\CurrentVersion\\Run",

        "Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce"

    };

    HKEY rootsH[] = { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };

    const char* rootNames[] = { "HKLM", "HKCU" };

    for (int r = 0; r < 2; ++r) {

        for (int s = 0; s < 2; ++s) {

            std::vector<RunEntry> tmp;

            enumKey(rootsH[r], subs[s], tmp);

            for (auto& e : tmp) {

                std::cout << rootNames[r] << "\\" << subs[s] << " :: " << e.name << " = " << e.value << "\n";

            }

        }

    }

    return out;

}



bool RegistryTool::SetAutoStart(const std::string& appPath) {

    HKEY hKey = nullptr;

    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS)

        return false;

    std::string v = appPath;

    LONG r = RegSetValueExA(hKey, "MyAutoStartApp", 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)v.size() + 1);

    RegCloseKey(hKey);

    return r == ERROR_SUCCESS;

}



bool RegistryTool::ReadValue(HKEY root, const std::string& subkey, const std::string& name, std::string& out) {

    HKEY hKey = nullptr;

    if (RegOpenKeyExA(root, subkey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return false;

    char buf[1024]; DWORD sz = sizeof(buf); DWORD type;

    LONG r = RegQueryValueExA(hKey, name.c_str(), nullptr, &type, (BYTE*)buf, &sz);

    RegCloseKey(hKey);

    if (r != ERROR_SUCCESS) return false;

    if (type == REG_SZ || type == REG_EXPAND_SZ) out = buf;

    else out = "<non-string>";

    return true;

}



// END OF FILE

```



## Файл `src/TaskCache.h`



```h

// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - TaskCache

#ifndef TASKCACHE_H
#define TASKCACHE_H

#include <windows.h>
#include <string>
#include <vector>

class TaskCache {
public:
    static void Enumerate();
};

#endif // TASKCACHE_H
// END OF FILE

```



## Файл `src/TaskCache.cpp`



```cpp

// File: TaskCache.cpp
// Enumerates Task Scheduler metadata from registry TaskCache keys, not COM.
// Author: Цимбалюк Р. І.
#include "TaskCache.h"
#include <windows.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
bool ReadStringValue(HKEY key, const char* valueName, std::string& value) {
  DWORD type = 0, bytes = 0;
  LONG status = RegQueryValueExA(key, valueName, NULL, &type, NULL, &bytes);
  if (status != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || bytes == 0) return false;
  std::vector<char> buffer(bytes + 1, '\0');
  status = RegQueryValueExA(key, valueName, NULL, &type, reinterpret_cast<BYTE*>(buffer.data()), &bytes);
  if (status != ERROR_SUCCESS) return false;
  value.assign(buffer.data());
  return true;
}

std::string ExtractTag(const std::string& xml, const std::string& tag) {
  const std::string open = "<" + tag + ">";
  const std::string close = "</" + tag + ">";
  const size_t start = xml.find(open);
  if (start == std::string::npos) return {};
  const size_t valueStart = start + open.size();
  const size_t end = xml.find(close, valueStart);
  return end == std::string::npos ? std::string() : xml.substr(valueStart, end - valueStart);
}

std::string ReadTaskXml(const std::string& taskPath) {
  char windowsDir[MAX_PATH] = {};
  if (!GetEnvironmentVariableA("SystemRoot", windowsDir, MAX_PATH)) return {};
  std::string relative = taskPath;
  while (!relative.empty() && (relative[0] == '\\' || relative[0] == '/')) relative.erase(relative.begin());
  for (char& c : relative) if (c == '/') c = '\\';
  const std::string filePath = std::string(windowsDir) + "\\System32\\Tasks\\" + relative;
  std::ifstream file(filePath, std::ios::binary);
  if (!file) return {};
  std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  std::string xml;
  if (bytes.size() >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
    for (size_t i = 2; i + 1 < bytes.size(); i += 2) {
      const unsigned int codepoint = bytes[i] | (static_cast<unsigned int>(bytes[i + 1]) << 8);
      xml.push_back(codepoint < 0x80 ? static_cast<char>(codepoint) : ' ');
    }
  } else {
    xml.assign(bytes.begin(), bytes.end());
  }
  return xml;
}

std::string GetTriggers(const std::string& xml) {
  const char* names[] = { "BootTrigger", "LogonTrigger", "SessionStateChangeTrigger", "CalendarTrigger",
    "TimeTrigger", "EventTrigger", "IdleTrigger", "RegistrationTrigger" };
  std::string result;
  for (const char* name : names) {
    if (xml.find(std::string("<") + name) != std::string::npos) {
      if (!result.empty()) result += ", ";
      result += name;
    }
  }
  return result.empty() ? "unavailable" : result;
}

void EnumerateTaskRoot(HKEY root, const char* rootName, const char* subkey) {
  HKEY tasks = nullptr;
  const LONG openStatus = RegOpenKeyExA(root, subkey, 0, KEY_READ, &tasks);
  std::cout << "\n" << rootName << "\\" << subkey << ":\n";
  if (openStatus != ERROR_SUCCESS) {
    std::cout << "  Cannot open registry key (error " << openStatus << ").\n";
    return;
  }
  for (DWORD index = 0; ; ++index) {
    char id[256] = {};
    DWORD idLength = sizeof(id);
    const LONG enumStatus = RegEnumKeyExA(tasks, index, id, &idLength, nullptr, nullptr, nullptr, nullptr);
    if (enumStatus == ERROR_NO_MORE_ITEMS) break;
    if (enumStatus != ERROR_SUCCESS) { std::cout << "  Enumeration error " << enumStatus << ".\n"; break; }

    HKEY task = nullptr;
    if (RegOpenKeyExA(tasks, id, 0, KEY_READ, &task) != ERROR_SUCCESS) continue;
    std::string path, registryDescription;
    ReadStringValue(task, "Path", path);
    ReadStringValue(task, "Description", registryDescription);
    RegCloseKey(task);

    const std::string xml = path.empty() ? std::string() : ReadTaskXml(path);
    std::string description = ExtractTag(xml, "Description");
    if (description.empty()) description = registryDescription.empty() ? "unavailable" : registryDescription;
    std::string command = ExtractTag(xml, "Command");
    if (command.empty()) command = "unavailable";
    std::cout << "  ID: " << id << "\n"
              << "  Task path: " << (path.empty() ? "unavailable" : path) << "\n"
              << "  Description: " << description << "\n"
              << "  Executable: " << command << "\n"
              << "  Trigger: " << GetTriggers(xml) << "\n\n";
  }
  RegCloseKey(tasks);
}
}

void TaskCache::Enumerate() {
  static const char* machineKey = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\TaskCache\\Tasks";
  static const char* userKey = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\TaskCache\\Tasks";
  EnumerateTaskRoot(HKEY_LOCAL_MACHINE, "HKEY_LOCAL_MACHINE", machineKey);
  EnumerateTaskRoot(HKEY_CURRENT_USER, "HKEY_CURRENT_USER (current user's SID)", userKey);
}
// End of file: TaskCache.cpp

```



## Файл `src/RegExport.h`



```h

// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - RegExport

#ifndef REG_EXPORT_H
#define REG_EXPORT_H

#include <windows.h>
#include <string>

class RegExport {
public:
    static bool ExportKey(HKEY root, const std::string& subkey, const std::string& outFile);
};

#endif // REG_EXPORT_H
// END OF FILE

```



## Файл `src/RegExport.cpp`



```cpp

// File: RegExport.cpp
// Recursively exports registry keys and values to valid .reg syntax.
// Author: Цимбалюк Р. І.
#include "RegExport.h"
#include <windows.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <cstring>

namespace {
std::string RootName(HKEY root) {
  if (root == HKEY_LOCAL_MACHINE) return "HKEY_LOCAL_MACHINE";
  if (root == HKEY_CURRENT_USER) return "HKEY_CURRENT_USER";
  if (root == HKEY_CLASSES_ROOT) return "HKEY_CLASSES_ROOT";
  if (root == HKEY_USERS) return "HKEY_USERS";
  if (root == HKEY_CURRENT_CONFIG) return "HKEY_CURRENT_CONFIG";
  return {};
}

std::string QuoteRegString(const BYTE* bytes, DWORD size) {
  std::ostringstream out;
  out << '"';
  for (DWORD i = 0; i < size && bytes[i] != 0; ++i) {
    const char c = static_cast<char>(bytes[i]);
    if (c == '\\' || c == '"') out << '\\';
    if (c == '\n') out << "\\n";
    else if (c == '\r') out << "\\r";
    else if (c == '\t') out << "\\t";
    else out << c;
  }
  out << '"';
  return out.str();
}

void WriteHexValue(std::ofstream& out, const char* name, DWORD type, const BYTE* data, DWORD size) {
  out << '"' << name << "\"=hex";
  if (type == REG_EXPAND_SZ) out << "(2)";
  else if (type == REG_MULTI_SZ) out << "(7)";
  else if (type == REG_QWORD) out << "(b)";
  out << ':';
  for (DWORD i = 0; i < size; ++i) {
    if (i == 0) out << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned int>(data[i]);
    else if ((i % 16) == 0) out << ",\\\n  " << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned int>(data[i]);
    else out << ',' << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned int>(data[i]);
  }
  out << std::dec << "\n";
}

bool WriteKey(HKEY root, const std::string& subkey, const std::string& fullPath, std::ofstream& out) {
  HKEY key = nullptr;
  if (RegOpenKeyExA(root, subkey.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return false;
  out << "\n[" << fullPath << "]\n";

  DWORD valueCount = 0, maxValueName = 0, maxValueData = 0, subkeyCount = 0, maxSubkeyName = 0;
  const LONG infoStatus = RegQueryInfoKeyA(key, nullptr, nullptr, nullptr, &subkeyCount, &maxSubkeyName,
    nullptr, &valueCount, &maxValueName, &maxValueData, nullptr, nullptr);
  if (infoStatus != ERROR_SUCCESS) { RegCloseKey(key); return false; }
  std::vector<char> valueName(static_cast<size_t>(maxValueName) + 2, '\0');
  std::vector<BYTE> data(static_cast<size_t>(maxValueData) + 2, 0);
  for (DWORD index = 0; index < valueCount; ++index) {
    DWORD nameLength = maxValueName + 1, dataLength = maxValueData, type = 0;
    const LONG status = RegEnumValueA(key, index, valueName.data(), &nameLength, nullptr, &type, data.data(), &dataLength);
    if (status != ERROR_SUCCESS) { RegCloseKey(key); return false; }
    const char* name = valueName.data();
    if (type == REG_SZ && dataLength > 0) out << '"' << name << "\"=" << QuoteRegString(data.data(), dataLength) << "\n";
    else if (type == REG_DWORD && dataLength == sizeof(DWORD)) {
      DWORD value = 0; memcpy(&value, data.data(), sizeof(value));
      out << '"' << name << "\"=dword:" << std::hex << std::setw(8) << std::setfill('0') << value << std::dec << "\n";
    } else WriteHexValue(out, name, type, data.data(), dataLength);
  }

  std::vector<char> childName(static_cast<size_t>(maxSubkeyName) + 2, '\0');
  for (DWORD index = 0; index < subkeyCount; ++index) {
    DWORD nameLength = maxSubkeyName + 1;
    const LONG status = RegEnumKeyExA(key, index, childName.data(), &nameLength, nullptr, nullptr, nullptr, nullptr);
    if (status != ERROR_SUCCESS) { RegCloseKey(key); return false; }
    const std::string child(childName.data(), nameLength);
    if (!WriteKey(root, subkey + "\\" + child, fullPath + "\\" + child, out)) { RegCloseKey(key); return false; }
  }
  RegCloseKey(key);
  return true;
}
}

bool RegExport::ExportKey(HKEY root, const std::string& subkey, const std::string& outFile) {
  const std::string rootName = RootName(root);
  if (rootName.empty()) return false;
  std::ofstream output(outFile, std::ios::binary | std::ios::trunc);
  if (!output) return false;
  output << "Windows Registry Editor Version 5.00\n";
  const bool success = WriteKey(root, subkey, rootName + "\\" + subkey, output);
  output.close();
  return success && !output.fail();
}
// End of file: RegExport.cpp

```



## Файл `src/utils.h`



```h

// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI)

#ifndef UTILS_H
#define UTILS_H

#include <windows.h>
#include <string>
#include <vector>

namespace utils {

std::wstring ToWide(const std::string& s);
std::string ToNarrow(const std::wstring& w);
std::vector<std::string> SplitArgs(int argc, char* argv[]);

void PrintHeader(const std::string& title);
void PrintValue(const std::string& name, const std::string& value);

} // namespace utils

#endif // UTILS_H
// END OF FILE

```



## Файл `src/utils.cpp`



```cpp

// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - utils

#include "utils.h"
#include <iostream>

namespace utils {

std::wstring ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

std::string ToNarrow(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

std::vector<std::string> SplitArgs(int argc, char* argv[]) {
    std::vector<std::string> v;
    for (int i = 0; i < argc; ++i) v.push_back(argv[i]);
    return v;
}

void PrintHeader(const std::string& title) {
    std::cout << "===== " << title << " =====\n";
}

void PrintValue(const std::string& name, const std::string& value) {
    std::cout << name << " = " << value << "\n";
}

} // namespace utils

// END OF FILE

```



## Файл `src/main.cpp`



```cpp

// Author: Цимбалюк Р. І.

// Lab 4: Windows Registry tools (WinAPI) - main



#include <windows.h>

#include <iostream>

#include <string>

#include "RegistryTool.h"

#include "RegExport.h"

#include "TaskCache.h"

#include "utils.h"



int main(int argc, char* argv[]) {

    std::vector<std::string> args = utils::SplitArgs(argc, argv);

    bool readOnly = true;

    for (auto& a : args) {

        if (a == "--set-autostart") { readOnly = false; }

    }

    if (args.size() < 2) {

        std::cout << "Usage: RegistryTool [--enumerate] [--taskcache] [--export ROOT\\SubKey file.reg] [--set-autostart path]\n";

        return 0;

    }

    for (size_t i = 1; i < args.size(); ++i) {

        if (args[i] == "--enumerate") {

            utils::PrintHeader("Run/RunOnce keys");

            RegistryTool::EnumerateRunKeys();

        } else if (args[i] == "--taskcache") {

            utils::PrintHeader("TaskCache");

            TaskCache::Enumerate();

        } else if (args[i] == "--export" && i + 2 < args.size()) {

            std::string key = args[++i];

            std::string file = args[++i];

            HKEY root = HKEY_CURRENT_USER;

            std::string sub = key;

            if (key.rfind("HKLM\\", 0) == 0) { root = HKEY_LOCAL_MACHINE; sub = key.substr(5); }

            else if (key.rfind("HKCU\\", 0) == 0) { root = HKEY_CURRENT_USER; sub = key.substr(5); }

            else if (key.rfind("HKCR\\", 0) == 0) { root = HKEY_CLASSES_ROOT; sub = key.substr(5); }

            if (RegExport::ExportKey(root, sub, file)) std::cout << "Exported to " << file << "\n";

            else std::cout << "Export failed\n";

        } else if (args[i] == "--set-autostart" && i + 1 < args.size()) {

            if (RegistryTool::SetAutoStart(args[++i])) std::cout << "AutoStart set\n";

            else std::cout << "Failed\n";

        }

    }

    if (readOnly) {

        // read-only default: nothing destructive done

    }

    return 0;

}



// END OF FILE

```



## Файл `src/registry.php`



```php

<?php

// Author: Цимбалюк Р. І.

// Lab 4: PHP registry inspector (read-only by default)

// Header marker



$options = getopt("", ["set-autostart::"]);

$shell = new COM("WScript.Shell");



function readKey($shell, $path) {

    try {

        $v = $shell->RegRead($path);

        return $v;

    } catch (Exception $e) {

        return null;

    }

}



$runKeys = array(

    "HKLM\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\",

    "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\",

);

foreach ($runKeys as $k) {

    echo "Key: " . $k . "\n";

}



$taskCache = "HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\TaskCache\\Tasks\\";

echo "TaskCache path: " . $taskCache . "\n";



if (isset($options["set-autostart"])) {

    $app = $options["set-autostart"];

    $shell->RegWrite("HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\MyAutoStartApp", $app, "REG_SZ");

    echo "AutoStart set to " . $app . "\n";

} else {

    echo "Read-only mode (default). Use --set-autostart=path to write.\n";

}



echo "End of registry inspector\n";

// END OF FILE

```



## Файл `reg/ttt-association.reg`



```reg

Windows Registry Editor Version 5.00

[HKEY_CLASSES_ROOT\.ttt]
@="tttfile"

[HKEY_CLASSES_ROOT\tttfile\shell\open\command]
@="notepad.exe %1"

```



## Файл `build.bat`



```bat

@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where g++.exe >nul 2>&1 || (echo GCC not found. Set MINGW_BIN.& exit /b 1)
g++.exe -std=c++17 -Wall -Wextra src\main.cpp src\RegistryTool.cpp src\RegExport.cpp src\TaskCache.cpp src\utils.cpp -o RegistryTool.exe -ladvapi32 -lshell32
if errorlevel 1 exit /b 1
echo Build completed: RegistryTool.exe
endlocal
exit /b 0
REM End of file: build.bat

```



# 6. РЕЗУЛЬТАТИ РОБОТИ

RegistryTool.exe у режимі читання завершився з кодом 0. Run і RunOnce були прочитані; TaskCache HKLM повернув error 5, відповідний ключ HKCU — error 2.

За окремо наданим користувачем дозволом виконано коротку перевірку запису лише в HKCU. У Run тимчасово додано MyAutoStartApp з ціллю C:\Windows\System32\notepad.exe; значення прочитано для підтвердження і відразу видалено. Далі створено тимчасовий HKCU\Software\Lab4ExportTest, експортер зберіг його у REG-файл, заголовок і тестове значення перевірені. Тестовий ключ видалено; перевірка підтвердила, що ключ і Run-значення після тесту відсутні.

![Підсумок тимчасового тесту автозапуску та REG-експорту](screenshots/safe-write-export-check.png)

# 7. ЕКСПОРТ КЛЮЧІВ І АСОЦІАЦІЯ ФАЙЛІВ (.REG)



Файли `.reg` мають текстовий формат, що починається з заголовка `Windows Registry Editor Version 5.00`. Кожен розділ береться у квадратні дужки `[HKEY_...\...]`, після чого йдуть пари `"Ім'яПараметра"="Значення"` (для `REG_SZ`), `"Ім'я"=dword:xxxxxxxx` (для `REG_DWORD`) або `@="Значення"` (для параметра за замовчуванням).



Створений вручну файл `reg/ttt-association.reg` пов'язує розширення `.ttt` із класом `tttfile` і задає команду відкриття `notepad.exe %1`. Імпорт виконується подвійним кліком по файлу, через контекстне меню або командою:



```bat

reg import reg\ttt-association.reg

```



Для зворотного видалення тестового запису автозапуску або тестової асоціації достатньо скористатися `regedit.exe` або командою `reg delete`.



# 8. ВИСНОВКИ

Розроблено утиліту WinAPI для читання реєстру, TaskCache, експорту та керування автозапуском. Перевірено читання Run/RunOnce, а також тимчасовий запис автозапуску й REG-експорт із подальшим очищенням. TaskCache HKLM недоступний (error 5), відповідного ключа HKCU немає (error 2).

Посилання на GitHub: https://github.com/RuslanTsri/StMP





---
