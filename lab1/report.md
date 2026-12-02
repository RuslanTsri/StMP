# 1. ТЕОРЕТИЧНІ ВІДОМОСТІ



## 1.1. Процеси і потоки в ОС Windows



**Процес** в операційній системі Windows — це екземпляр виконуваної програми, який є контейнером ресурсів. Кожен процес має:

- власний ізольований віртуальний адресний простір (4 ГБ у 32-бітних процесах, до 128 ТБ у 64-бітних);

- таблицю дескрипторів (handles) відкритих об'єктів ядра (файлів, м'ютексів, подій, відображень пам'яті тощо);

- як мінімум один потік виконання (головний потік).



**Потік (thread)** — це базова одиниця планування процесорного часу в межах процесу. Потоки одного процесу спільно використовують його віртуальний адресний простір, глобальні змінні, динамічну пам'ять (heap) та дескриптори ядра, але кожен потік має власний стек викликів, контекст регістрів процесора та локальну пам'ять потоку (TLS).



| Критерій | Процес | Потік |

| --- | --- | --- |

| Адресний простір | Ізольований, власний | Спільний у межах процесу |

| Спільний доступ до пам'яті | Лише через механізми IPC | Безпосередній (глобальні змінні, heap) |

| Вартість створення/перемикання | Висока | Низька |

| Захист від збоїв | Збій одного процесу не руйнує інші | Збій потоку може завершити весь процес |



## 1.2. Методи міжпроцесної взаємодії (IPC)



Оскільки адресні простори різних процесів ізольовані, для обміну даними застосовуються механізми **IPC (Inter-Process Communication)**:

- **Канали (Pipes)** — анонімні (для споріднених процесів) та іменовані (Named Pipes, працюють локально і по мережі);

- **Сокети (Sockets)** — універсальний мережевий механізм (TCP/UDP), придатний і для локальної взаємодії (loopback);

- **Черги повідомлень / Mailslots** — асинхронна передача невеликих повідомлень;

- **Спільна пам'ять (Shared Memory)** та **Memory-Mapped Files (MMF)** — найшвидший спосіб IPC, оскільки дані не копіюються через буфери ядра при кожному читанні чи записі: процеси звертаються до одних і тих самих фізичних сторінок оперативної пам'яті.



## 1.3. Відображення файлів у пам'ять (Memory-Mapped Files, MMF)



**Memory-Mapped File** — механізм ОС Windows, що пов'язує вміст файлу на диску (або сторінки файлу підкачки `INVALID_HANDLE_VALUE`) із діапазоном віртуальних адрес процесу.



Основні особливості MMF:

- звернення до файлу зводиться до читання та запису звичайного масиву або структури в оперативній пам'яті;

- кілька процесів можуть відобразити один і той самий об'єкт відображення (за іменем у просторі `Local\` або `Global\`) у свої адресні простори, отримуючи спільну пам'ять;

- зміни в пам'яті скидаються на диск операційною системою автоматично або примусово викликом `FlushViewOfFile`;

- при великих обсягах даних підвантаження сторінок виконується ліниво (demand paging).



## 1.4. Синхронізація процесів



При одночасному доступі кількох процесів до спільної пам'яті виникає стан гонитви (race condition). Для захисту критичних секцій у Windows використовуються об'єкти ядра:

- **Mutex (м'ютекс)** — об'єкт взаємного виключення, який може належати лише одному потоку/процесу одночасно; підтримує іменований міжпроцесний доступ (зокрема `Global\MMF_MUTEX`) та коректно обробляє аварійне завершення власника (`WAIT_ABANDONED`);

- **Semaphore (семафор)** — лічильник дозволів для обмеження кількості одночасних звернень до ресурсу;

- **Event (подія)** — сигнальний об'єкт для сповіщення процесів про настання певної умови.



Очікування об'єктів виконується функціями `WaitForSingleObject()` або `WaitForMultipleObjects()`.



## 1.5. Обробка винятків та потенційні точки відмови



У кожній програмі комплексу враховано такі потенційні точки відмови:

1. Відсутність або пошкодження файлу `data.dat` (перевірка `hFile == INVALID_HANDLE_VALUE`).

2. Невдача створення/відкриття об'єкта відображення або м'ютекса (`hMap == NULL`, `hMutex == NULL`).

3. Помилка відображення у віртуальну пам'ять (`pShared == NULL`).

4. Ризик взаємного блокування (deadlock) — усувається єдиним порядком захоплення ресурсів та гарантованим викликом `ReleaseMutex` після завершення критичної секції.



---



# 2. ОПИС ПРОГРАМНОГО КОМПЛЕКСУ



Програмний комплекс містить чотири програми C++ з WinAPI, спільний заголовковий файл і пакетний файл для компіляції.



1. **`Shared.h`** — спільний заголовочний файл. Визначає імена об'єктів ядра (`MMF_NAME`, `MMF_MUTEX`), шлях до файлу даних (`MMF_FILE`), межі кількості цілих чисел і функції для створення об'єктів ядра та перевірки результату очікування м'ютекса.

2. **`Generator.cpp`** (Програма №3 за методичкою) — консольна утиліта генерації даних. Захоплює м'ютекс `Global\MMF_MUTEX`, створює/перезаписує двійковий файл `data.dat`, відображає його у пам'ять, записує від 20 до 30 випадкових цілих чисел у діапазоні `[10; 100]`, скидає буфери на диск (`FlushViewOfFile`) та звільняє ресурси.

3. **`SorterBubble.cpp`** (Програма №1 за методичкою) — консольна програма сортування масиву за зростанням методом бульбашки (Bubble Sort). Працює безпосередньо зі спільною пам'яттю під захистом м'ютекса, виконуючи затримку `Sleep(1000)` і `FlushViewOfFile` після кожного проходу зовнішнього циклу.

4. **`SorterSelection.cpp`** (Додаткове завдання за методичкою) — консольна програма паралельного сортування того ж масиву іншим алгоритмом — методом вибору (Selection Sort) у зворотному напрямку (за спаданням), також із затримкою 1 с на ітерацію та синхронізацією через `Global\MMF_MUTEX`.

5. **`Visualizer.cpp`** (Програма №2 за методичкою) — віконний WinAPI GUI-додаток. За таймером кожні 500 мс підключається до `data.dat` / MMF (якщо ще не підключено), ініціює перемальовування (`InvalidateRect`), а в обробнику `WM_PAINT` під захистом м'ютекса зчитує масив і виводить кожне число у вигляді рядка із відповідної кількості символів `*`.


6. **build.bat** — пакетний файл для компіляції чотирьох програм C++ за допомогою GCC із MSYS2 UCRT64.



## 2.1. Глобальні змінні та константи

У файлі Shared.h визначено імена спільних об’єктів: MMF_FILE задає шлях до data.dat, MMF_NAME — ім’я file-mapping-об’єкта Local\MMF_DATA, а MMF_MUTEX — іменований м’ютекс Global\MMF_MUTEX. Допустимий розмір масиву — від 20 до 30 цілих чисел.

Функція GetNullSecurityAttributes() повертає структуру атрибутів безпеки для створення об’єктів ядра. Функція IsMutexAcquired() приймає як успішні результати WAIT_OBJECT_0 і WAIT_ABANDONED.

Generator.cpp створює масив випадкових значень 10–100 у відображеному файлі. Обидві програми-сортувальники перевіряють розмір файла, блокують м’ютекс на час одного проходу, змінюють елементи, викликають FlushViewOfFile і відпускають м’ютекс. Visualizer.cpp перемальовує масив у вікні за таймером 500 мс; під час читання значень також утримує той самий м’ютекс.


# 3. ПОВНІ ТЕКСТИ ПРОГРАМ



Нижче наведено точні тексти файлів з поточного каталогу проєкту.



## Файл `src/Shared.h`



```h

// File: Shared.h
// Shared names and helpers for the data.dat memory-mapped file.
// Author: Цимбалюк Р. І.
#ifndef SHARED_H
#define SHARED_H

#include <windows.h>

const char* const MMF_NAME = "Local\\MMF_DATA";
const char* const MMF_FILE = "data.dat";
const char* const MMF_MUTEX = "Global\\MMF_MUTEX";
const int ELEMENT_COUNT = 30;
const int MIN_ELEMENT_COUNT = 20;

inline SECURITY_ATTRIBUTES* GetNullSecurityAttributes() {
  static SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, FALSE };
  return &sa;
}

inline bool IsMutexAcquired(DWORD result) {
  return result == WAIT_OBJECT_0 || result == WAIT_ABANDONED;
}

#endif
// End of file: Shared.h

```



## Файл `src/Generator.cpp`



```cpp

// File: Generator.cpp
// Creates data.dat as a binary array of 20-30 random 32-bit integers.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include "Shared.h"

int main() {
  srand(static_cast<unsigned int>(time(NULL)));
  const int nCount = MIN_ELEMENT_COUNT + rand() % (ELEMENT_COUNT - MIN_ELEMENT_COUNT + 1);
  const DWORD dwSize = static_cast<DWORD>(nCount * sizeof(int));
  HANDLE hMutex = CreateMutexA(GetNullSecurityAttributes(), FALSE, MMF_MUTEX);
  if (!hMutex) { std::cerr << "CreateMutex failed: " << GetLastError() << "\n"; return 1; }
  if (!IsMutexAcquired(WaitForSingleObject(hMutex, INFINITE))) {
    std::cerr << "WaitForSingleObject failed: " << GetLastError() << "\n";
    CloseHandle(hMutex);
    return 1;
  }

  HANDLE hFile = CreateFileA(MMF_FILE, GENERIC_READ | GENERIC_WRITE,
    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE) {
    std::cerr << "CreateFile failed: " << GetLastError() << "\n";
    ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }
  LARGE_INTEGER liSize; liSize.QuadPart = dwSize;
  if (!SetFilePointerEx(hFile, liSize, NULL, FILE_BEGIN) || !SetEndOfFile(hFile)) {
    std::cerr << "Could not size data.dat: " << GetLastError() << "\n";
    CloseHandle(hFile); ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }

  HANDLE hMap = CreateFileMappingA(hFile, GetNullSecurityAttributes(), PAGE_READWRITE, 0, dwSize, MMF_NAME);
  if (!hMap) {
    std::cerr << "CreateFileMapping failed: " << GetLastError() << "\n";
    CloseHandle(hFile); ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }
  int* pValues = static_cast<int*>(MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, dwSize));
  if (!pValues) {
    std::cerr << "MapViewOfFile failed: " << GetLastError() << "\n";
    CloseHandle(hMap); CloseHandle(hFile); ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }

  for (int i = 0; i < nCount; ++i) pValues[i] = 10 + rand() % 91;
  const bool flushed = FlushViewOfFile(pValues, dwSize) != 0;
  UnmapViewOfFile(pValues); CloseHandle(hMap); CloseHandle(hFile);
  ReleaseMutex(hMutex); CloseHandle(hMutex);
  if (!flushed) { std::cerr << "FlushViewOfFile failed: " << GetLastError() << "\n"; return 1; }
  std::cout << "Generated " << nCount << " binary integers in data.dat\n";
  return 0;
}
// End of file: Generator.cpp

```



## Файл `src/SorterBubble.cpp`



```cpp

// File: SorterBubble.cpp
// Sorts the binary data.dat array in ascending order, one visible pass at a time.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <conio.h>
#include <iostream>
#include "Shared.h"

int main() {
  std::cout << "Generate data.dat and start Visualizer.exe first. Press SPACE to sort.\n";
  int key = 0;
  do { key = _getch(); } while (key != ' ');

  HANDLE hMutex = OpenMutexA(MUTEX_MODIFY_STATE | SYNCHRONIZE, FALSE, MMF_MUTEX);
  if (!hMutex) hMutex = CreateMutexA(GetNullSecurityAttributes(), FALSE, MMF_MUTEX);
  if (!hMutex) { std::cerr << "Mutex error: " << GetLastError() << "\n"; return 1; }
  HANDLE hFile = CreateFileA(MMF_FILE, GENERIC_READ | GENERIC_WRITE,
    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE) { std::cerr << "File missing: " << GetLastError() << "\n"; CloseHandle(hMutex); return 1; }
  LARGE_INTEGER liSize;
  if (!GetFileSizeEx(hFile, &liSize) || liSize.QuadPart < MIN_ELEMENT_COUNT * sizeof(int) ||
      liSize.QuadPart > ELEMENT_COUNT * sizeof(int) || liSize.QuadPart % sizeof(int) != 0) {
    std::cerr << "data.dat must contain 20-30 binary integers.\n";
    CloseHandle(hFile); CloseHandle(hMutex); return 1;
  }
  const DWORD dwSize = static_cast<DWORD>(liSize.QuadPart);
  const int nCount = static_cast<int>(liSize.QuadPart / sizeof(int));
  HANDLE hMap = CreateFileMappingA(hFile, GetNullSecurityAttributes(), PAGE_READWRITE, 0, dwSize, MMF_NAME);
  if (!hMap) { std::cerr << "Mapping error: " << GetLastError() << "\n"; CloseHandle(hFile); CloseHandle(hMutex); return 1; }
  int* pValues = static_cast<int*>(MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, dwSize));
  if (!pValues) { std::cerr << "View error: " << GetLastError() << "\n"; CloseHandle(hMap); CloseHandle(hFile); CloseHandle(hMutex); return 1; }

  for (int i = 0; i < nCount - 1; ++i) {
    const DWORD wait = WaitForSingleObject(hMutex, INFINITE);
    if (!IsMutexAcquired(wait)) { std::cerr << "Mutex wait failed: " << GetLastError() << "\n"; break; }
    for (int j = 0; j < nCount - i - 1; ++j) {
      if (pValues[j] > pValues[j + 1]) {
        const int temp = pValues[j]; pValues[j] = pValues[j + 1]; pValues[j + 1] = temp;
      }
    }
    FlushViewOfFile(pValues, dwSize);
    ReleaseMutex(hMutex);
    Sleep(1000);
  }

  std::cout << "Робота завершена\n";
  UnmapViewOfFile(pValues); CloseHandle(hMap); CloseHandle(hFile); CloseHandle(hMutex);
  return 0;
}
// End of file: SorterBubble.cpp

```



## Файл `src/SorterSelection.cpp`



```cpp

// File: SorterSelection.cpp
// Optional second sorter: sorts the binary data.dat array in descending order.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <conio.h>
#include <iostream>
#include "Shared.h"

int main() {
  std::cout << "Generate data.dat and start Visualizer.exe first. Press SPACE to sort descending.\n";
  int key = 0;
  do { key = _getch(); } while (key != ' ');

  HANDLE hMutex = OpenMutexA(MUTEX_MODIFY_STATE | SYNCHRONIZE, FALSE, MMF_MUTEX);
  if (!hMutex) hMutex = CreateMutexA(GetNullSecurityAttributes(), FALSE, MMF_MUTEX);
  if (!hMutex) { std::cerr << "Mutex error: " << GetLastError() << "\n"; return 1; }
  HANDLE hFile = CreateFileA(MMF_FILE, GENERIC_READ | GENERIC_WRITE,
    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE) { std::cerr << "File missing: " << GetLastError() << "\n"; CloseHandle(hMutex); return 1; }
  LARGE_INTEGER liSize;
  if (!GetFileSizeEx(hFile, &liSize) || liSize.QuadPart < MIN_ELEMENT_COUNT * sizeof(int) ||
      liSize.QuadPart > ELEMENT_COUNT * sizeof(int) || liSize.QuadPart % sizeof(int) != 0) {
    std::cerr << "data.dat must contain 20-30 binary integers.\n";
    CloseHandle(hFile); CloseHandle(hMutex); return 1;
  }
  const DWORD dwSize = static_cast<DWORD>(liSize.QuadPart);
  const int nCount = static_cast<int>(liSize.QuadPart / sizeof(int));
  HANDLE hMap = CreateFileMappingA(hFile, GetNullSecurityAttributes(), PAGE_READWRITE, 0, dwSize, MMF_NAME);
  if (!hMap) { std::cerr << "Mapping error: " << GetLastError() << "\n"; CloseHandle(hFile); CloseHandle(hMutex); return 1; }
  int* pValues = static_cast<int*>(MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, dwSize));
  if (!pValues) { std::cerr << "View error: " << GetLastError() << "\n"; CloseHandle(hMap); CloseHandle(hFile); CloseHandle(hMutex); return 1; }

  for (int i = 0; i < nCount - 1; ++i) {
    const DWORD wait = WaitForSingleObject(hMutex, INFINITE);
    if (!IsMutexAcquired(wait)) { std::cerr << "Mutex wait failed: " << GetLastError() << "\n"; break; }
    int iMax = i;
    for (int j = i + 1; j < nCount; ++j) if (pValues[j] > pValues[iMax]) iMax = j;
    const int temp = pValues[i]; pValues[i] = pValues[iMax]; pValues[iMax] = temp;
    FlushViewOfFile(pValues, dwSize);
    ReleaseMutex(hMutex);
    Sleep(1000);
  }

  std::cout << "Descending sort finished.\n";
  UnmapViewOfFile(pValues); CloseHandle(hMap); CloseHandle(hFile); CloseHandle(hMutex);
  return 0;
}
// End of file: SorterSelection.cpp

```



## Файл `src/Visualizer.cpp`



```cpp

// File: Visualizer.cpp
// Draws the shared binary array as asterisks and refreshes it every 500 ms.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <algorithm>
#include <string>
#include <cstring>
#include "Shared.h"

static int* g_pValues = NULL;
static int g_nCount = 0;
static HANDLE g_hMap = NULL;
static HANDLE g_hFile = INVALID_HANDLE_VALUE;
static HANDLE g_hMutex = NULL;

static void Connect() {
  if (g_pValues) return;
  if (!g_hMutex) {
    g_hMutex = OpenMutexA(MUTEX_MODIFY_STATE | SYNCHRONIZE, FALSE, MMF_MUTEX);
    if (!g_hMutex) g_hMutex = CreateMutexA(GetNullSecurityAttributes(), FALSE, MMF_MUTEX);
    if (!g_hMutex) return;
  }
  g_hFile = CreateFileA(MMF_FILE, GENERIC_READ | GENERIC_WRITE,
    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (g_hFile == INVALID_HANDLE_VALUE) return;
  LARGE_INTEGER liSize;
  if (!GetFileSizeEx(g_hFile, &liSize) || liSize.QuadPart < MIN_ELEMENT_COUNT * sizeof(int) ||
      liSize.QuadPart > ELEMENT_COUNT * sizeof(int) || liSize.QuadPart % sizeof(int) != 0) {
    CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE; return;
  }
  const DWORD dwSize = static_cast<DWORD>(liSize.QuadPart);
  g_nCount = static_cast<int>(liSize.QuadPart / sizeof(int));
  g_hMap = CreateFileMappingA(g_hFile, GetNullSecurityAttributes(), PAGE_READWRITE, 0, dwSize, MMF_NAME);
  if (!g_hMap) { CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE; return; }
  g_pValues = static_cast<int*>(MapViewOfFile(g_hMap, FILE_MAP_ALL_ACCESS, 0, 0, dwSize));
  if (!g_pValues) {
    CloseHandle(g_hMap); g_hMap = NULL;
    CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE;
  }
}

static void Disconnect() {
  if (g_pValues) { UnmapViewOfFile(g_pValues); g_pValues = NULL; }
  if (g_hMap) { CloseHandle(g_hMap); g_hMap = NULL; }
  if (g_hFile != INVALID_HANDLE_VALUE) { CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE; }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_CREATE:
    if (!SetTimer(hWnd, 1, 500, NULL)) return -1;
    Connect();
    return 0;
  case WM_TIMER:
    Connect();
    InvalidateRect(hWnd, NULL, TRUE);
    return 0;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);
    if (g_pValues && IsMutexAcquired(WaitForSingleObject(g_hMutex, INFINITE))) {
      int y = 10;
      for (int i = 0; i < g_nCount; ++i) {
        std::string line(static_cast<size_t>(std::max(0, std::min(g_pValues[i], 100))), '*');
        TextOutA(hdc, 10, y, line.c_str(), static_cast<int>(line.size()));
        y += 16;
      }
      ReleaseMutex(g_hMutex);
    } else {
      const char* message = "data.dat not ready or mutex unavailable";
      TextOutA(hdc, 10, 10, message, static_cast<int>(strlen(message)));
    }
    EndPaint(hWnd, &ps);
    return 0;
  }
  case WM_DESTROY:
    KillTimer(hWnd, 1);
    Disconnect();
    if (g_hMutex) CloseHandle(g_hMutex);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcA(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
  WNDCLASSA wc = {};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = hInst;
  wc.lpszClassName = "VisualizerClass";
  wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  if (!RegisterClassA(&wc)) return 1;
  HWND hWnd = CreateWindowA("VisualizerClass", "MMF Array Visualizer", WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, NULL, NULL, hInst, NULL);
  if (!hWnd) return 1;
  ShowWindow(hWnd, nCmdShow);
  UpdateWindow(hWnd);
  MSG msg;
  while (GetMessageA(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageA(&msg); }
  return static_cast<int>(msg.wParam);
}
// End of file: Visualizer.cpp

```



## Файл `build.bat`



```bat
@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where g++.exe >nul 2>&1
if errorlevel 1 (
  echo GCC was not found. Set MINGW_BIN to the UCRT64 bin directory.
  exit /b 1
)
g++.exe -std=c++17 -Wall -Wextra src\Generator.cpp -o Generator.exe
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra src\SorterBubble.cpp -o SorterBubble.exe
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra src\SorterSelection.cpp -o SorterSelection.exe
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra -mwindows src\Visualizer.cpp -o Visualizer.exe -luser32 -lgdi32
if errorlevel 1 exit /b 1
echo Build completed.
endlocal
exit /b 0
REM End of file: build.bat

```



# 4. ОПИС ВИКОРИСТАНИХ ФУНКЦІЙ WinAPI



## 4.1. CreateFileA



**Синтаксис:**

```cpp

#include <windows.h>

HANDLE CreateFileA(

  LPCSTR                lpFileName,

  DWORD                 dwDesiredAccess,

  DWORD                 dwShareMode,

  LPSECURITY_ATTRIBUTES lpSecurityAttributes,

  DWORD                 dwCreationDisposition,

  DWORD                 dwFlagsAndAttributes,

  HANDLE                hTemplateFile

);

```

Заголовковий файл: `<fileapi.h>` (підключається через `<windows.h>`).



**Опис:** Створює або відкриває файл чи пристрій вводу-виводу і повертає дескриптор для подальшої роботи.



**Параметри:**

- `lpFileName` (`LPCSTR`) — шлях та ім'я файлу (у програмах — `"data.dat"`).

- `dwDesiredAccess` (`DWORD`) — режим доступу:

  - `GENERIC_READ` — право читання;

  - `GENERIC_WRITE` — право запису;

  - `GENERIC_READ | GENERIC_WRITE` — читання та запис (використано в усіх програмах);

  - `0` — запит лише метаданих.

- `dwShareMode` (`DWORD`) — спільний доступ інших процесів:

  - `0` — монопольний доступ (у `Generator.cpp`);

  - `FILE_SHARE_READ` — дозволити читання;

  - `FILE_SHARE_WRITE` — дозволити запис;

  - `FILE_SHARE_DELETE` — дозволити видалення;

  - `FILE_SHARE_READ | FILE_SHARE_WRITE` — одночасне читання та запис кількома процесами (у `SorterBubble`, `SorterSelection`, `Visualizer`).

- `lpSecurityAttributes` (`LPSECURITY_ATTRIBUTES`) — атрибути безпеки (`NULL` для стандартних).

- `dwCreationDisposition` (`DWORD`) — дія залежно від наявності файлу:

  - `CREATE_NEW` — створити новий, помилка якщо існує;

  - `CREATE_ALWAYS` — завжди створити новий, перезаписавши існуючий (у `Generator.cpp`);

  - `OPEN_EXISTING` — відкрити лише існуючий (у сортувальниках та візуалізаторі);

  - `OPEN_ALWAYS` — відкрити або створити;

  - `TRUNCATE_EXISTING` — відкрити та обрізати до 0 байт.

- `dwFlagsAndAttributes` (`DWORD`) — атрибути файлу (`FILE_ATTRIBUTE_NORMAL`, `FILE_ATTRIBUTE_READONLY`, `FILE_ATTRIBUTE_HIDDEN`, `FILE_FLAG_OVERLAPPED` тощо).

- `hTemplateFile` (`HANDLE`) — шаблон атрибутів (`NULL`).



**Повернене значення:** `HANDLE` відкритого файлу при успіху або `INVALID_HANDLE_VALUE` (`(HANDLE)-1`) при помилці (код помилки отримується через `GetLastError()`).



**Особливості:** Перед закриттям об'єкта відображення або після нього дескриптор файлу обов'язково закривається через `CloseHandle`.



## 4.2. CreateFileMappingA



**Синтаксис:**

```cpp

HANDLE CreateFileMappingA(

  HANDLE                hFile,

  LPSECURITY_ATTRIBUTES lpFileMappingAttributes,

  DWORD                 flProtect,

  DWORD                 dwMaximumSizeHigh,

  DWORD                 dwMaximumSizeLow,

  LPCSTR                lpName

);

```



**Опис:** Створює або відкриває іменований чи безіменний об'єкт відображення файлу (file mapping object) для вказаного файлу.



**Параметри:**

- `hFile` (`HANDLE`) — дескриптор файлу з `CreateFileA` (або `INVALID_HANDLE_VALUE` для пам'яті на базі pagefile).

- `lpFileMappingAttributes` (`LPSECURITY_ATTRIBUTES`) — вказівник на структуру `SECURITY_ATTRIBUTES` (у нас повертається `GetNullSecurityAttributes()`).

- `flProtect` (`DWORD`) — захист сторінок пам'яті:

  - `PAGE_READONLY` — лише читання;

  - `PAGE_READWRITE` — читання і запис (використано в проєкті);

  - `PAGE_WRITECOPY` — копіювання при записі;

  - `PAGE_EXECUTE_READ`, `PAGE_EXECUTE_READWRITE` — з правом виконання коду.

- `dwMaximumSizeHigh`, `dwMaximumSizeLow` (`DWORD`) — старші та молодші 32 біти максимального розміру відображення (`0` і `dwSize`).

- `lpName` (`LPCSTR`) — ім'я об'єкта (`"Local\\MMF_DATA"`). Якщо об'єкт із таким іменем вже існує, функція відкриває його, а `GetLastError()` повертає `ERROR_ALREADY_EXISTS`.



**Повернене значення:** `HANDLE` об'єкта відображення або `NULL` при помилці.



## 4.3. MapViewOfFile



**Синтаксис:**

```cpp

LPVOID MapViewOfFile(

  HANDLE hFileMappingObject,

  DWORD  dwDesiredAccess,

  DWORD  dwFileOffsetHigh,

  DWORD  dwFileOffsetLow,

  SIZE_T dwNumberOfBytesToMap

);

```



**Опис:** Відображає подання (view) об'єкта file mapping у віртуальний адресний простір поточного процесу.



**Параметри:**

- `hFileMappingObject` (`HANDLE`) — дескриптор від `CreateFileMappingA`.

- `dwDesiredAccess` (`DWORD`) — права доступу до подання:

  - `FILE_MAP_ALL_ACCESS` — повний доступ (читання/запис, використано у програмах);

  - `FILE_MAP_READ` — лише читання;

  - `FILE_MAP_WRITE` — читання/запис;

  - `FILE_MAP_COPY` — copy-on-write.

- `dwFileOffsetHigh`, `dwFileOffsetLow` (`DWORD`) — зміщення у файлі (`0`, `0`).

- `dwNumberOfBytesToMap` (`SIZE_T`) — кількість байтів для відображення (`dwSize`).



**Повернене значення:** `LPVOID` — початкова адреса відображеного блоку в пам'яті процесу (приводиться до `int*`), або `NULL` при помилці.



## 4.4. CreateMutexA та OpenMutexA



**Синтаксис:**

```cpp

HANDLE CreateMutexA(

  LPSECURITY_ATTRIBUTES lpMutexAttributes,

  BOOL                  bInitialOwner,

  LPCSTR                lpName

);



HANDLE OpenMutexA(

  DWORD  dwDesiredAccess,

  BOOL   bInheritHandle,

  LPCSTR lpName

);

```



**Опис:** `CreateMutexA` створює або відкриває іменований об'єкт синхронізації м'ютекс. `OpenMutexA` відкриває вже існуючий іменований м'ютекс.



**Параметри:**

- `lpMutexAttributes` — атрибути безпеки (`GetNullSecurityAttributes()`).

- `bInitialOwner` (`BOOL`) — `TRUE` (створювач одразу захоплює м'ютекс) або `FALSE` (створюється вільним — використано в проєкті).

- `dwDesiredAccess` (`DWORD`) — права доступу: `SYNCHRONIZE` (достатньо для `WaitForSingleObject` / `ReleaseMutex`), `MUTEX_ALL_ACCESS`.

- `bInheritHandle` (`BOOL`) — чи наслідується дескриптор дочірніми процесами (`FALSE`).

- `lpName` (`LPCSTR`) — ім'я м'ютекса (`"Global\\MMF_MUTEX"`). Префікс `Global\` дозволяє синхронізацію між різними сесіями користувачів.



**Повернене значення:** `HANDLE` м'ютекса або `NULL` при помилці.



## 4.5. WaitForSingleObject



**Синтаксис:**

```cpp

DWORD WaitForSingleObject(

  HANDLE hHandle,

  DWORD  dwMilliseconds

);

```



**Опис:** Призупиняє виконання поточного потоку до переходу об'єкта ядра у сигнальний стан або завершення таймауту.



**Параметри:**

- `hHandle` (`HANDLE`) — дескриптор об'єкта синхронізації (`hMutex`).

- `dwMilliseconds` (`DWORD`) — час очікування в мс (`0` — миттєва перевірка, `INFINITE` — нескінченне очікування, використано у програмах).



**Повернене значення (`DWORD`):**

- `WAIT_OBJECT_0` (`0x00000000L`) — об'єкт перейшов у сигнальний стан (м'ютекс захоплено);

- `WAIT_ABANDONED` (`0x00000080L`) — попередній процес-власник завершився аварійно, не звільнивши м'ютекс (власність передано поточному процесу);

- `WAIT_TIMEOUT` (`0x00000102L`) — час очікування вичерпано;

- `WAIT_FAILED` (`0xFFFFFFFF`) — помилка виклику.



## 4.6. ReleaseMutex



**Синтаксис:**

```cpp

BOOL ReleaseMutex(HANDLE hMutex);

```



**Опис:** Звільняє володіння вказаним м'ютексом, переводячи його у сигнальний стан (якщо лічильник рекурсивного захоплення досяг 0).



**Параметри:** `hMutex` (`HANDLE`) — дескриптор м'ютекса, яким володіє поточний потік.



**Повернене значення:** `BOOL` — ненульове (`TRUE`) при успіху, `0` (`FALSE`) при помилці (наприклад, якщо потік не є власником м'ютекса).



## 4.7. FlushViewOfFile та UnmapViewOfFile



**Синтаксис:**

```cpp

BOOL FlushViewOfFile(LPCVOID lpBaseAddress, SIZE_T dwNumberOfBytesToFlush);

BOOL UnmapViewOfFile(LPCVOID lpBaseAddress);

```



**Опис:**

- `FlushViewOfFile` ініціює скидання змінених сторінок відображеної області пам'яті на диск у файл `data.dat`.

- `UnmapViewOfFile` знімає відображення подання файлу з адресного простору процесу.



**Параметри:** `lpBaseAddress` — вказівник, отриманий від `MapViewOfFile`; `dwNumberOfBytesToFlush` — кількість байтів для запису (`dwSize`).



**Повернене значення:** `BOOL` (`TRUE` при успіху, `FALSE` при помилці).



## 4.8. CloseHandle



**Синтаксис:**

```cpp

BOOL CloseHandle(HANDLE hObject);

```



**Опис:** Закриває відкритий дескриптор об'єкта ядра (файлу, file mapping, м'ютекса), зменшуючи лічильник посилань на об'єкт.



**Повернене значення:** `BOOL` (`TRUE` — успіх, `FALSE` — недійсний або вже закритий дескриптор).



## 4.9. Функції таймера та рендерингу (InvalidateRect, BeginPaint, EndPaint, SetTimer, TextOutA)



**Синтаксис:**

```cpp

UINT_PTR SetTimer(HWND hWnd, UINT_PTR nIDEvent, UINT uElapse, TIMERPROC lpTimerFunc);

BOOL InvalidateRect(HWND hWnd, const RECT* lpRect, BOOL bErase);

HDC BeginPaint(HWND hWnd, LPPAINTSTRUCT lpPaint);

BOOL EndPaint(HWND hWnd, const PAINTSTRUCT* lpPaint);

BOOL TextOutA(HDC hdc, int x, int y, LPCSTR lpString, int c);

```



**Опис та параметри:**

- `SetTimer` створює таймер із ідентифікатором `1` та інтервалом `500` мс; при спрацьовуванні вікно отримує повідомлення `WM_TIMER`. Повертає ідентифікатор таймера або `0`.

- `InvalidateRect` позначає клієнтську область вікна (`lpRect = NULL` — усе вікно) як недійсну для перемальовування; `bErase = TRUE` очищує фон перед малюванням. Повертає `BOOL`.

- `BeginPaint` готує вікно до малювання в обробнику `WM_PAINT`, заповнює структуру `PAINTSTRUCT` і повертає контекст пристрою `HDC` (або `NULL`).

- `EndPaint` завершує малювання, звільняє `HDC` і перевіряє область оновлення; завжди повертає `TRUE`.

- `TextOutA` виводить рядок символів `*` у позиції `(x, y)` на контекст `hdc`. Повертає `BOOL`.



---



# 5. ДІАГРАМА ВЗАЄМОДІЇ ПРОЦЕСІВ

Схема показує ініціалізацію масиву генератором і подальший синхронізований доступ сортувальника та візуалізатора. Сортувальник змінює відображений масив по одному проходу; візуалізатор читає його під тим самим м’ютексом під час перемальовування вікна.

![UML-діаграма взаємодії процесів через MMF](diagrams/mmf-interaction.png)

Вихідний текст діаграми збережено у файлі diagrams/mmf-interaction.puml.


# 6. РЕЗУЛЬТАТИ РОБОТИ

У безпечній теці lab1/run-scratch генератор створив файл data.dat розміром 80 байтів (20 цілих чисел у діапазоні 10–100). Підсумки запусків сортувальників наведено у screenshots/sort-results.txt.

![Вікно Visualizer.exe з тестовим масивом](screenshots/visualizer-run.png)

На скриншоті показано реальне вікно Visualizer.exe з тестовим масивом. Окремий запуск сортувальника Selection і порядок значень зафіксовані у текстовому журналі результатів.


# 7. АНАЛІЗ РОБОТИ СИСТЕМИ



## 7.1. Критичні секції



Критичними секціями, захищеними м'ютексом `Global\MMF_MUTEX`, є:

1. Ініціалізація розміру та початкове заповнення масиву в `Generator.cpp`.

2. Весь цикл порівняння й обміну елементів у `SorterBubble.cpp` та `SorterSelection.cpp`.

3. Зчитування `g_nCount` і `g_pValues[i]` у `WM_PAINT` програми `Visualizer.cpp`.



## 7.2. Артефакти при відсутності синхронізації



За відсутності м'ютекса виникають такі аномалії:

- **Часткове оновлення (tearing):** `Visualizer.exe` може прочитати масив посеред обміну двох елементів або коли один процес сортує за зростанням, а інший одночасно за спаданням, що призводить до дублювання чи втрати значень.

- **Конфлікт запису (data race):** `SorterBubble` та `SorterSelection` перезаписують результати один одного, порушуючи інваріанти обох алгоритмів.



## 7.3. Поведінка при неправильному завершенні процесу



Якщо один із процесів аварійно завершується (наприклад, примусово через Task Manager або `taskkill`), утримуючи м'ютекс, ОС Windows не залишає ресурс заблокованим назавжди: м'ютекс переходить у стан **abandoned**, а наступний процес, що викликав `WaitForSingleObject`, отримує код повернення `WAIT_ABANDONED` і перебирає володіння м'ютексом. Водночас дані у файлі `data.dat` можуть залишитися в проміжному (недосортованому) стані.



---



# 8. ВИСНОВКИ

У роботі реалізовано IPC через Memory-Mapped File та іменований mutex і зібрано чотири програми. На цій машині підтверджено генерацію 20 цілих чисел та окремий послідовний запуск двох сортувальників: Bubble за зростанням і Selection за спаданням. Одночасна робота процесів не перевірялася.


Посилання на GitHub: https://github.com/RuslanTsri/StMP

---
