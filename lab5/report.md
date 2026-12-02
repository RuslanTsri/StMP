# 1. ТЕОРЕТИЧНІ ВІДОМОСТІ



Динамічно зв'язувана бібліотека (Dynamic-Link Library, DLL) в операційній системі Windows — це виконуваний модуль формату PE (Portable Executable), який містить код, дані та ресурси, що можуть спільно використовуватися кількома процесами одночасно. На відміну від статичних бібліотек (`.lib`), код яких вбудовується у фінальний `.exe`-файл на етапі лінкування, код DLL завантажується у віртуальний адресний простір процесу під час запуску або безпосередньо під час виконання програми.



Існує два основні способи підключення DLL у Windows:

1. **Статичне (неявне, implicit) зв'язування** — виконується за допомогою бібліотеки імпорту (`.lib`), яка генерується під час компіляції DLL. Завантажувач ОС автоматично завантажує необхідну DLL під час старту процесу та розв'язує таблицю імпорту (IAT). У даній роботі так підключається `Interface.dll`.

2. **Динамічне (явне, explicit) зв'язування** — виконується програмно під час роботи застосунку за допомогою функцій WinAPI `LoadLibraryW`, `GetProcAddress`, `GetModuleHandleW` та `FreeLibrary`. Це дозволяє завантажувати модуль лише за потреби, перевіряти його наявність у пам'яті та вивантажувати після завершення обчислень для звільнення ресурсів. У даній роботі так підключається `Compute.dll`.



Для побудови розширюваної об'єктно-орієнтованої архітектури між різними DLL використовується патерн «Абстрактний інтерфейс + Фабрика»:

- Базовий модуль (`Interface.dll`) оголошує суто абстрактний клас `ICompute` (усі методи — чисті віртуальні `= 0`) та фабричну функцію `CreateCompute()`.

- Модуль реалізації (`Compute.dll`) успадковує `ICompute`, реалізує всі віртуальні методи та експортує власну функцію `CreateCompute()`, яка повертає вказівник `ICompute*` на створений об'єкт.

- Оскільки пам'ять під об'єкт виділяється в купі (heap) модуля `Compute.dll`, знищення об'єкта також повинно виконуватися всередині `Compute.dll` через віртуальний метод `Release()` (`delete this;`), а не через `delete obj` у головній програмі.



Для уникнення спотворення імен функцій компілятором C++ (name mangling) при експорті фабричної функції застосовується специфікатор `extern "C"`, що гарантує стабільне символьне ім'я `"CreateCompute"` для пошуку через `GetProcAddress`.



Багатопотокові обчислення в реалізації `Compute` побудовані на базі стандартної бібліотеки C++17 (`<thread>`, `<algorithm>`) із використанням `std::thread`, `std::sort` та стандартної функції `qsort` із `<cstdlib>`. Оцінка споживання оперативної пам'яті виконується через Windows SDK (`<psapi.h>`, функція `GetProcessMemoryInfo` та структура `PROCESS_MEMORY_COUNTERS`), а вимірювання часу — через високоточний таймер `std::chrono::steady_clock`.



# 2. АРХІТЕКТУРА ПРОГРАМИ



Програмний комплекс складається з трьох незалежних модулів:



1. **`Interface.dll`** (`Interface/Interface.h`, `Interface/Interface.cpp`) — базовий модуль інтерфейсу. Містить оголошення абстрактного класу `ICompute` та прототип фабричної функції `CreateCompute()`. Статично лінкується як із `Compute.dll`, так і з `MainApp.exe` через бібліотеку імпорту `Interface.lib`.

2. **`Compute.dll`** (`Compute/Compute.h`, `Compute/Compute.cpp`) — модуль обчислень. Реалізує інтерфейс `ICompute` у класі `Compute`. Виконує штучне навантаження пам'яті, сортування за допомогою `qsort`, багатопотокову обробку вхідного масиву через `std::thread` та `std::sort`, а також обчислення підсумкової суми елементів. Завантажується динамічно під час роботи `MainApp.exe` і вивантажується після завершення роботи з об'єктом.

3. **`MainApp.exe`** (`MainApp/main.cpp`) — головний консольний застосунок. Перевіряє, чи завантажена `Compute.dll` у пам'ять (`GetModuleHandleW`), завантажує її (`LoadLibraryW`), отримує адресу фабрики (`GetProcAddress`), створює екземпляр `ICompute*`, передає масив із 1 000 000 випадкових чисел, вимірює витрати пам'яті (`WorkingSetSize`) та часу виконання, виводить результат і коректно звільняє ресурси (`Release()`, `FreeLibrary`).



Схема взаємодії модулів:



```text

MainApp.exe ──(статичне зв'язування, Interface.lib)──> Interface.dll (ICompute)

     │                                                        ▲

     └──(LoadLibraryW / GetProcAddress / FreeLibrary)──> Compute.dll (Compute : public ICompute)

```



Призначення файлів проєкту:

- `Interface/Interface.h` — заголовок з макросом експорту/імпорту `INTERFACE_API`, визначенням класу `ICompute` та оголошенням `CreateCompute()`.

- `Interface/Interface.cpp` — одиниця трансляції для генерації `Interface.dll` та `Interface.lib`.

- `Compute/Compute.h` — оголошення класу-спадкоємця `Compute` та експортованої фабрики `CreateCompute()`.

- `Compute/Compute.cpp` — реалізація методів `SetData`, `Run`, `GetResult`, `GetVersion`, компаратора `cmpInt` та фабрики `CreateCompute()`.

- `MainApp/main.cpp` — точка входу `main()`, логіка динамічного керування DLL, генерація тестових даних та профілювання ресурсів.

- `build.bat` — пакетний сценарій збірки всіх трьох модулів компілятором GCC з MSYS2 UCRT64.



# 3. ДЕТАЛЬНИЙ РОЗБІР КЛЮЧОВИХ ФУНКЦІЙ ТА МЕХАНІЗМІВ



## 3.1. Функція `LoadLibraryW`



### Синтаксис:



```cpp

#include <windows.h>

HMODULE LoadLibraryW(

    LPCWSTR lpLibFileName

);

```



Файл, який включає прототип — `libloaderapi.h` (підключається через `<windows.h>`).



### Описання:



Функція `LoadLibraryW` завантажує вказаний модуль (DLL або EXE) в адресний простір процесу, що викликає функцію. Завантажений модуль може спричинити завантаження інших залежних DLL. Якщо модуль уже відображений в адресному просторі процесу, функція просто збільшує його лічильник посилань (reference count) на одиницю і повертає його дескриптор.



### Параметри:



- `lpLibFileName` (`LPCWSTR`) — вказівник на рядок у кодуванні Unicode (UTF-16), що містить ім'я модуля або повний/відносний шлях до файлу `.dll`. Якщо вказано лише ім'я файлу без шляху, пошук виконується за стандартним порядком пошуку DLL у Windows (каталог застосунку, системні каталоги, поточний каталог, змінні `PATH`).



### Повернені значення:



- При успішному виконанні повертає дескриптор завантаженого модуля типу `HMODULE`.

- При помилці повертає `NULL`. Код помилки можна отримати через `GetLastError()` (наприклад, `ERROR_MOD_NOT_FOUND`, `ERROR_BAD_EXE_FORMAT`).



### Споріднені функції та константи:



- `LoadLibraryA(LPCSTR lpLibFileName)` — ANSI-версія функції.

- `LoadLibraryExW(LPCWSTR lpLibFileName, HANDLE hFile, DWORD dwFlags)` — розширена версія, яка приймає бітові прапорці `dwFlags`:

  - `DONT_RESOLVE_DLL_REFERENCES` — система не викликає `DllMain` і не завантажує залежні DLL.

  - `LOAD_LIBRARY_AS_DATAFILE` — відображає файл лише як файл даних (для читання ресурсів) без підготовки до виконання коду.

  - `LOAD_WITH_ALTERED_SEARCH_PATH` — змінює стратегію пошуку залежних DLL, починаючи з каталогу самої завантажуваної бібліотеки.



## 3.2. Функція `GetProcAddress`



### Синтаксис:



```cpp

#include <windows.h>

FARPROC GetProcAddress(

    HMODULE hModule,

    LPCSTR  lpProcName

);

```



Файл, який включає прототип — `libloaderapi.h` (через `<windows.h>`).



### Описання:



Функція `GetProcAddress` знаходить та повертає адресу експортованої функції або змінної вказаної динамічної бібліотеки. Вона переглядає таблицю експорту (Export Address Table, EAT) модуля, ідентифікованого дескриптором `hModule`.



### Параметри:



- `hModule` (`HMODULE`) — дескриптор модуля DLL, отриманий раніше за допомогою `LoadLibraryW` або `GetModuleHandleW`.

- `lpProcName` (`LPCSTR`) — ім'я експортованої функції/змінної (у форматі ANSI-рядка з нуль-термінатором) або її порядковий номер (ordinal), приведений через макрос `MAKEINTRESOURCEA`. У нашій програмі передається `"CreateCompute"`.



### Повернені значення:



- При успіху повертає вказівник на функцію типу `FARPROC` (який необхідно явно привести до відповідного типу вказівника на функцію, наприклад `CreateCompute_t`).

- При невдачі повертає `NULL` (наприклад, якщо символ не експортовано або ім'я спотворене через відсутність `extern "C"`). Деталі помилки повертає `GetLastError()`.



## 3.3. Функція `FreeLibrary`



### Синтаксис:



```cpp

#include <windows.h>

BOOL FreeLibrary(

    HMODULE hLibModule

);

```



Файл, який включає прототип — `libloaderapi.h` (через `<windows.h>`).



### Описання:



Функція `FreeLibrary` зменшує лічильник посилань завантаженого модуля DLL на одиницю. Коли лічильник посилань досягає нуля, модуль вивантажується з адресного простору процесу (при цьому система викликає `DllMain` із причиною `DLL_PROCESS_DETACH`), а дескриптор `hLibModule` стає недійсним.



### Параметри:



- `hLibModule` (`HMODULE`) — дескриптор завантаженої бібліотеки, отриманий через `LoadLibraryW` або `LoadLibraryExW`.



### Повернені значення:



- У разі успіху повертає ненульове значення (`TRUE`).

- У разі помилки повертає `0` (`FALSE`). Код помилки доступний через `GetLastError()`.



### Споріднені функції:



- `FreeLibraryAndExitThread(HMODULE hLibModule, DWORD dwExitCode)` — атомарно зменшує лічильник посилань DLL і завершує поточний потік (використовується, коли потік виконується всередині коду самої DLL і має безпечно вивантажити її перед завершенням).



## 3.4. Функція `GetModuleHandleW`



### Синтаксис:



```cpp

#include <windows.h>

HMODULE GetModuleHandleW(

    LPCWSTR lpModuleName

);

```



Файл, який включає прототип — `libloaderapi.h` (через `<windows.h>`).



### Описання:



Функція `GetModuleHandleW` перевіряє, чи завантажено вказаний модуль в адресний простір поточного процесу, і повертає його дескриптор без збільшення лічильника посилань. На відміну від `LoadLibraryW`, вона не завантажує файл із диска, якщо його ще немає в пам'яті.



### Параметри:



- `lpModuleName` (`LPCWSTR`) — ім'я завантаженого модуля (`.dll` або `.exe`). Якщо передати `NULL`, функція поверне дескриптор виконуваного файлу самого поточного процесу (`.exe`).



### Повернені значення:



- Якщо модуль знайдено в адресному просторі процесу — повертає його `HMODULE`.

- Якщо модуль не завантажений — повертає `NULL`.



### Споріднені функції та константи:



- `GetModuleHandleA(LPCSTR lpModuleName)` — ANSI-версія.

- `GetModuleHandleExW(DWORD dwFlags, LPCWSTR lpModuleName, HMODULE *phModule)` — розширена версія з прапорцями:

  - `GET_MODULE_HANDLE_EX_FLAG_PIN` — закріплює модуль у пам'яті до завершення процесу (неможливо вивантажити через `FreeLibrary`).

  - `GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT` — не збільшує лічильник посилань (аналогічно `GetModuleHandleW`).

  - `GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS` — інтерпретує `lpModuleName` як адресу в пам'яті всередині модуля.



## 3.5. Точка входу бібліотеки `DllMain`



### Синтаксис:



```cpp

#include <windows.h>

BOOL WINAPI DllMain(

    HINSTANCE hinstDLL,

    DWORD     fdwReason,

    LPVOID    lpvReserved

);

```



### Описання:



`DllMain` — опціональна точка входу динамічної бібліотеки. Система викликає її автоматично під час завантаження або вивантаження DLL у процесі, а також при створенні або завершенні потоків процесу. Якщо розробник не визначає `DllMain` явно (як у наших мінімалістичних `Interface.cpp` та `Compute.cpp`), лінкувальник MSVC автоматично підставляє стандартну реалізацію зі складу CRT (`_DllMainCRTStartup`).



### Параметри:



- `hinstDLL` (`HINSTANCE`) — дескриптор модуля DLL (базова адреса відображення в пам'яті).

- `fdwReason` (`DWORD`) — причина виклику функції. Може приймати такі константи:

  - `DLL_PROCESS_ATTACH` (1) — DLL завантажується в адресний простір процесу (через статичне лінкування або `LoadLibrary`). Використовується для ініціалізації глобальних ресурсів бібліотеки.

  - `DLL_THREAD_ATTACH` (2) — у процесі створено новий потік.

  - `DLL_THREAD_DETACH` (3) — потік коректно завершує роботу.

  - `DLL_PROCESS_DETACH` (0) — DLL вивантажується з адресного простору процесу (через `FreeLibrary` або завершення процесу). Використовується для звільнення ресурсів.

- `lpvReserved` (`LPVOID`) — при `DLL_PROCESS_ATTACH`: `NULL` означає динамічне завантаження, не-`NULL` — статичне. При `DLL_PROCESS_DETACH`: `NULL` означає вивантаження через `FreeLibrary`, не-`NULL` — завершення процесу.



### Повернені значення:



- При `DLL_PROCESS_ATTACH`: `TRUE` — ініціалізація успішна; `FALSE` — завантаження переривається, `LoadLibrary` повертає `NULL`. Для інших причин значення ігнорується.



## 3.6. Модифікатори `__declspec(dllexport)` та `__declspec(dllimport)`



### Синтаксис:



```cpp

#ifdef INTERFACE_EXPORTS

#define INTERFACE_API __declspec(dllexport)

#else

#define INTERFACE_API __declspec(dllimport)

#endif

```



### Описання:



- `__declspec(dllexport)` — вказує компілятору та лінкувальнику MSVC, що даний клас, функція або змінна мають бути поміщені в таблицю експорту (EAT) створюваної DLL, щоб інші модулі могли їх використовувати. Під час компіляції `Interface.dll` передається прапорець `/DINTERFACE_EXPORTS`, тому `INTERFACE_API` розгортається в `__declspec(dllexport)`.

- `__declspec(dllimport)` — вказує клієнтському модулю (`Compute.dll`, `MainApp.exe`), що символ імпортується із зовнішньої DLL. Це дозволяє компілятору генерувати ефективніші непрямі виклики через таблицю імпорту (IAT) без зайвих перехідників (thunks).

- Модифікатор `extern "C"` вимикає декорування імен (name mangling) C++, залишаючи ім'я функції в таблиці експорту у незмінному вигляді (`CreateCompute`).



## 3.7. Абстрактний інтерфейс `ICompute`



Інтерфейс `ICompute` оголошений у `Interface/Interface.h` і задає контракт взаємодії між клієнтом (`MainApp.exe`) та реалізацією (`Compute.dll`):



- `virtual void SetData(const std::vector<int>& data) = 0;` — передає вхідний вектор цілих чисел у модуль обчислень і скидає попередній результат.

- `virtual void Run(int threadsCount) = 0;` — запускає обчислювальний алгоритм із заданою кількістю робочих потоків `threadsCount`.

- `virtual long long GetResult() = 0;` — повертає обчислене 64-бітне ціле значення результату.

- `virtual const char* GetVersion() = 0;` — повертає рядок із назвою та версією реалізації.

- `virtual void Release() = 0;` — звільняє екземпляр об'єкта на стороні тієї ж DLL, яка його створила (`delete this;`), запобігаючи конфліктам менеджерів пам'яті (CRT heaps) між модулями.

- `protected: virtual ~ICompute() = default;` — захищений віртуальний деструктор гарантує коректне поліморфне знищення похідного класу через `delete this` у `Release()` і забороняє випадковий прямий виклик `delete ptr` із зовнішнього коду.



# 4. ТЕКСТ ПРОГРАМИ



Нижче наведено точні тексти файлів з поточного каталогу проєкту.



## Файл `Interface/Interface.h`



```h

// Author: Цимбалюк Р. І.
// Interface.h - abstract ICompute interface exported from Interface.dll
#pragma once
#include <vector>

#ifdef INTERFACE_EXPORTS
#define INTERFACE_API __declspec(dllexport)
#else
#define INTERFACE_API __declspec(dllimport)
#endif

#ifdef COMPUTE_EXPORTS
#define COMPUTE_API __declspec(dllexport)
#else
#define COMPUTE_API __declspec(dllimport)
#endif

class ICompute {
public:
    virtual void SetData(const std::vector<int>& data) = 0;
    virtual void Run(int threadsCount) = 0;
    virtual long long GetResult() = 0;
    virtual const char* GetVersion() = 0;
    virtual void Release() = 0;
protected:
    virtual ~ICompute() = default;
};

extern "C" COMPUTE_API ICompute* CreateCompute();
extern "C" INTERFACE_API const char* GetInterfaceVersion();
// END

```



## Файл `Interface/Interface.cpp`



```cpp

// Author: Цимбалюк Р. І.
// Interface.cpp
#include "Interface.h"
extern "C" INTERFACE_API const char* GetInterfaceVersion() {
    return "Interface 1.0";
}
// End of file: Interface.cpp

```



## Файл `Compute/Compute.h`



```h

// Author: Цимбалюк Р. І.
// Compute.h
#pragma once
#include "../Interface/Interface.h"
#include <vector>
#include <thread>

class Compute : public ICompute {
private:
    std::vector<int> data;
    long long result = 0;
    int threads = 1;
public:
    void SetData(const std::vector<int>& d) override;
    void Run(int threadsCount) override;
    long long GetResult() override;
    const char* GetVersion() override;
    void Release() override { delete this; }
};

extern "C" __declspec(dllexport) ICompute* CreateCompute();
// END

```



## Файл `Compute/Compute.cpp`



```cpp

// File: Compute.cpp
// Implements parallel sorting and the interface factory exported by Compute.dll.
// Author: Цимбалюк Р. І.
#include "Compute.h"
#include <algorithm>
#include <cstdlib>
#include <thread>

void Compute::SetData(const std::vector<int>& input) {
  data = input;
  result = 0;
}

static int CompareInt(const void* left, const void* right) {
  const int a = *static_cast<const int*>(left);
  const int b = *static_cast<const int*>(right);
  return (a > b) - (a < b);
}

void Compute::Run(int threadsCount) {
  if (data.empty()) { result = 0; return; }
  if (threadsCount < 1) threadsCount = 1;
  if (threadsCount > static_cast<int>(data.size())) threadsCount = static_cast<int>(data.size());
  threads = threadsCount;

  // Additional memory workload, sorted with the C runtime qsort implementation.
  std::vector<int> load(data.size() * 4);
  for (size_t i = 0; i < load.size(); ++i) load[i] = static_cast<int>((i * 7919u) % 100003u);
  qsort(load.data(), load.size(), sizeof(int), CompareInt);

  std::vector<size_t> bounds(static_cast<size_t>(threadsCount) + 1);
  for (int i = 0; i <= threadsCount; ++i) bounds[static_cast<size_t>(i)] = data.size() * static_cast<size_t>(i) / static_cast<size_t>(threadsCount);
  std::vector<std::thread> workers;
  workers.reserve(static_cast<size_t>(threadsCount));
  for (int i = 0; i < threadsCount; ++i) {
    const size_t begin = bounds[static_cast<size_t>(i)];
    const size_t end = bounds[static_cast<size_t>(i + 1)];
    workers.emplace_back([this, begin, end]() { std::sort(data.begin() + begin, data.begin() + end); });
  }
  for (auto& worker : workers) worker.join();

  // Merge the sorted segments so GetResult() describes a fully sorted array.
  for (int stride = 1; stride < threadsCount; stride *= 2) {
    for (int first = 0; first < threadsCount; first += stride * 2) {
      const int middleIndex = first + stride;
      if (middleIndex >= threadsCount) continue;
      const int endIndex = std::min(first + stride * 2, threadsCount);
      std::inplace_merge(data.begin() + bounds[static_cast<size_t>(first)],
        data.begin() + bounds[static_cast<size_t>(middleIndex)],
        data.begin() + bounds[static_cast<size_t>(endIndex)]);
    }
  }

  long long sum = 0;
  for (int value : data) sum += value;
  result = sum;
}

long long Compute::GetResult() { return result; }
const char* Compute::GetVersion() { return "Compute 1.1"; }

extern "C" COMPUTE_API ICompute* CreateCompute() {
  return new Compute();
}
// End of file: Compute.cpp

```



## Файл `MainApp/main.cpp`



```cpp

// File: main.cpp
// Dynamically loads Compute.dll and measures sorting time and working-set size.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "../Interface/Interface.h"
#pragma comment(lib, "psapi.lib")

typedef ICompute* (*CreateCompute_t)();

static std::wstring ExecutableDirectory() {
  wchar_t path[MAX_PATH] = {};
  const DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
  if (length == 0 || length >= MAX_PATH) return L".";
  std::wstring result(path, length);
  const size_t slash = result.find_last_of(L"\\/");
  return slash == std::wstring::npos ? L"." : result.substr(0, slash);
}

static bool ReadWorkingSet(SIZE_T& bytes) {
  PROCESS_MEMORY_COUNTERS counters = {};
  counters.cb = sizeof(counters);
  if (!GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) return false;
  bytes = counters.WorkingSetSize;
  return true;
}

int main(int argc, char** argv) {
  if (argc < 2 || std::string(argv[1]) != "--run") {
    std::cout << "Usage: MainApp.exe --run [results.csv]\n";
    return 2;
  }
  const std::string csvPath = argc > 2 ? argv[2] : "results.csv";
  const std::wstring dllPath = ExecutableDirectory() + L"\\Compute.dll";

  HMODULE hCompute = GetModuleHandleW(L"Compute.dll");
  const bool alreadyLoaded = hCompute != NULL;
  if (!hCompute) hCompute = LoadLibraryW(dllPath.c_str());
  if (!hCompute) { std::cerr << "LoadLibraryW failed: " << GetLastError() << "\n"; return 1; }

  auto createCompute = reinterpret_cast<CreateCompute_t>(GetProcAddress(hCompute, "CreateCompute"));
  if (!createCompute) {
    std::cerr << "GetProcAddress failed: " << GetLastError() << "\n";
    if (!alreadyLoaded) FreeLibrary(hCompute);
    return 1;
  }
  std::ofstream csv(csvPath, std::ios::trunc);
  if (!csv) {
    std::cerr << "Cannot open output CSV: " << csvPath << "\n";
    if (!alreadyLoaded) FreeLibrary(hCompute);
    return 1;
  }
  csv << "size,threads,repeat,time_ms,working_set_before_bytes,working_set_after_bytes,result\n";

  const std::vector<size_t> sizes = { 100000, 500000, 1000000 };
  const std::vector<int> threadCounts = { 1, 2, 4, 8 };
  constexpr int repetitions = 3;
  std::mt19937 generator(20261201u);
  std::uniform_int_distribution<int> distribution(0, 1000000);

  for (size_t size : sizes) {
    std::vector<int> input(size);
    for (int& value : input) value = distribution(generator);
    for (int threadCount : threadCounts) {
      for (int repeat = 1; repeat <= repetitions; ++repeat) {
        ICompute* compute = createCompute();
        if (!compute) { std::cerr << "CreateCompute returned null\n"; csv.close(); if (!alreadyLoaded) FreeLibrary(hCompute); return 1; }
        compute->SetData(input);
        SIZE_T before = 0, after = 0;
        if (!ReadWorkingSet(before)) {
          std::cerr << "GetProcessMemoryInfo failed before Run: " << GetLastError() << "\n";
          compute->Release(); csv.close(); if (!alreadyLoaded) FreeLibrary(hCompute); return 1;
        }
        const auto start = std::chrono::steady_clock::now();
        compute->Run(threadCount);
        const auto finish = std::chrono::steady_clock::now();
        if (!ReadWorkingSet(after)) {
          std::cerr << "GetProcessMemoryInfo failed after Run: " << GetLastError() << "\n";
          compute->Release(); csv.close(); if (!alreadyLoaded) FreeLibrary(hCompute); return 1;
        }
        const double milliseconds = std::chrono::duration<double, std::milli>(finish - start).count();
        const long long result = compute->GetResult();
        csv << size << ',' << threadCount << ',' << repeat << ',' << milliseconds << ','
            << before << ',' << after << ',' << result << '\n';
        std::cout << "size=" << size << " threads=" << threadCount << " repeat=" << repeat
                  << " time_ms=" << milliseconds << " working_set=" << before << "->" << after
                  << " result=" << result << '\n';
        compute->Release();
      }
    }
  }
  csv.close();
  if (!alreadyLoaded && !FreeLibrary(hCompute)) {
    std::cerr << "FreeLibrary failed: " << GetLastError() << "\n";
    return 1;
  }
  std::cout << "Benchmark data saved to " << csvPath << "\n";
  return 0;
}
// End of file: main.cpp

```



## Файл `build.bat`



```bat

@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where g++.exe >nul 2>&1 || (echo GCC not found. Set MINGW_BIN.& exit /b 1)
if not exist Interface mkdir Interface
if not exist Compute mkdir Compute
if not exist MainApp mkdir MainApp
g++.exe -std=c++17 -Wall -Wextra -DINTERFACE_EXPORTS -shared Interface\Interface.cpp -o Interface\Interface.dll -Wl,--out-implib,Interface\libInterface.dll.a
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra -DCOMPUTE_EXPORTS -shared Compute\Compute.cpp -o Compute\Compute.dll -Wl,--out-implib,Compute\libCompute.dll.a
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra MainApp\main.cpp -o MainApp\MainApp.exe -IInterface -LInterface -lInterface -lpsapi
if errorlevel 1 exit /b 1
copy /Y Interface\Interface.dll MainApp\Interface.dll >nul
copy /Y Compute\Compute.dll MainApp\Compute.dll >nul
echo Build completed. Run from this directory: MainApp\MainApp.exe --run results\benchmark.csv
endlocal
exit /b 0
REM End of file: build.bat

```



# 5. АНАЛІЗ РЕСУРСІВ ТА РЕЗУЛЬТАТИ ЕКСПЕРИМЕНТІВ


У MainApp/results/benchmark.csv збережено попередній набір із 36 вимірювань. Для перевірки результат повторно виконано з CSV screenshots/benchmark-verification.csv: 36 рядків даних — 3 розміри, 4 кількості потоків, 3 повтори. Процес завершився з кодом 0. Зведення нижче є знімком вікна з результатом цього запуску; числові дані наведені у CSV.

![Зведення фактичного benchmark-запуску](screenshots/benchmark-summary-live.png)

Файли вимірювань: [основний benchmark](MainApp/results/benchmark.csv) та [контрольний запуск](screenshots/benchmark-verification.csv).

# 6. ВИСНОВКИ

Реалізовано DLL, динамічне завантаження та benchmark. Зібраний застосунок виконав 36 вимірювань у контрольному запуску (3 розміри, 4 конфігурації потоків, 3 повтори); CSV збережено у звіті. Числові значення слід оцінювати за CSV.

Посилання на GitHub: https://github.com/RuslanTsri/StMP





---
