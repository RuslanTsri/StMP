# 1. ТЕОРЕТИЧНІ ВІДОМОСТІ



Операційна система Windows надає розробникам розширений набір функцій WinAPI (Windows Application Programming Interface) для отримання системної інформації без використання сторонніх бібліотек чи зовнішніх утиліт. Зокрема, базові системні бібліотеки `kernel32.dll` та `advapi32.dll` дозволяють отримувати відомості про дискову підсистему, файлові системи, стан оперативної та віртуальної пам'яті, імена комп'ютера й поточного користувача, системні каталоги, а також відстежувати зміни у файловій системі в реальному часі.



## 1.1. Дискова підсистема та логічні диски



У Windows кожен підключений том або пристрій зберігання може бути представлений логічним диском з літерою від `A:` до `Z:`. Для переліку доступних логічних дисків WinAPI пропонує два основні підходи:



- `GetLogicalDrives()` — повертає 32-бітову бітову маску (`DWORD`), де біт 0 відповідає диску `A:`, біт 1 — диску `B:`, біт 2 — диску `C:` тощо.

- `GetLogicalDriveStringsA()` — заповнює буфер послідовністю нуль-термінованих рядків вигляду `C:\0D:\0\0` (так званий multi-string, що завершується подвійним нульовим символом).



Для класифікації носія використовується функція `GetDriveTypeA()`, яка повертає одну з констант: `DRIVE_FIXED` (локальний жорсткий диск або SSD), `DRIVE_REMOVABLE` (знімні носії — USB Flash, карти пам'яті SD), `DRIVE_CDROM` (оптичні приводи CD/DVD/Blu-ray), `DRIVE_REMOTE` (мережеві диски), `DRIVE_RAMDISK` (віртуальні диски в оперативній пам'яті), `DRIVE_UNKNOWN` (тип не визначено) або `DRIVE_NO_ROOT_DIR` (кореневий каталог не існує).



## 1.2. Файлові системи та дисковий простір



Функція `GetVolumeInformationA()` повертає метадані тому: мітку тому (label), серійний номер, максимальну довжину імені файлу (зазвичай 255 символів для NTFS/FAT32), назву файлової системи (`NTFS`, `FAT32`, `exFAT`, `ReFS`) та бітову маску прапорів можливостей файлової системи. Прапори визначають підтримку стиснення файлів, шифрування EFS, списків контролю доступу (ACL), журналу змін USN (`FILE_SUPPORTS_USN_JOURNAL`), транзакцій, розріджених файлів, жорстких посилань, Unicode-імен тощо.



Для визначення обсягу дискового простору використовується `GetDiskFreeSpaceExA()`, яка працює з 64-бітними структурами `ULARGE_INTEGER` і коректно підтримує томи обсягом понад 2 ГБ (на відміну від застарілої `GetDiskFreeSpace`). Функція повертає загальний розмір тому, загальний вільний простір і простір, доступний поточному користувачеві (з урахуванням дискових квот).



## 1.3. Системна пам'ять, користувач і каталоги



Інформація про фізичну пам'ять, файл підкачки (pagefile) та віртуальний адресний простір процесу отримується за допомогою `GlobalMemoryStatus()` (заповнює структуру `MEMORYSTATUS`) або розширеної `GlobalMemoryStatusEx()` (заповнює `MEMORYSTATUSEX` з 64-бітними полями для систем із обсягом RAM понад 4 ГБ).



Відомості про середовище виконання надають функції `GetComputerNameA()` (NetBIOS-ім'я комп'ютера), `GetUserNameA()` (ім'я поточного користувача з `advapi32.dll`), а також функції отримання шляхів до стандартних каталогів: `GetSystemDirectoryA()` (`C:\Windows\System32`), `GetWindowsDirectoryA()` (`C:\Windows`), `GetTempPathA()` (каталог тимчасових файлів) та `GetCurrentDirectoryA()` (поточний робочий каталог процесу).



## 1.4. Моніторинг змін у файловій системі



Для спостереження за подіями у файловій системі без активного опитування диска в WinAPI реалізовано механізм об'єктів сповіщення про зміни:



1. `FindFirstChangeNotificationA()` створює дескриптор спостереження для заданого каталогу та набору фільтрів подій (`FILE_NOTIFY_CHANGE_FILE_NAME`, `FILE_NOTIFY_CHANGE_DIR_NAME`, `FILE_NOTIFY_CHANGE_LAST_WRITE`, `FILE_NOTIFY_CHANGE_ATTRIBUTES`, `FILE_NOTIFY_CHANGE_SIZE` тощо).

2. `WaitForSingleObject()` переводить потік у режим очікування сигнального стану дескриптора на заданий інтервал часу.

3. `FindNextChangeNotification()` скидає сигнальний стан об'єкта спостереження для продовження циклу моніторингу.

4. `FindCloseChangeNotification()` звільняє дескриптор після завершення роботи.



# 2. ПРИЗНАЧЕННЯ І СТРУКТУРА ПРОГРАМИ



Утиліта `DiskInfo` призначена для консольного збору та відображення системної інформації засобами WinAPI без сторонніх бібліотек, а також для моніторингу змін у вибраному каталозі з веденням журналу `changes.log`. Додатково у складі проєкту реалізовано CLI-адаптер `diskinfo.php` мовою PHP для швидкої перевірки доступних дисків, використаної пам'яті PHP-процесу, поточного користувача та тимчасового каталогу в режимі читання.



Програма побудована за модульним принципом із розділенням на заголовкові файли (`.h`) та файли реалізації (`.cpp`):



| Файл | Призначення |

| --- | --- |

| `src/main.cpp` | Точка входу `main()`, послідовний виклик модулів аналізу дисків, пам'яті, користувача та моніторингу каталогу `C:\` |

| `src/DiskInfo.h`, `src/DiskInfo.cpp` | Отримання бітової маски й переліку логічних дисків, типу приводу, параметрів файлової системи та вільного місця |

| `src/MemoryInfo.h`, `src/MemoryInfo.cpp` | Отримання та вивід статистики оперативної, віртуальної пам'яті та файлу підкачки |

| `src/UserInfo.h`, `src/UserInfo.cpp` | Отримання імені комп'ютера, імені користувача, системного, Windows, тимчасового та поточного каталогів |

| `src/Watcher.h`, `src/Watcher.cpp` | Моніторинг змін у каталозі протягом заданого часу та запис подій у `changes.log` |

| `src/utils.h`, `src/utils.cpp` | Допоміжні функції форматування розміру у ГБ, декодування типу диска, прапорів ФС і часу |

| `src/diskinfo.php` | Допоміжний PHP CLI-скрипт (read-only) для виведення дисків, пам'яті, користувача та temp-каталогу |

| `build.bat` | Скрипт компіляції утиліти `DiskInfo.exe` компілятором MSVC `cl` із лінкуванням `kernel32.lib` та `advapi32.lib` |



## Методи та прийоми вирішення задачі



1. Поділ відповідальності між незалежними модулями (`DiskInfo`, `MemoryInfo`, `UserInfo`, `Watcher`, `utils`).

2. Прохід по подвійно нуль-термінованому буферу `GetLogicalDriveStringsA()` через вказівник `for (char* p = buf; *p; p += strlen(p) + 1)`.

3. Побітове декодування маски прапорів файлової системи `FsFlagsStr(DWORD f)` за допомогою оператора `&`.

4. Конвертація 64-бітних значень `ULARGE_INTEGER::QuadPart` у гігабайти функцією `ToGB()` та обчислення відсотка зайнятого простору.

5. Цикл очікування подій `WaitForSingleObject(h, 1000)` з обмеженням загального часу роботи за `GetTickCount()`.



# 3. ГЛОБАЛЬНІ ЗМІННІ ТА СТРУКТУРИ ДАНИХ



Глобальні змінні у програмі не використовуються. Усі дані зберігаються в локальних змінних функцій та передаються через параметри. Для взаємодії з WinAPI використовуються такі структури та типи даних:



- `MEMORYSTATUS` — структура WinAPI (розмір задається у полі `dwLength`), що містить `dwMemoryLoad`, `dwTotalPhys`, `dwAvailPhys`, `dwTotalPageFile`, `dwAvailPageFile`, `dwTotalVirtual`, `dwAvailVirtual`.

- `ULARGE_INTEGER` — об'єднання WinAPI для представлення 64-бітного беззнакового цілого (`QuadPart`), використовується у `GetDiskFreeSpaceExA()`.

- `SYSTEMTIME` — структура дати й часу (`wHour`, `wMinute`, `wSecond` тощо), заповнюється функцією `GetLocalTime()` для фіксації часу подій у `changes.log`.

- `HANDLE` — дескриптор об'єкта ядра Windows, повертається функцією `FindFirstChangeNotificationA()`.

- `DWORD`, `UINT` — стандартні 32-бітні беззнакові типи WinAPI для кодів повернення, бітових масок, розмірів буферів та інтервалів очікування.



# 4. ДЕТАЛЬНИЙ РОЗБІР ФУНКЦІЙ WINAPI



## 4.1. GetLogicalDrives



### Синтаксис:



```cpp

DWORD GetLogicalDrives(void);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Функція отримує бітову маску всіх доступних на момент виклику логічних дисків у системі.



### Параметри:



Функція не приймає параметрів.



### Повернені значення:



У разі успіху повертає ненульове значення `DWORD`, у якому кожен біт відповідає наявності диска: біт 0 (молодший) — `A:`, біт 1 — `B:`, біт 2 — `C:` і так далі до біта 25 (`Z:`). Якщо біт дорівнює `1`, відповідний логічний диск існує. У разі помилки повертає `0` (код помилки можна отримати через `GetLastError()`).



### Особливості:



Функція зручна для швидкої побітової перевірки, але не повертає рядкових шляхів.



## 4.2. GetLogicalDriveStringsA



### Синтаксис:



```cpp

DWORD GetLogicalDriveStringsA(

  DWORD nBufferLength,

  LPSTR lpBuffer

);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Заповнює буфер `lpBuffer` рядками кореневих каталогів усіх дійсних логічних дисків у системі.



### Параметри:



- `nBufferLength` (`DWORD`) — максимальний розмір буфера `lpBuffer` у символах (без урахування завершального нульового символу).

- `lpBuffer` (`LPSTR`) — вказівник на буфер, який отримує послідовність нуль-термінованих рядків (наприклад, `"C:\\\0D:\\\0\0"`). Кожен шлях має вигляд `<літера>:\` і завершується `\0`, а весь список завершується додатковим `\0`.



### Повернені значення:



У разі успіху повертає довжину рядків, записаних у буфер (у символах), не враховуючи завершальний нульовий символ. Якщо буфер замалий, повертає необхідний розмір буфера (включно з завершальним нулем). При помилці повертає `0`.



## 4.3. GetDriveTypeA



### Синтаксис:



```cpp

UINT GetDriveTypeA(

  LPCSTR lpRootPathName

);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Визначає фізичний або логічний тип диска за заданим кореневим шляхом.



### Параметри:



- `lpRootPathName` (`LPCSTR`) — вказівник на нуль-термінований рядок із кореневим шляхом диска (наприклад, `"C:\\"`). Якщо передано `NULL`, використовується поточний каталог.



### Повернені значення:



Повертає одне зі значень `UINT`, визначених у `winbase.h`:



- `DRIVE_UNKNOWN` (0) — тип диска неможливо визначити.

- `DRIVE_NO_ROOT_DIR` (1) — кореневий шлях недійсний (том не змонтовано).

- `DRIVE_REMOVABLE` (2) — знімний носій (USB Flash, SD-карта, дискета).

- `DRIVE_FIXED` (3) — незнімний локальний диск (HDD, SSD, NVMe).

- `DRIVE_REMOTE` (4) — віддалений (мережевий) диск.

- `DRIVE_CDROM` (5) — оптичний привід CD-ROM / DVD / Blu-ray.

- `DRIVE_RAMDISK` (6) — віртуальний RAM-диск в оперативній пам'яті.



## 4.4. GetVolumeInformationA



### Синтаксис:



```cpp

BOOL GetVolumeInformationA(

  LPCSTR  lpRootPathName,

  LPSTR   lpVolumeNameBuffer,

  DWORD   nVolumeNameSize,

  LPDWORD lpVolumeSerialNumber,

  LPDWORD lpMaximumComponentLength,

  LPDWORD lpFileSystemFlags,

  LPSTR   lpFileSystemNameBuffer,

  DWORD   nFileSystemNameSize

);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Отримує інформацію про файлову систему та том, що відповідає вказаному кореневому каталогу.



### Параметри:



- `lpRootPathName` (`LPCSTR`) — кореневий шлях тому (наприклад, `"C:\\"`).

- `lpVolumeNameBuffer` (`LPSTR`) — буфер для мітки тому (може бути `NULL`).

- `nVolumeNameSize` (`DWORD`) — розмір буфера `lpVolumeNameBuffer` у символах.

- `lpVolumeSerialNumber` (`LPDWORD`) — вказівник на змінну для серійного номера тому.

- `lpMaximumComponentLength` (`LPDWORD`) — максимальна довжина компонента імені файлу (символів між символами `\`).

- `lpFileSystemFlags` (`LPDWORD`) — вказівник на змінну для бітової маски прапорів файлової системи.

- `lpFileSystemNameBuffer` (`LPSTR`) — буфер для назви файлової системи (`NTFS`, `FAT32`, `exFAT`, `ReFS`).

- `nFileSystemNameSize` (`DWORD`) — розмір буфера `lpFileSystemNameBuffer`.



### Прапори файлової системи (`lpFileSystemFlags`):



- `FILE_CASE_SENSITIVE_SEARCH` — підтримка чутливості до регістру при пошуку файлів.

- `FILE_CASE_PRESERVED_NAMES` — збереження регістру в іменах файлів.

- `FILE_UNICODE_ON_DISK` — підтримка імен файлів у кодуванні Unicode.

- `FILE_PERSISTENT_ACLS` — підтримка списків контролю доступу (ACL).

- `FILE_FILE_COMPRESSION` — підтримка стиснення окремих файлів.

- `FILE_VOLUME_QUOTAS` — підтримка дискових квот.

- `FILE_SUPPORTS_SPARSE_FILES` — підтримка розріджених файлів.

- `FILE_SUPPORTS_REPARSE_POINTS` — підтримка точок повторної обробки (символічні посилання, точки монтування).

- `FILE_SUPPORTS_REMOTE_STORAGE` — підтримка віддаленого зберігання.

- `FILE_VOLUME_IS_COMPRESSED` — весь том стиснуто.

- `FILE_SUPPORTS_OBJECT_IDS` — підтримка ідентифікаторів об'єктів.

- `FILE_SUPPORTS_ENCRYPTION` — підтримка шифрування EFS.

- `FILE_NAMED_STREAMS` — підтримка іменованих потоків даних (ADS).

- `FILE_READ_ONLY_VOLUME` — том доступний лише для читання.

- `FILE_SEQUENTIAL_WRITE_ONCE` — підтримка одноразового послідовного запису (WORM).

- `FILE_SUPPORTS_TRANSACTIONS` — підтримка транзакцій файлової системи (TxF).

- `FILE_SUPPORTS_HARD_LINKS` — підтримка жорстких посилань.

- `FILE_SUPPORTS_EXTENDED_ATTRIBUTES` — підтримка розширених атрибутів.

- `FILE_SUPPORTS_OPEN_BY_FILE_ID` — підтримка відкриття файлів за ідентифікатором.

- `FILE_SUPPORTS_USN_JOURNAL` — підтримка журналу змін USN.



### Повернені значення:



Повертає ненульове значення (`TRUE`) при успіху або `0` (`FALSE`) при помилці (наприклад, якщо у приводі CD/DVD немає диска).



## 4.5. GetDiskFreeSpaceExA



### Синтаксис:



```cpp

BOOL GetDiskFreeSpaceExA(

  LPCSTR          lpDirectoryName,

  PULARGE_INTEGER lpFreeBytesAvailableToCaller,

  PULARGE_INTEGER lpTotalNumberOfBytes,

  PULARGE_INTEGER lpTotalNumberOfFreeBytes

);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Отримує інформацію про обсяг дискового простору на томі, де розташовано вказаний каталог.



### Параметри:



- `lpDirectoryName` (`LPCSTR`) — шлях до каталогу або кореневого диска (наприклад, `"C:\\"`).

- `lpFreeBytesAvailableToCaller` (`PULARGE_INTEGER`) — кількість байтів, доступних поточному користувачеві (з урахуванням квот).

- `lpTotalNumberOfBytes` (`PULARGE_INTEGER`) — загальний обсяг диска в байтах, доступний користувачеві.

- `lpTotalNumberOfFreeBytes` (`PULARGE_INTEGER`) — загальна кількість вільних байтів на диску.



### Повернені значення:



Повертає `TRUE` (ненульове значення) у разі успіху або `FALSE` (`0`) при помилці.



## 4.6. GlobalMemoryStatus та GlobalMemoryStatusEx



### Синтаксис:



```cpp

void GlobalMemoryStatus(

  LPMEMORYSTATUS lpBuffer

);



BOOL GlobalMemoryStatusEx(

  LPMEMORYSTATUSEX lpBuffer

);

```



Заголовковий файл: `windows.h` (`winbase.h`, `sysinfoapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Отримують поточний стан фізичної та віртуальної пам'яті системи. Перед викликом обов'язково потрібно ініціалізувати поле `dwLength` значенням `sizeof(MEMORYSTATUS)` або `sizeof(MEMORYSTATUSEX)`.



### Параметри:



- `lpBuffer` — вказівник на структуру `MEMORYSTATUS` (32-бітні поля `SIZE_T`) або `MEMORYSTATUSEX` (64-бітні поля `DWORDLONG`).



Основні поля структур:



- `dwMemoryLoad` — наближений відсоток зайнятої фізичної пам'яті (0–100).

- `dwTotalPhys` / `ullTotalPhys` — загальний обсяг фізичної пам'яті (RAM) у байтах.

- `dwAvailPhys` / `ullAvailPhys` — вільний обсяг фізичної пам'яті.

- `dwTotalPageFile` / `ullTotalPageFile` — ліміт пам'яті, що може бути виділена системі (RAM + pagefile).

- `dwAvailPageFile` / `ullAvailPageFile` — доступний обсяг у межах ліміту виділення.

- `dwTotalVirtual` / `ullTotalVirtual` — розмір користувацької частини віртуального адресного простору поточного процесу.

- `dwAvailVirtual` / `ullAvailVirtual` — обсяг вільної віртуальної пам'яті процесу.



### Повернені значення:



`GlobalMemoryStatus` не повертає значення (`void`). `GlobalMemoryStatusEx` повертає `TRUE` у разі успіху або `FALSE` при помилці.



### Особливості:



У 32-бітних програмах на системах із обсягом RAM понад 2–4 ГБ `GlobalMemoryStatus` може обмежувати значення; для точних вимірювань на сучасних системах рекомендовано `GlobalMemoryStatusEx`. У даній лабораторній роботі згідно з методичними вказівками використано `GlobalMemoryStatus`.



## 4.7. GetComputerNameA



### Синтаксис:



```cpp

BOOL GetComputerNameA(

  LPSTR   lpBuffer,

  LPDWORD nSize

);

```



Заголовковий файл: `windows.h` (`winbase.h`), бібліотека: `kernel32.lib`.



### Опис:



Отримує NetBIOS-ім'я локального комп'ютера, встановлене під час запуску системи.



### Параметри:



- `lpBuffer` (`LPSTR`) — буфер для збереження імені комп'ютера.

- `nSize` (`LPDWORD`) — на вході містить розмір буфера в символах (рекомендовано не менше `MAX_COMPUTERNAME_LENGTH + 1`), на виході отримує кількість скопійованих символів без завершального нуля.



### Повернені значення:



Повертає ненульове значення при успіху або `0` при помилці.



## 4.8. GetUserNameA



### Синтаксис:



```cpp

BOOL GetUserNameA(

  LPSTR   lpBuffer,

  LPDWORD pcbBuffer

);

```



Заголовковий файл: `windows.h` (`winbase.h`), бібліотека: `advapi32.lib`.



### Опис:



Отримує ім'я користувача, пов'язане з поточним потоком (зазвичай ім'я залогіненого користувача).



### Параметри:



- `lpBuffer` (`LPSTR`) — буфер для імені користувача.

- `pcbBuffer` (`LPDWORD`) — на вході розмір буфера в символах, на виході — кількість символів, записаних у буфер (включно з завершальним нулем).



### Повернені значення:



Повертає ненульове значення при успіху або `0` при помилці.



## 4.9. GetSystemDirectoryA



### Синтаксис:



```cpp

UINT GetSystemDirectoryA(

  LPSTR lpBuffer,

  UINT  uSize

);

```



Заголовковий файл: `windows.h` (`sysinfoapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Отримує шлях до системного каталогу Windows (зазвичай `C:\Windows\System32`).



### Параметри:



- `lpBuffer` (`LPSTR`) — буфер для шляху.

- `uSize` (`UINT`) — максимальний розмір буфера в символах (зазвичай `MAX_PATH` або 256).



### Повернені значення:



Кількість символів, записаних у буфер (без завершального нуля). Якщо буфер замалий, повертає необхідний розмір; при помилці — `0`.



## 4.10. GetWindowsDirectoryA



### Синтаксис:



```cpp

UINT GetWindowsDirectoryA(

  LPSTR lpBuffer,

  UINT  uSize

);

```



Заголовковий файл: `windows.h` (`sysinfoapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Отримує шлях до кореневого каталогу Windows (зазвичай `C:\Windows`).



### Параметри:



- `lpBuffer` (`LPSTR`) — буфер для шляху.

- `uSize` (`UINT`) — розмір буфера в символах.



### Повернені значення:



Кількість символів у буфері без завершального нуля; `0` у разі помилки.



## 4.11. GetTempPathA та GetCurrentDirectoryA



### Синтаксис:



```cpp

DWORD GetTempPathA(

  DWORD nBufferLength,

  LPSTR lpBuffer

);



DWORD GetCurrentDirectoryA(

  DWORD nBufferLength,

  LPSTR lpBuffer

);

```



Заголовковий файл: `windows.h` (`fileapi.h`, `winbase.h`), бібліотека: `kernel32.lib`.



### Опис:



`GetTempPathA` повертає шлях до каталогу, призначеного для тимчасових файлів (перевіряє змінні середовища `TMP`, `TEMP`, `USERPROFILE` або каталог Windows). `GetCurrentDirectoryA` повертає поточний робочий каталог процесу.



### Параметри:



- `nBufferLength` (`DWORD`) — розмір буфера `lpBuffer` у символах.

- `lpBuffer` (`LPSTR`) — буфер для запису шляху.



### Повернені значення:



Кількість символів, записаних у буфер (без завершального нуля), або необхідний розмір буфера, якщо його недостатньо. У разі помилки повертають `0`.



## 4.12. FindFirstChangeNotificationA



### Синтаксис:



```cpp

HANDLE FindFirstChangeNotificationA(

  LPCSTR lpPathName,

  BOOL   bWatchSubtree,

  DWORD  dwNotifyFilter

);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Створює об'єкт сповіщення про зміни у файловій системі та встановлює фільтр подій для вказаного каталогу.



### Параметри:



- `lpPathName` (`LPCSTR`) — шлях до каталогу, за яким ведеться спостереження.

- `bWatchSubtree` (`BOOL`) — якщо `TRUE`, відстежуються також усі підкаталоги; якщо `FALSE` — лише вказаний каталог.

- `dwNotifyFilter` (`DWORD`) — комбінація прапорів (через побітове `|`), що визначає типи подій:

  - `FILE_NOTIFY_CHANGE_FILE_NAME` — створення, видалення або перейменування файлів.

  - `FILE_NOTIFY_CHANGE_DIR_NAME` — створення, видалення або перейменування каталогів.

  - `FILE_NOTIFY_CHANGE_ATTRIBUTES` — зміна атрибутів файлів або каталогів.

  - `FILE_NOTIFY_CHANGE_SIZE` — зміна розміру файлів.

  - `FILE_NOTIFY_CHANGE_LAST_WRITE` — зміна часу останнього запису у файл.

  - `FILE_NOTIFY_CHANGE_LAST_ACCESS` — зміна часу останнього доступу.

  - `FILE_NOTIFY_CHANGE_CREATION` — зміна часу створення файлу.

  - `FILE_NOTIFY_CHANGE_SECURITY` — зміна дескриптора безпеки.



### Повернені значення:



У разі успіху повертає дійсний дескриптор `HANDLE`. У разі помилки повертає `INVALID_HANDLE_VALUE`.



## 4.13. FindNextChangeNotification



### Синтаксис:



```cpp

BOOL FindNextChangeNotification(

  HANDLE hChangeHandle

);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Запитує операційну систему продовжити відстеження змін за заданим дескриптором, скидаючи поточний сигнальний стан об'єкта сповіщення.



### Параметри:



- `hChangeHandle` (`HANDLE`) — дескриптор, отриманий раніше через `FindFirstChangeNotificationA`.



### Повернені значення:



Повертає ненульове значення (`TRUE`) у разі успіху або `0` (`FALSE`) при помилці.



## 4.14. WaitForSingleObject



### Синтаксис:



```cpp

DWORD WaitForSingleObject(

  HANDLE hHandle,

  DWORD  dwMilliseconds

);

```



Заголовковий файл: `windows.h` (`synchapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Призупиняє виконання поточного потоку до переходу вказаного об'єкта ядра в сигнальний стан або до завершення інтервалу очікування.



### Параметри:



- `hHandle` (`HANDLE`) — дескриптор об'єкта ядра (зокрема об'єкта сповіщення про зміни).

- `dwMilliseconds` (`DWORD`) — час очікування в мілісекундах (або `INFINITE` для нескінченного очікування, або `0` для миттєвої перевірки стану).



### Повернені значення:



- `WAIT_OBJECT_0` (`0x00000000L`) — об'єкт перейшов у сигнальний стан (відбулася зміна у каталозі).

- `WAIT_TIMEOUT` (`0x00000102L`) — інтервал очікування вичерпано, подія не відбулася.

- `WAIT_ABANDONED` (`0x00000080L`) — об'єкт є покинутим м'ютексом.

- `WAIT_FAILED` (`0xFFFFFFFF`) — помилка очікування.



## 4.15. FindCloseChangeNotification



### Синтаксис:



```cpp

BOOL FindCloseChangeNotification(

  HANDLE hChangeHandle

);

```



Заголовковий файл: `windows.h` (`fileapi.h`), бібліотека: `kernel32.lib`.



### Опис:



Зупиняє моніторинг змін і закриває дескриптор об'єкта сповіщення.



### Параметри:



- `hChangeHandle` (`HANDLE`) — дескриптор, створений функцією `FindFirstChangeNotificationA`.



### Повернені значення:



Повертає ненульове значення (`TRUE`) при успіху або `0` (`FALSE`) при помилці.



# 5. ПОВНИЙ ТЕКСТ ПРОГРАМИ



Нижче наведено точні тексти файлів з поточного каталогу проєкту.



## Файл `src/DiskInfo.h`



```h

// File: DiskInfo.h
// Disk information module
// Author: Цимбалюк Р. І.
// End of file: DiskInfo.h

#pragma once
#include <windows.h>
#include <string>

void ShowLogicalDrives();
void ShowDriveInfo(const std::string& root);
void ShowAllDrives();

```



## Файл `src/DiskInfo.cpp`



```cpp

// File: DiskInfo.cpp
// Disk information implementation
// Author: Цимбалюк Р. І.
// End of file: DiskInfo.cpp

#include "DiskInfo.h"
#include "utils.h"
#include <iostream>

void ShowLogicalDrives() {
  DWORD mask = GetLogicalDrives();
  std::cout << "Logical drives mask: " << mask << std::endl;
  char buf[256];
  GetLogicalDriveStringsA(256, buf);
  for (char* p = buf; *p; p += strlen(p) + 1) std::cout << "  " << p << std::endl;
}

void ShowDriveInfo(const std::string& root) {
  std::cout << "\n=== " << root << " ===" << std::endl;
  std::cout << "Type: " << DriveTypeStr(GetDriveTypeA(root.c_str())) << std::endl;
  char vol[256] = {0}, fs[32] = {0};
  DWORD serial = 0, maxComp = 0, flags = 0;
  if (GetVolumeInformationA(root.c_str(), vol, 256, &serial, &maxComp, &flags, fs, 32)) {
    std::cout << "Label: " << vol << std::endl;
    std::cout << "Serial: " << serial << std::endl;
    std::cout << "Max filename: " << maxComp << std::endl;
    std::cout << "FS: " << fs << std::endl;
    std::cout << "Flags: " << FsFlagsStr(flags) << std::endl;
  } else std::cout << "Volume info unavailable" << std::endl;
  ULARGE_INTEGER freeB, totalB, availB;
  if (GetDiskFreeSpaceExA(root.c_str(), &availB, &totalB, &freeB)) {
    std::cout << "Total: " << ToGB(totalB.QuadPart) << std::endl;
    std::cout << "Free: " << ToGB(freeB.QuadPart) << std::endl;
    std::cout << "Available: " << ToGB(availB.QuadPart) << std::endl;
    double usedPct = (1.0 - (double)freeB.QuadPart / (double)totalB.QuadPart) * 100.0;
    std::cout << "Used: " << usedPct << "%" << std::endl;
  }
}

void ShowAllDrives() {
  char buf[256];
  GetLogicalDriveStringsA(256, buf);
  for (char* p = buf; *p; p += strlen(p) + 1) ShowDriveInfo(p);
}

```



## Файл `src/MemoryInfo.h`



```h

// File: MemoryInfo.h
// Memory information module
// Author: Цимбалюк Р. І.
// End of file: MemoryInfo.h

#pragma once
#include <windows.h>

void ShowMemoryInfo();

```



## Файл `src/MemoryInfo.cpp`



```cpp

// File: MemoryInfo.cpp
// Memory information implementation
// Author: Цимбалюк Р. І.
// End of file: MemoryInfo.cpp

#include "MemoryInfo.h"
#include <iostream>

void ShowMemoryInfo() {
  MEMORYSTATUS ms;
  ms.dwLength = sizeof(ms);
  GlobalMemoryStatus(&ms);
  std::cout << "Memory load: " << ms.dwMemoryLoad << "%" << std::endl;
  std::cout << "Total phys: " << ms.dwTotalPhys << std::endl;
  std::cout << "Avail phys: " << ms.dwAvailPhys << std::endl;
  std::cout << "Total pagefile: " << ms.dwTotalPageFile << std::endl;
  std::cout << "Avail pagefile: " << ms.dwAvailPageFile << std::endl;
  std::cout << "Total virtual: " << ms.dwTotalVirtual << std::endl;
  std::cout << "Avail virtual: " << ms.dwAvailVirtual << std::endl;
}

```



## Файл `src/UserInfo.h`



```h

// File: UserInfo.h
// User/computer info module
// Author: Цимбалюк Р. І.
// End of file: UserInfo.h

#pragma once
#include <windows.h>

void ShowUserInfo();

```



## Файл `src/UserInfo.cpp`



```cpp

// File: UserInfo.cpp
// User/computer info implementation
// Author: Цимбалюк Р. І.
// End of file: UserInfo.cpp

#include "UserInfo.h"
#include <iostream>

void ShowUserInfo() {
  char name[256]; DWORD sz = 256;
  GetComputerNameA(name, &sz);
  std::cout << "Computer: " << name << std::endl;
  sz = 256;
  GetUserNameA(name, &sz);
  std::cout << "User: " << name << std::endl;
  char sys[256], win[256], tmp[256], cur[256];
  GetSystemDirectoryA(sys, 256);
  GetWindowsDirectoryA(win, 256);
  GetTempPathA(256, tmp);
  GetCurrentDirectoryA(256, cur);
  std::cout << "System dir: " << sys << std::endl;
  std::cout << "Windows dir: " << win << std::endl;
  std::cout << "Temp dir: " << tmp << std::endl;
  std::cout << "Current dir: " << cur << std::endl;
}

```



## Файл `src/Watcher.h`



```h

// File: Watcher.h
// Directory change watcher module
// Author: Цимбалюк Р. І.
// End of file: Watcher.h

#pragma once
#include <windows.h>
#include <string>

void WatchDirectory(const std::string& path, DWORD timeoutMs);

```



## Файл `src/Watcher.cpp`



```cpp

// File: Watcher.cpp
// Watches a directory and records create, delete, and modify events.
// Author: Цимбалюк Р. І.
#include "Watcher.h"
#include "utils.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>

namespace {
struct FileStamp {
  std::uintmax_t size;
  std::filesystem::file_time_type modified;
};

std::map<std::string, FileStamp> SnapshotDirectory(const std::filesystem::path& root) {
  std::map<std::string, FileStamp> state;
  std::error_code ec;
  for (std::filesystem::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
    const auto status = it->status(ec);
    if (ec) { ec.clear(); continue; }
    FileStamp stamp{};
    if (std::filesystem::is_regular_file(status)) stamp.size = it->file_size(ec);
    if (ec) { ec.clear(); stamp.size = 0; }
    stamp.modified = it->last_write_time(ec);
    if (ec) { ec.clear(); stamp.modified = {} ; }
    state[it->path().filename().string()] = stamp;
  }
  return state;
}

void LogEvent(std::ofstream& log, const SYSTEMTIME& time, const char* type, const std::string& name) {
  log << FormatTime(time) << " " << type << " " << name << std::endl;
  std::cout << type << ": " << name << std::endl;
}
}

void WatchDirectory(const std::string& path, DWORD timeoutMs) {
  const std::filesystem::path root(path);
  if (!std::filesystem::is_directory(root)) {
    std::cout << "Directory does not exist: " << path << std::endl;
    return;
  }
  HANDLE h = FindFirstChangeNotificationA(path.c_str(), FALSE,
    FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
    FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_ATTRIBUTES | FILE_NOTIFY_CHANGE_SIZE);
  if (h == INVALID_HANDLE_VALUE) { std::cout << "Watch failed: " << GetLastError() << std::endl; return; }
  std::ofstream log("changes.log", std::ios::app);
  if (!log) { std::cout << "Could not open changes.log" << std::endl; FindCloseChangeNotification(h); return; }

  auto previous = SnapshotDirectory(root);
  const DWORD start = GetTickCount();
  while (GetTickCount() - start < timeoutMs) {
    const DWORD wait = WaitForSingleObject(h, 500);
    if (wait == WAIT_TIMEOUT) continue;
    if (wait != WAIT_OBJECT_0) { std::cout << "Directory wait failed: " << GetLastError() << std::endl; break; }

    const auto current = SnapshotDirectory(root);
    SYSTEMTIME time; GetLocalTime(&time);
    for (const auto& entry : current) {
      const auto old = previous.find(entry.first);
      if (old == previous.end()) LogEvent(log, time, "CREATED", entry.first);
      else if (old->second.size != entry.second.size || old->second.modified != entry.second.modified)
        LogEvent(log, time, "MODIFIED", entry.first);
    }
    for (const auto& entry : previous) {
      if (current.find(entry.first) == current.end()) LogEvent(log, time, "DELETED", entry.first);
    }
    previous = current;
    if (!FindNextChangeNotification(h)) { std::cout << "FindNextChangeNotification failed: " << GetLastError() << std::endl; break; }
  }
  FindCloseChangeNotification(h);
  log.close();
}
// End of file: Watcher.cpp

```



## Файл `src/utils.h`



```h

// File: utils.h
// Utility helpers for DiskInfo
// Author: Цимбалюк Р. І.
// End of file: utils.h

#pragma once
#include <windows.h>
#include <string>

void PrintLine(const std::string& s);
std::string ToGB(ULONGLONG bytes);
std::string DriveTypeStr(UINT t);
std::string FsFlagsStr(DWORD f);
std::string FormatTime(SYSTEMTIME st);

```



## Файл `src/utils.cpp`



```cpp

// File: utils.cpp
// Utility helpers implementation
// Author: Цимбалюк Р. І.
// End of file: utils.cpp

#include "utils.h"
#include <cstdio>
#include <iostream>

void PrintLine(const std::string& s) { std::cout << s << std::endl; }

std::string ToGB(ULONGLONG bytes) {
  char buf[64];
  sprintf_s(buf, "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
  return buf;
}

std::string DriveTypeStr(UINT t) {
  switch (t) {
    case DRIVE_FIXED: return "DRIVE_FIXED (HDD/SSD)";
    case DRIVE_REMOVABLE: return "DRIVE_REMOVABLE (USB Flash/SD)";
    case DRIVE_CDROM: return "DRIVE_CDROM (CD/DVD)";
    case DRIVE_REMOTE: return "DRIVE_REMOTE (network)";
    case DRIVE_RAMDISK: return "DRIVE_RAMDISK (RAM disk)";
    case DRIVE_UNKNOWN: return "DRIVE_UNKNOWN";
    default: return "DRIVE_NO_ROOT_DIR";
  }
}

std::string FsFlagsStr(DWORD f) {
  std::string r;
  if (f & FILE_CASE_SENSITIVE_SEARCH) r += "case-sensitive; ";
  if (f & FILE_CASE_PRESERVED_NAMES) r += "case-preserved; ";
  if (f & FILE_UNICODE_ON_DISK) r += "Unicode; ";
  if (f & FILE_PERSISTENT_ACLS) r += "ACL; ";
  if (f & FILE_FILE_COMPRESSION) r += "compression; ";
  if (f & FILE_VOLUME_QUOTAS) r += "quotas; ";
  if (f & FILE_SUPPORTS_SPARSE_FILES) r += "sparse; ";
  if (f & FILE_SUPPORTS_REPARSE_POINTS) r += "reparse; ";
  if (f & FILE_SUPPORTS_REMOTE_STORAGE) r += "remote-storage; ";
  if (f & FILE_VOLUME_IS_COMPRESSED) r += "vol-compressed; ";
  if (f & FILE_SUPPORTS_OBJECT_IDS) r += "object-ids; ";
  if (f & FILE_SUPPORTS_ENCRYPTION) r += "EFS; ";
  if (f & FILE_NAMED_STREAMS) r += "named-streams; ";
  if (f & FILE_READ_ONLY_VOLUME) r += "read-only; ";
  if (f & FILE_SEQUENTIAL_WRITE_ONCE) r += "WORM; ";
  if (f & FILE_SUPPORTS_TRANSACTIONS) r += "transactions; ";
  if (f & FILE_SUPPORTS_HARD_LINKS) r += "hard-links; ";
  if (f & FILE_SUPPORTS_EXTENDED_ATTRIBUTES) r += "ext-attrs; ";
  if (f & FILE_SUPPORTS_OPEN_BY_FILE_ID) r += "open-by-id; ";
  if (f & FILE_SUPPORTS_USN_JOURNAL) r += "USN-journal; ";
  return r.empty() ? "(none)" : r;
}

std::string FormatTime(SYSTEMTIME st) {
  char buf[64];
  sprintf_s(buf, "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
  return buf;
}

```



## Файл `src/main.cpp`



```cpp

// File: main.cpp
// DiskInfo entry point
// Author: Цимбалюк Р. І.
// End of file: main.cpp

#include <windows.h>
#include <iostream>
#include "DiskInfo.h"
#include "MemoryInfo.h"
#include "UserInfo.h"
#include "Watcher.h"
#include "utils.h"

int main() {
  ShowLogicalDrives();
  ShowAllDrives();
  ShowMemoryInfo();
  ShowUserInfo();
  WatchDirectory("C:\\", 5000);
  return 0;
}

```



## Файл `src/diskinfo.php`



```php

<?php
// File: diskinfo.php
// PHP CLI adapter for disk/memory/user info (read-only)
// Author: Цимбалюк Р. І.
// End of file: diskinfo.php

$drives = [];
foreach (range('A','Z') as $d) {
  $root = $d . ':\\';
  if (is_dir($root)) $drives[] = $root;
}
echo "Drives: " . implode(', ', $drives) . "\n";
echo "Memory: " . (memory_get_usage(true)/1024/1024) . " MB used\n";
echo "User: " . get_current_user() . "\n";
echo "Temp: " . sys_get_temp_dir() . "\n";
echo "END\n";

```



## Файл `build.bat`



```bat

@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where g++.exe >nul 2>&1 || (echo GCC not found. Set MINGW_BIN.& exit /b 1)
g++.exe -std=c++17 -Wall -Wextra src\main.cpp src\DiskInfo.cpp src\MemoryInfo.cpp src\UserInfo.cpp src\Watcher.cpp src\utils.cpp -o DiskInfo.exe -lkernel32 -ladvapi32
if errorlevel 1 exit /b 1
echo Build completed: DiskInfo.exe
endlocal
exit /b 0
REM End of file: build.bat

```



# 6. РЕЗУЛЬТАТИ РОБОТИ


DiskInfo.exe зібрано GCC і запущено в режимі читання з теки lab3/run-scratch. Програма завершилася з кодом 0 та вивела системну інформацію; під час штатних 5 секунд спостереження за C:\ змін не було.

Для позитивної перевірки без змін на системному диску окремо скомпільовано короткий тестовий harness, який викликав ту саму WatchDirectory з папкою lab3/run-scratch/watch-smoke/watch. У ньому зафіксовано CREATED, MODIFIED і DELETED для probe.txt; файл видалено після перевірки. Вивід збережений у screenshots/watcher-events-summary.txt.

![Фактичний вивід DiskInfo](screenshots/run-console.png)

![Тест watcher у тимчасовому каталозі](screenshots/watcher-positive-events-final.png)

# 7. МОНІТОРИНГ ФАЙЛОВОЇ СИСТЕМИ



Функція `WatchDirectory("C:\\", 5000)` здійснює спостереження за змінами у вказаному каталозі за допомогою об'єкта сповіщення WinAPI. У фільтрі `dwNotifyFilter` об'єднано п'ять прапорів:



- `FILE_NOTIFY_CHANGE_FILE_NAME` — створення, перейменування або видалення файлів;

- `FILE_NOTIFY_CHANGE_DIR_NAME` — створення, перейменування або видалення каталогів;

- `FILE_NOTIFY_CHANGE_LAST_WRITE` — модифікація вмісту файлів;

- `FILE_NOTIFY_CHANGE_ATTRIBUTES` — зміна атрибутів файлів або папок;

- `FILE_NOTIFY_CHANGE_SIZE` — зміна розміру файлів.



Коли протягом 1000-мілісекундного очікування `WaitForSingleObject(h, 1000)` повертає `WAIT_OBJECT_0`, програма фіксує поточний локальний час через `GetLocalTime(&st)`, форматує його функцією `FormatTime(st)` та дописує рядок вигляду:



```text

14:25:03 change in C:\

```



у файл `changes.log`, одночасно виводячи повідомлення `Change detected in C:\` у консоль, після чого викликає `FindNextChangeNotification(h)`.



# 8. ВИСНОВКИ

Розроблено та зібрано DiskInfo на WinAPI. Основний запуск вивів системну інформацію. Окремий smoke-test WatchDirectory в ізольованій теці підтвердив CREATED, MODIFIED та DELETED; тимчасовий файл видалено.

Посилання на GitHub: https://github.com/RuslanTsri/StMP





---
