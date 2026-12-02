# 1. ТЕОРЕТИЧНІ ВІДОМОСТІ





## 1.1. Пакетні файли Windows (Batch / CMD)





**Пакетний файл (batch-файл)** — це текстовий сценарій із розширенням `.bat` або `.cmd`, який містить послідовність команд інтерпретатора `cmd.exe` для автоматизації системного адміністрування Windows.





Основні синтаксичні конструкції Batch/CMD:


- **Придушення луни:** `@echo off` вимикає виведення самих команд у консоль; `REM` позначає коментар.


- **Аргументи командного рядка:** `%0` (шлях до скрипта), `%1`..`%9` (аргументи), модифікатори `%~1` (зняття лапок), `%~f0` (повний шлях), `%~dp0` (диск і каталог), `%~nx0` (ім'я та розширення).


- **Змінні середовища:** оголошуються через `set "VAR=значення"`, розгортаються як `%VAR%` або `!VAR!` (за умови `setlocal EnableDelayedExpansion`, що критично всередині блоків `(...)` та циклів `FOR`).


- **Умовні оператори:** `IF EXIST`, `IF DEFINED`, `IF ERRORLEVEL N` (перевіряє код повернення `>= N`), `IF /I` (регістронезалежне порівняння). Оператори порівняння чисел: `EQU` (`==`), `NEQ` (`!=`), `LSS` (`<`), `LEQ` (`<=`), `GTR` (`>`), `GEQ` (`>=`).


- **Цикли:** `FOR %%F IN (набір) DO ...` для перебору файлів за маскою та `FOR /F "опції" %%A IN (...) DO ...` для построчного розбору файлів і виводу команд.


- **Перенаправлення потоків:** `>` (перезапис файлу, `stdout`), `>>` (дозапис у кінець), `2>&1` (об'єднання `stderr` зі `stdout`), `>nul 2>&1` (приглушення виводу), `|` (конвеєр).


- **Підпрограми:** `call :мітка арг1 арг2` із завершенням через `exit /b код`.





## 1.2. Системні зовнішні команди та PowerShell у batch-файлах





Для адміністрування ОС Windows у сценаріях застосовуються зовнішні утиліти:


- `tasklist` / `taskkill` — моніторинг та примусове завершення процесів;


- `ping` / `nslookup` — перевірка мережевої доступності вузлів та роботи DNS;


- `net view` / `arp` — виявлення хостів у локальній мережі;


- `shutdown` — локальне або віддалене вимкнення/перезавантаження ПК;


- `wmic` / `systeminfo` — отримання відомостей про диски та конфігурацію системи;


- `forfiles` — пакетна обробка файлів із фільтрацією за датою;


- `schtasks` — створення та керування завданнями Планувальника завдань.





Інтеграція **PowerShell** (`powershell -NoProfile -Command "..."`) розширює можливості CMD: дозволяє форматувати дати (`Get-Date`), створювати ZIP-архіви (`Compress-Archive`), отримувати дані про диски (`Get-PSDrive`, `Get-CimInstance Win32_LogicalDisk`) та надсилати пошту (`Send-MailMessage`).





## 1.3. NTP, архівація та перевірка дисків





- **NTP та синхронізація часу:** служба часу Windows (`W32Time`) синхронізує системний годинник за командою `w32tm /resync` (застаріла альтернатива — `net time /set`).


- **Архівація:** у сучасних версіях Windows використовується PowerShell-командлет `Compress-Archive` (або зовнішні архіватори 7-Zip, WinRAR, а також системні засоби стиснення `compact` / `makecab`).


- **Перевірка дисків:** виконується через `wmic logicaldisk get caption,freespace,size` або через PowerShell `Get-PSDrive -PSProvider FileSystem` / `Get-CimInstance Win32_LogicalDisk`.





---





# 2. ПРИЗНАЧЕННЯ І СТРУКТУРА ПРОГРАМИ





Сценарій `src/lab2.cmd` автоматизує 16 кроків системного адміністрування відповідно до завдання лабораторної роботи та приймає 6 обов'язкових аргументів командного рядка:





| Аргумент | Змінна у скрипті | Призначення |


| --- | --- | --- |


| `%1` | `LOGFILE` | Назва або шлях до log-файлу |


| `%2` | `WORKDIR` | Шлях до каталогу з файлами для регулярного архівування |


| `%3` | `PROC_NAME` | Назва процесу, який потрібно завершити |


| `%4` | `ARCHIVE_DIR` | Шлях до каталогу призначення для створених ZIP-архівів |


| `%5` | `TARGET_IP` | IP-адреса віддаленого комп'ютера для перевірки та вимкнення |


| `%6` | `MAX_LOG_KB` | Максимально допустимий розмір log-файлу (у кілобайтах) |





Для безпечного тестування впроваджено режим захисту: деструктивні операції (створення відсутніх каталогів, `w32tm /resync`, `taskkill`, `del`, `Compress-Archive`, `forfiles`, `shutdown`, `schtasks /Create`) виконуються лише за умови `LAB2_ALLOW_DESTRUCTIVE=1`. За замовчуванням скрипт працює у режимі `dry-run / log-only`.





Додатково реалізовано:


- `src/lab2.ts` — TypeScript/Node CLI-обгортка, яка валідує аргументи (зокрема формат IPv4 та додатність `MAX_LOG_KB`), друкує план виконання і запускає `lab2.cmd` через `spawnSync` лише при наявності прапорця `--execute`;


- `input/ipon.txt` — список IP-адрес для перевірки доступності на кроці 12.





## 2.1. Глобальні змінні сценарію `lab2.cmd`





Оскільки пакетний файл використовує `setlocal EnableExtensions EnableDelayedExpansion`, усі змінні мають область видимості в межах поточного сеансу скрипта:


- `SCRIPT_NAME`, `SCRIPT_DIR` — ім'я файлу скрипта та каталог його розташування;


- `EXIT_CODE` — підсумковий код повернення скрипта (`0` при успішному виконанні);


- `DESTRUCTIVE` — прапорець режиму виконання (`1` — реальні дії, `0` — безпечний режим `dry-run`);


- `LOGFILE`, `WORKDIR`, `PROC_NAME`, `ARCHIVE_DIR`, `TARGET_IP`, `MAX_LOG_KB` — вхідні параметри `%~1`..`%~6`;


- `LOGDIR`, `TS`, `ARCHIVE_NAME`, `ARCHIVE_PATH`, `YESTERDAY`, `FOUND_PREV` — службові змінні для шляхів та формування імен архівів;


- `IPON_FILE`, `IP_ITEM`, `LOG_SIZE_BYTES`, `LOG_SIZE_KB`, `SYS_TS`, `SYSINFO_FILE`, `TASK_NAME`, `TASK_TIME`, `TASK_CMD` — змінні перевірки мережі, розміру логу, звіту `systeminfo` та планувальника.





---





# 3. ПОВНІ ТЕКСТИ ПРОГРАМ





Нижче наведено точні тексти файлів з поточного каталогу проєкту.





## Файл `src/lab2.cmd`





```cmd


@echo off


REM Автор: Цимбалюк Р. І.


REM Лабораторна робота №2: Розробка командних сценаріїв (Batch / CMD)


REM Призначення: автоматизація адміністрування Windows за методичкою (кроки 1-16).


REM Запуск: lab2.cmd <log> <dir> <process> <archiveDir> <ip> <maxLogKb>


REM Приклад: lab2.cmd lab.log d:\baza xx.exe d:\archive 192.168.1.2 500


REM Безпека: деструктивні дії виконуються лише при LAB2_ALLOW_DESTRUCTIVE=1.


REM За замовчуванням скрипт працює у режимі dry-run/log-only для небезпечних операцій.





setlocal EnableExtensions EnableDelayedExpansion





REM ===== НАЛАШТУВАННЯ ТА АРГУМЕНТИ =====


set "SCRIPT_NAME=%~nx0"


set "SCRIPT_DIR=%~dp0"


if "%SCRIPT_DIR:~-1%"=="\" set "SCRIPT_DIR=%SCRIPT_DIR:~0,-1%"


set "EXIT_CODE=0"


set "DESTRUCTIVE=%LAB2_ALLOW_DESTRUCTIVE%"


if /I not "%DESTRUCTIVE%"=="1" set "DESTRUCTIVE=0"





if "%~6"=="" goto :usage


if not "%~7"=="" goto :usage





set "LOGFILE=%~1"


set "WORKDIR=%~2"


set "PROC_NAME=%~3"


set "ARCHIVE_DIR=%~4"


set "TARGET_IP=%~5"


set "MAX_LOG_KB=%~6"





REM Перевірка числового параметра розміру логу


for /f "delims=0123456789" %%A in ("%MAX_LOG_KB%") do (


  echo [ERROR] Параметр 6 має бути цілим числом KB: "%MAX_LOG_KB%"


  exit /b 2


)


if %MAX_LOG_KB% LEQ 0 (


  echo [ERROR] Параметр 6 має бути більшим за 0.


  exit /b 2


)





REM Визначення каталогу для log-файлу


for %%I in ("%LOGFILE%") do set "LOGDIR=%%~dpI"


if defined LOGDIR (


  if not exist "%LOGDIR%" mkdir "%LOGDIR%" >nul 2>&1


)





REM ===== КРОК 1: СТВОРЕННЯ/ІНІЦІАЛІЗАЦІЯ LOG-ФАЙЛУ =====


if not exist "%LOGFILE%" (


  type nul > "%LOGFILE%"


  call :log "INFO" "Створено log-файл: %LOGFILE%"


) else (


  call :log "INFO" "Використовується існуючий log-файл: %LOGFILE%"


)


call :log "INFO" "=== Запуск %SCRIPT_NAME% ==="


call :log "INFO" "Дата/час запуску: %date% %time%"


call :log "INFO" "Користувач: %USERNAME%  Комп'ютер: %COMPUTERNAME%"


call :log "INFO" "Аргументи: log=%LOGFILE%; dir=%WORKDIR%; process=%PROC_NAME%; archiveDir=%ARCHIVE_DIR%; ip=%TARGET_IP%; maxLogKb=%MAX_LOG_KB%"


if "%DESTRUCTIVE%"=="1" (


  call :log "WARN" "LAB2_ALLOW_DESTRUCTIVE=1: деструктивні операції ДОЗВОЛЕНО."


) else (


  call :log "INFO" "Режим безпеки: деструктивні операції у dry-run/log-only."


)





REM Перевірка/створення робочих каталогів


if not exist "%WORKDIR%" (


  call :log "WARN" "Каталог параметра 2 не існує: %WORKDIR%"


  if "%DESTRUCTIVE%"=="1" (


    mkdir "%WORKDIR%" >nul 2>&1


    if errorlevel 1 (


      call :log "ERROR" "Не вдалося створити каталог: %WORKDIR%"


    ) else (


      call :log "INFO" "Створено каталог: %WORKDIR%"


    )


  ) else (


    call :log "DRYRUN" "Було б створено каталог: %WORKDIR%"


  )


)


if not exist "%ARCHIVE_DIR%" (


  call :log "WARN" "Каталог архівів не існує: %ARCHIVE_DIR%"


  if "%DESTRUCTIVE%"=="1" (


    mkdir "%ARCHIVE_DIR%" >nul 2>&1


    if errorlevel 1 (


      call :log "ERROR" "Не вдалося створити каталог архівів: %ARCHIVE_DIR%"


    ) else (


      call :log "INFO" "Створено каталог архівів: %ARCHIVE_DIR%"


    )


  ) else (


    call :log "DRYRUN" "Було б створено каталог архівів: %ARCHIVE_DIR%"


  )


)





REM ===== КРОК 2: СИНХРОНІЗАЦІЯ ЧАСУ З NTP =====


call :log "STEP" "Крок 2: Синхронізація часу з NTP-сервером"


call :log "INFO" "Поточний системний час: %date% %time%"


where w32tm >nul 2>&1


if errorlevel 1 (


  call :log "WARN" "Команда w32tm недоступна. Альтернатива: net time /set (застаріла)."


) else (


  if "%DESTRUCTIVE%"=="1" (


    call :log "CMD" "w32tm /resync"


    w32tm /resync >>"%LOGFILE%" 2>&1


    if errorlevel 1 (


      call :log "ERROR" "Синхронізація часу не виконана. Код помилки: !errorlevel!"


    ) else (


      call :log "INFO" "Синхронізацію часу виконано успішно."


    )


  ) else (


    call :log "DRYRUN" "Було б виконано: w32tm /resync"


    call :log "INFO" "Альтернативна команда: net time /set (потребує відповідного середовища)."


  )


)


call :log "INFO" "Час після кроку 2: %date% %time%"





REM ===== КРОК 3: СПИСОК АКТИВНИХ ПРОЦЕСІВ =====


call :log "STEP" "Крок 3: Виведення активних процесів у log"


call :log "CMD" "tasklist"


tasklist >>"%LOGFILE%" 2>&1


if errorlevel 1 (


  call :log "ERROR" "Не вдалося отримати список процесів."


) else (


  call :log "INFO" "Список процесів записано у log."


)





REM ===== КРОК 4: ЗАВЕРШЕННЯ ПРОЦЕСУ ЗА ІМЕНЕМ =====


call :log "STEP" "Крок 4: Завершення процесу %PROC_NAME%"


tasklist /FI "IMAGENAME eq %PROC_NAME%" | find /I "%PROC_NAME%" >nul 2>&1


if errorlevel 1 (


  call :log "INFO" "Процес %PROC_NAME% не знайдено серед активних."


) else (


  call :log "INFO" "Процес %PROC_NAME% знайдено."


  if "%DESTRUCTIVE%"=="1" (


    call :log "CMD" "taskkill /IM %PROC_NAME% /F"


    taskkill /IM "%PROC_NAME%" /F >>"%LOGFILE%" 2>&1


    if errorlevel 1 (


      call :log "ERROR" "Не вдалося завершити процес %PROC_NAME%."


    ) else (


      call :log "INFO" "Процес %PROC_NAME% завершено."


    )


  ) else (


    call :log "DRYRUN" "Було б виконано: taskkill /IM \"%PROC_NAME%\" /F"


  )


)





REM ===== КРОК 5: ВИДАЛЕННЯ .TMP ТА temp* =====


call :log "STEP" "Крок 5: Видалення .TMP та temp* у %WORKDIR%"


if exist "%WORKDIR%\" (


  call :delete_pattern "%WORKDIR%" "*.tmp" "файли .TMP"


  call :delete_pattern "%WORKDIR%" "temp*" "файли temp*"


) else (


  call :log "WARN" "Каталог %WORKDIR% недоступний; крок 5 пропущено."


)





REM ===== КРОК 6: СТВОРЕННЯ ZIP-АРХІВУ =====


call :log "STEP" "Крок 6: Створення ZIP-архіву каталогу %WORKDIR%"


for /f %%I in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "TS=%%I"


set "ARCHIVE_NAME=%TS%.zip"


set "ARCHIVE_PATH=%ARCHIVE_DIR%\%ARCHIVE_NAME%"


call :log "INFO" "Ім'я архіву: %ARCHIVE_NAME%"


if not exist "%WORKDIR%\" (


  call :log "ERROR" "Немає каталогу для архівації: %WORKDIR%"


) else if not exist "%ARCHIVE_DIR%\" (


  call :log "ERROR" "Немає каталогу призначення для архіву: %ARCHIVE_DIR%"


) else (


  if "%DESTRUCTIVE%"=="1" (


    call :log "CMD" "PowerShell Compress-Archive"


    powershell -NoProfile -Command "Compress-Archive -Path '%WORKDIR%\*' -DestinationPath '%ARCHIVE_PATH%' -Force" >>"%LOGFILE%" 2>&1


    if errorlevel 1 (


      call :log "ERROR" "Не вдалося створити архів %ARCHIVE_PATH%"


    ) else (


      call :log "INFO" "Архів створено: %ARCHIVE_PATH%"


    )


  ) else (


    call :log "DRYRUN" "Було б створено архів: %ARCHIVE_PATH%"


    call :log "INFO" "Команда: powershell -NoProfile -Command \"Compress-Archive -Path '%WORKDIR%\*' -DestinationPath '%ARCHIVE_PATH%' -Force\""


  )


)





REM ===== КРОК 7: ПЕРЕВІРКА Наявності АРХІВУ ЗА ПОПЕРЕДНІЙ ДЕНЬ =====


call :log "STEP" "Крок 7: Перевірка архіву за попередній день"


for /f %%I in ('powershell -NoProfile -Command "(Get-Date).AddDays(-1).ToString('yyyyMMdd')"') do set "YESTERDAY=%%I"


call :log "INFO" "Шаблон попереднього дня: %YESTERDAY%-*.zip"


set "FOUND_PREV=0"


for %%F in ("%ARCHIVE_DIR%\%YESTERDAY%-*.zip") do (


  if exist "%%~fF" set "FOUND_PREV=1"


)


if "%FOUND_PREV%"=="1" (


  call :log "INFO" "Архів за попередній день знайдено."


  for %%F in ("%ARCHIVE_DIR%\%YESTERDAY%-*.zip") do call :log "INFO" "Знайдено: %%~nxF"


) else (


  call :log "WARN" "Архів за попередній день не знайдено."


  call :notify "Відсутній архів за попередній день %YESTERDAY% у %ARCHIVE_DIR%"


)





REM ===== КРОК 8: ВИДАЛЕННЯ АРХІВІВ СТАРШИХ 30 ДНІВ =====


call :log "STEP" "Крок 8: Видалення ZIP-архівів старших 30 днів у %ARCHIVE_DIR%"


if exist "%ARCHIVE_DIR%\" (


  set "OLD_FOUND=0"


  set "OLD_REMAINING=0"


  set "OLD_DELETED=0"


  for /f "delims=" %%F in ('forfiles /P "%ARCHIVE_DIR%" /M *.zip /D -30 /C "cmd /c echo @path" 2^>nul') do set /a OLD_FOUND+=1


  if "%DESTRUCTIVE%"=="1" (


    call :log "CMD" "forfiles /P \"%ARCHIVE_DIR%\" /M *.zip /D -30 /C \"cmd /c del /q @path\""


    forfiles /P "%ARCHIVE_DIR%" /M *.zip /D -30 /C "cmd /c del /q @path" >>"%LOGFILE%" 2>&1


    for /f "delims=" %%F in ('forfiles /P "%ARCHIVE_DIR%" /M *.zip /D -30 /C "cmd /c echo @path" 2^>nul') do set /a OLD_REMAINING+=1


    set /a OLD_DELETED=OLD_FOUND-OLD_REMAINING


  ) else (


    call :log "DRYRUN" "Було б виконано: forfiles /P \"%ARCHIVE_DIR%\" /M *.zip /D -30 /C \"cmd /c del /q @path\""


  )


  call :log "INFO" "Архівів старше 30 днів знайдено: !OLD_FOUND!; видалено: !OLD_DELETED!."


) else (


  call :log "WARN" "Каталог архівів недоступний; крок 8 пропущено."


)





REM ===== КРОК 9: ПЕРЕВІРКА ІНТЕРНЕТУ =====


call :log "STEP" "Крок 9: Перевірка доступу до Internet"


call :log "CMD" "ping -n 2 8.8.8.8"


ping -n 2 8.8.8.8 >>"%LOGFILE%" 2>&1


if errorlevel 1 (


  call :log "WARN" "Ping 8.8.8.8 неуспішний. Перевіряємо DNS через nslookup."


  call :log "CMD" "nslookup microsoft.com"


  nslookup microsoft.com >>"%LOGFILE%" 2>&1


  if errorlevel 1 (


    call :log "ERROR" "Доступ до Internet не підтверджено."


  ) else (


    call :log "INFO" "DNS працює, але ICMP може бути обмежений."


  )


) else (


  call :log "INFO" "Доступ до Internet підтверджено (ping 8.8.8.8)."


)





REM ===== КРОК 10: ПЕРЕВІРКА ВІДДАЛЕНОГО КОМП'ЮТЕРА ТА SHUTDOWN =====


call :log "STEP" "Крок 10: Перевірка доступності %TARGET_IP% та віддалене вимкнення"


ping -n 1 -w 1000 "%TARGET_IP%" >nul 2>&1


if errorlevel 1 (


  call :log "INFO" "Віддалений комп'ютер %TARGET_IP% недоступний."


) else (


  call :log "WARN" "Віддалений комп'ютер %TARGET_IP% доступний."


  if "%DESTRUCTIVE%"=="1" (


    call :log "CMD" "shutdown /m \\%TARGET_IP% /s /t 0"


    shutdown /m "\\%TARGET_IP%" /s /t 0 >>"%LOGFILE%" 2>&1


    if errorlevel 1 (


      call :log "ERROR" "Не вдалося виконати віддалене вимкнення %TARGET_IP%."


    ) else (


      call :log "INFO" "Команду віддаленого вимкнення надіслано: %TARGET_IP%."


    )


  ) else (


    call :log "DRYRUN" "Було б виконано: shutdown /m \\%TARGET_IP% /s /t 0"


  )


)





REM ===== КРОК 11: СПИСОК КОМП'ЮТЕРІВ У МЕРЕЖІ =====


call :log "STEP" "Крок 11: Отримання списку комп'ютерів у мережі"


call :log "CMD" "net view"


net view >>"%LOGFILE%" 2>&1


if errorlevel 1 call :log "WARN" "net view завершився з помилкою або не повернув дані."


call :log "CMD" "arp -a"


arp -a >>"%LOGFILE%" 2>&1


if errorlevel 1 call :log "WARN" "arp -a завершився з помилкою."





REM ===== КРОК 12: ПЕРЕВІРКА IP З ipon.txt =====


call :log "STEP" "Крок 12: Перевірка IP-адрес з ipon.txt"


set "IPON_FILE=%SCRIPT_DIR%\..\input\ipon.txt"


if not exist "%IPON_FILE%" set "IPON_FILE=%CD%\input\ipon.txt"


if not exist "%IPON_FILE%" set "IPON_FILE=%CD%\ipon.txt"


if exist "%IPON_FILE%" (


  call :log "INFO" "Використовується файл: %IPON_FILE%"


  for /f "usebackq tokens=* delims=" %%A in ("%IPON_FILE%") do (


    set "IP_ITEM=%%A"


    if defined IP_ITEM (


      call :trim IP_ITEM


      if defined IP_ITEM (


        echo !IP_ITEM! | findstr /B "#" >nul 2>&1


        if errorlevel 1 (


          ping -n 1 -w 1000 "!IP_ITEM!" >nul 2>&1


          if errorlevel 1 (


            call :log "WARN" "IP недоступний: !IP_ITEM!"


            call :notify "Недоступний IP з ipon.txt: !IP_ITEM!"


          ) else (


            call :log "INFO" "IP доступний: !IP_ITEM!"


          )


        )


      )


    )


  )


) else (


  call :log "ERROR" "Файл ipon.txt не знайдено."


)





REM ===== КРОК 13: ПЕРЕВІРКА РОЗМІРУ LOG-ФАЙЛУ =====


call :log "STEP" "Крок 13: Перевірка розміру log-файлу"


for %%F in ("%LOGFILE%") do set "LOG_SIZE_BYTES=%%~zF"


if not defined LOG_SIZE_BYTES set "LOG_SIZE_BYTES=0"


set /a LOG_SIZE_KB=(LOG_SIZE_BYTES+1023)/1024


call :log "INFO" "Розмір log-файлу: %LOG_SIZE_BYTES% байт (~%LOG_SIZE_KB% KB), ліміт: %MAX_LOG_KB% KB"


if %LOG_SIZE_KB% GTR %MAX_LOG_KB% (


  call :log "WARN" "Розмір log-файлу перевищує ліміт."


  call :notify "Розмір log-файлу %LOGFILE% перевищує %MAX_LOG_KB% KB"


) else (


  call :log "INFO" "Розмір log-файлу в межах ліміту."


)





REM ===== КРОК 14: ВІЛЬНЕ МІСЦЕ НА ДИСКАХ =====


call :log "STEP" "Крок 14: Інформація про вільне місце на дисках"


call :log "CMD" "wmic logicaldisk get caption,freespace,size"


wmic logicaldisk get caption,freespace,size >>"%LOGFILE%" 2>&1


if errorlevel 1 (


  call :log "WARN" "wmic недоступний, використовую PowerShell Get-PSDrive."


  powershell -NoProfile -Command "Get-PSDrive -PSProvider FileSystem | Select-Object Name,Used,Free,Root | Format-Table -AutoSize" >>"%LOGFILE%" 2>&1


)


call :log "INFO" "Таблиця дисків у мегабайтах:"


powershell -NoProfile -Command "Get-CimInstance Win32_LogicalDisk | Select-Object DeviceID,@{N='FreeMB';E={[math]::Round($_.FreeSpace/1MB,2)}},@{N='SizeMB';E={[math]::Round($_.Size/1MB,2)}} | Format-Table -AutoSize" >>"%LOGFILE%" 2>&1





REM ===== КРОК 15: SYSTEMINFO У ФАЙЛ =====


call :log "STEP" "Крок 15: Збереження systeminfo у файл"


for /f %%I in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "SYS_TS=%%I"


set "SYSINFO_FILE=%SCRIPT_DIR%\..\systeminfo-%SYS_TS%.txt"


call :log "CMD" "systeminfo > %SYSINFO_FILE%"


systeminfo > "%SYSINFO_FILE%" 2>>"%LOGFILE%"


if errorlevel 1 (


  call :log "ERROR" "Не вдалося зберегти systeminfo у %SYSINFO_FILE%"


) else (


  call :log "INFO" "Systeminfo збережено: %SYSINFO_FILE%"


)





REM ===== КРОК 16: ПЛАНУВАЛЬНИК ЗАВДАНЬ =====


call :log "STEP" "Крок 16: Планування запуску скрипта через Task Scheduler"


set "TASK_NAME=Lab2SystemScript"


set "TASK_TIME=09:00"


set "TASK_CMD=schtasks /Create /SC DAILY /TN \"%TASK_NAME%\" /TR \"cmd /c \"\"%~f0\" \"%~1\" \"%~2\" \"%~3\" \"%~4\" \"%~5\" \"%~6\"\"\" /ST %TASK_TIME% /F"


call :log "INFO" "Приклад команди планувальника: %TASK_CMD%"


if "%DESTRUCTIVE%"=="1" (


  call :log "CMD" "%TASK_CMD%"


  schtasks /Create /SC DAILY /TN "%TASK_NAME%" /TR "cmd /c \"%~f0\" \"%~1\" \"%~2\" \"%~3\" \"%~4\" \"%~5\" \"%~6\"" /ST %TASK_TIME% /F >>"%LOGFILE%" 2>&1


  if errorlevel 1 (


    call :log "ERROR" "Не вдалося створити завдання Task Scheduler."


  ) else (


    call :log "INFO" "Завдання Task Scheduler створено/оновлено: %TASK_NAME%"


  )


) else (


  call :log "DRYRUN" "Було б створено завдання Task Scheduler: %TASK_NAME% о %TASK_TIME%"


)





call :log "INFO" "=== Завершення %SCRIPT_NAME%. Код: %EXIT_CODE% ==="


exit /b %EXIT_CODE%





:usage


echo Використання:


echo   %~nx0 ^<logFile^> ^<workDir^> ^<processName^> ^<archiveDir^> ^<remoteIp^> ^<maxLogKb^>


echo Приклад:


echo   %~nx0 lab.log d:\baza xx.exe d:\archive 192.168.1.2 500


exit /b 1





:log


set "LOG_LEVEL=%~1"


set "LOG_MSG=%~2"


set "LOG_TS=%date% %time%"


>>"%LOGFILE%" echo [%LOG_TS%] [%LOG_LEVEL%] %LOG_MSG%


exit /b 0





:trim


setlocal EnableDelayedExpansion


set "VAL=!%~1!"


:trim_left


if defined VAL if "!VAL:~0,1!"==" " set "VAL=!VAL:~1!" & goto :trim_left


:trim_right


if defined VAL if "!VAL:~-1!"==" " set "VAL=!VAL:~0,-1!" & goto :trim_right


endlocal & set "%~1=%VAL%"


exit /b 0





:delete_pattern


set "DEL_DIR=%~1"


set "DEL_PATTERN=%~2"


set "DEL_LABEL=%~3"


call :log "INFO" "Пошук: %DEL_LABEL% (%DEL_PATTERN%) у %DEL_DIR%"


set "DEL_MATCHED=0"


set "DEL_DELETED=0"


for %%F in ("%DEL_DIR%\%DEL_PATTERN%") do (


  if exist "%%~fF" (


    set /a DEL_MATCHED+=1


    if "%DESTRUCTIVE%"=="1" (


      del /f /q "%%~fF" >>"%LOGFILE%" 2>&1


      if errorlevel 1 (


        call :log "ERROR" "Не вдалося видалити: %%~fF"


      ) else (


        set /a DEL_DELETED+=1


        call :log "INFO" "Видалено: %%~fF"


      )


    ) else (


      call :log "DRYRUN" "Було б видалено: %%~fF"


    )


  )


)


call :log "INFO" "Знайдено %DEL_LABEL%: !DEL_MATCHED!; видалено: !DEL_DELETED!."


exit /b 0





:notify


set "NOTE=%~1"


call :log "NOTIFY" "%NOTE%"


if "%DESTRUCTIVE%" neq "1" (


  call :log "DRYRUN" "Email не надіслано: для надсилання запустіть із LAB2_ALLOW_DESTRUCTIVE=1."


  exit /b 0


)


if not defined LAB2_EMAIL_TO (


  call :log "ERROR" "Email не надіслано: задайте LAB2_EMAIL_TO."


  exit /b 1


)


if not defined LAB2_EMAIL_FROM (


  call :log "ERROR" "Email не надіслано: задайте LAB2_EMAIL_FROM."


  exit /b 1


)


if not defined LAB2_SMTP_SERVER (


  call :log "ERROR" "Email не надіслано: задайте LAB2_SMTP_SERVER."


  exit /b 1


)


set "LAB2_NOTIFY_BODY=%NOTE%"


powershell -NoProfile -Command "$p=@{To=$env:LAB2_EMAIL_TO;From=$env:LAB2_EMAIL_FROM;Subject='Lab2 notification';Body=$env:LAB2_NOTIFY_BODY;SmtpServer=$env:LAB2_SMTP_SERVER}; if($env:LAB2_SMTP_PORT){$p.Port=[int]$env:LAB2_SMTP_PORT}; if($env:LAB2_SMTP_USE_SSL -eq '1'){$p.UseSsl=$true}; if($env:LAB2_SMTP_USER){$s=ConvertTo-SecureString $env:LAB2_SMTP_PASSWORD -AsPlainText -Force; $p.Credential=New-Object System.Management.Automation.PSCredential($env:LAB2_SMTP_USER,$s)}; Send-MailMessage @p" >>"%LOGFILE%" 2>&1


if errorlevel 1 (call :log "ERROR" "SMTP-відправлення завершилося помилкою.") else (call :log "INFO" "Email надіслано на %LAB2_EMAIL_TO%.")


exit /b 0





REM ===== КІНЕЦЬ ФАЙЛУ =====


```





## Файл `src/lab2.ts`





```ts


/**

 * Файл: lab2.ts

 * Призначення: TypeScript/Node CLI-обгортка для lab2.cmd.

 * Автор: Цимбалюк Р. І.

 * Використання: npx ts-node src/lab2.ts <log> <dir> <process> <archiveDir> <ip> <maxLogKb> [--execute]

 */

import { spawnSync } from "node:child_process";

import * as path from "node:path";



interface Args {

  logFile: string;

  workDir: string;

  processName: string;

  archiveDir: string;

  remoteIp: string;

  maxLogKb: number;

  execute: boolean;

}



function usage(): never {

  console.error("Використання:");

  console.error("  lab2.ts <logFile> <workDir> <processName> <archiveDir> <remoteIp> <maxLogKb> [--execute]");

  console.error("Приклад:");

  console.error("  lab2.ts lab.log d:\\baza xx.exe d:\\archive 192.168.1.2 500");

  process.exit(1);

}



function validateIp(ip: string): boolean {

  const parts = ip.split(".");

  if (parts.length !== 4) return false;

  return parts.every((p) => /^\d{1,3}$/.test(p) && Number(p) >= 0 && Number(p) <= 255);

}



function parseArgs(argv: string[]): Args {

  const rest = argv.slice(2);

  const execute = rest.includes("--execute");

  const positional = rest.filter((a) => a !== "--execute");

  if (positional.length !== 6) usage();

  const maxLogKb = Number(positional[5]);

  if (!Number.isInteger(maxLogKb) || maxLogKb <= 0) {

    console.error("[ERROR] Параметр 6 має бути додатним цілим числом KB.");

    process.exit(2);

  }

  if (!validateIp(positional[4])) {

    console.error("[ERROR] Параметр 5 має бути коректною IPv4-адресою.");

    process.exit(2);

  }

  return {

    logFile: positional[0],

    workDir: positional[1],

    processName: positional[2],

    archiveDir: positional[3],

    remoteIp: positional[4],

    maxLogKb,

    execute,

  };

}



function printPlan(a: Args): void {

  console.log("=== ПЛАН ВИКОНАННЯ LAB2 ===");

  console.log(`1. Log-файл: ${a.logFile}`);

  console.log(`2. Каталог для архівування: ${a.workDir}`);

  console.log(`3. Процес для завершення: ${a.processName}`);

  console.log(`4. Каталог копіювання архівів: ${a.archiveDir}`);

  console.log(`5. Віддалений IP: ${a.remoteIp}`);

  console.log(`6. Максимальний розмір log: ${a.maxLogKb} KB`);

  console.log("Кроки 1-16 виконуються скриптом src/lab2.cmd.");

  console.log("Деструктивні дії за замовчуванням вимкнені (dry-run).");

  console.log("Для реального виконання встановіть LAB2_ALLOW_DESTRUCTIVE=1 та передайте --execute.");

}



function main(): void {

  const args = parseArgs(process.argv);

  printPlan(args);

  if (!args.execute) {

    console.log("Режим плану: lab2.cmd не запускається. Додайте --execute для запуску.");

    return;

  }

  const cmdPath = path.resolve(__dirname, "lab2.cmd");

  const res = spawnSync("cmd.exe", ["/c", cmdPath, args.logFile, args.workDir, args.processName, args.archiveDir, args.remoteIp, String(args.maxLogKb)], {

    stdio: "inherit",

    env: { ...process.env },

  });

  if (res.error) {

    console.error("[ERROR] Не вдалося запустити lab2.cmd:", res.error.message);

    process.exit(1);

  }

  process.exit(res.status ?? 0);

}



main();



// REM ===== КІНЕЦЬ ФАЙЛУ =====


```





## Файл `input/ipon.txt`





```txt


192.168.1.10

192.168.1.15

192.168.1.100

127.0.0.1

8.8.8.8


```





# 4. ОПИС ВИКОРИСТАНИХ КОМАНД CMD ТА УТИЛІТ WINDOWS





## 4.1. `setlocal` та `endlocal`





**Синтаксис:**


```bat


setlocal [EnableExtensions | DisableExtensions] [EnableDelayedExpansion | DisableDelayedExpansion]


endlocal


```





**Опис:** `setlocal` розпочинає локалізацію змінних середовища у пакетному файлі. Усі зміни змінних після `setlocal` діють до виклику `endlocal` або завершення скрипта.





**Параметри та прапорці:**


- `EnableExtensions` / `DisableExtensions` — вмикає або вимикає розширену обробку команд `cmd.exe` (модифікатори `%~`, розширені оператори `IF`, `FOR /F`).


- `EnableDelayedExpansion` / `DisableDelayedExpansion` — вмикає відкладене розгорнення змінних через `!VAR!` під час виконання, а не під час розбору рядка.





**Повернені значення:** `ERRORLEVEL` не змінюється (при синтаксичній помилці — `1`).





**Особливості:** У `lab2.cmd` використовується на початку скрипта та всередині підпрограми `:trim` (де `endlocal & set "%~1=%VAL%"` повертає оброблене значення у зовнішню область).





## 4.2. `for` (перебір файлів та розбір виводу)





**Синтаксис:**


```bat


for %%вимірна in (набір) do команда


for /f ["опції"] %%вимірна in (джерело) do команда


```





**Опис:** Виконує циклічний перебір файлів за маскою або построчний розбір текстового файлу чи результату виконання команди.





**Параметри та споріднені прапорці:**


- `/f` — розбір рядків із файлу, рядка або команди в одинарних лапках `'команда'`.


- `usebackq` — дозволяє брати шлях до файлу з пробілами у подвійні лапки `"файл"`.


- `tokens=*` та `delims=` — зчитування всього рядка без розбиття за пробілами.


- `/d` — перебір лише каталогів; `/r [шлях]` — рекурсивний обхід підкаталогів; `/l` — числовий лічильник `(початок, крок, кінець)`.


- Модифікатори змінної циклу: `%%~fF` (повний шлях), `%%~dpI` (диск і каталог), `%%~nxF` (ім'я та розширення), `%%~zF` (розмір у байтах).





**Повернені значення:** залежить від команди всередині тіла `DO`.





## 4.3. `tasklist`





**Синтаксис:**


```bat


tasklist [/FI "фільтр"] [/FO {TABLE|LIST|CSV}] [/NH]


```





**Опис:** Відображає перелік активних процесів локальної або віддаленої системи.





**Параметри та прапорці:**


- `/FI "IMAGENAME eq %PROC_NAME%"` — фільтрація за ім'ям виконуваного файлу (інші оператори: `ne`, `gt`, `lt`, фільтри `PID`, `STATUS`, `MEMUSAGE`).


- `/FO` — формат виводу (`TABLE`, `LIST`, `CSV`); `/NH` — без заголовка.





**Повернені значення:** `0` — список отримано успішно; ненульовий код — помилка доступу або параметрів. (Присутність конкретного процесу перевіряється конвеєром `| find /I "%PROC_NAME%"`, що повертає `0`, якщо рядок знайдено, або `1`, якщо ні).





## 4.4. `taskkill`





**Синтаксис:**


```bat


taskkill [/IM ім'я_образу | /PID id_процесу] [/F] [/T]


```





**Опис:** Завершує один або кілька процесів за іменем чи ідентифікатором PID.





**Параметри та прапорці:**


- `/IM "%PROC_NAME%"` — завершення за іменем образу (наприклад, `xx.exe`).


- `/PID` — завершення за числовим PID.


- `/F` — примусове завершення процесу без запиту збереження даних.


- `/T` — завершення дерева процесу разом із дочірніми процесами.





**Повернені значення:** `0` — процес успішно завершено; `128` або `1` — процес не знайдено або недостатньо прав.





## 4.5. `ping` та `nslookup`





**Синтаксис:**


```bat


ping [-n кількість] [-w таймаут_мс] [-l розмір] вузол


nslookup ім'я_домену


```





**Опис:** `ping` надсилає ICMP Echo-запити для перевірки доступності мережевого вузла; `nslookup` перевіряє розв'язання доменних імен через DNS.





**Параметри та прапорці `ping`:**


- `-n 2` / `-n 1` — кількість Echo-запитів (за замовчуванням 4).


- `-w 1000` — час очікування відповіді на кожен запит у мілісекундах.


- `-t` — безперервний пінг; `-4` / `-6` — примусовий вибір IPv4 або IPv6.





**Повернені значення:** `0` — отримано хоча б одну відповідь; `1` — вузол недоступний або помилка DNS.





## 4.6. `shutdown`





**Синтаксис:**


```bat


shutdown [/s | /r | /l | /a] [/m \\комп'ютер] [/t секунди] [/f] [/c "коментар"]


```





**Опис:** Вимикає або перезавантажує локальний чи віддалений комп'ютер у мережі.





**Параметри та прапорці:**


- `/s` — повне вимкнення ПК; `/r` — перезавантаження; `/l` — вихід із сеансу; `/a` — скасування запланованого вимкнення.


- `/m \\%TARGET_IP%` — вказівка віддаленого комп'ютера.


- `/t 0` — затримка перед вимкненням у секундах (`0` — негайно, мається на увазі неявне `/f` при `/t > 0` або миттєве завершення).





**Повернені значення:** `0` — команду прийнято; ненульовий код (наприклад, `5` — відмова в доступі, `53` — мережевий шлях не знайдено).





## 4.7. `forfiles`





**Синтаксис:**


```bat


forfiles [/P шлях] [/M маска] [/D {+|-}днів|дата] [/S] [/C "команда"]


```





**Опис:** Вибирає файли в каталозі за маскою та датою останньої модифікації й виконує над кожним вказану команду.





**Параметри та прапорці:**


- `/P "%ARCHIVE_DIR%"` — стартовий каталог пошуку.


- `/M *.zip` — маска пошуку файлів.


- `/D -30` — файли, змінені 30 або більше днів тому.


- `/S` — рекурсивний пошук у підкаталогах.


- `/C "cmd /c del /q @path"` — команда для кожного знайденого файлу (змінні `@file`, `@path`, `@fsize`, `@fdate`).





**Повернені значення:** `0` — знайдено та оброблено файли; `1` — відповідних файлів не знайдено або помилка шляху.





## 4.8. `w32tm`, `net view`, `arp`, `wmic`, `systeminfo`, `schtasks`





- **`w32tm /resync`** — примусова синхронізація системного часу зі службою NTP. Повертає `0` при успіху, ненульовий код при недоступності сервера або вимкненій службі `W32Time`.


- **`net view`** та **`arp -a`** — виводять список комп'ютерів у робочій групі/домені (SMB/NetBIOS) та таблицю відповідності IP- і MAC-адрес у локальному сегменті.


- **`wmic logicaldisk get caption,freespace,size`** — запитує через WMI перелік логічних дисків, вільний і загальний обсяг у байтах. Якщо `wmic` відсутній у новіших збірках Windows 11, скрипт автоматично перемикається на `PowerShell Get-PSDrive` та `Get-CimInstance Win32_LogicalDisk`.


- **`systeminfo > файл`** — збирає повну конфігурацію ОС, процесора, пам'яті, оновлень та мережевих адаптерів у текстовий файл `systeminfo-YYYYMMDD-HHMMSS.txt`.


- **`schtasks /Create /SC DAILY /TN "..." /TR "..." /ST 09:00 /F`** — створює щоденне завдання у Планувальнику завдань Windows (`/SC` — розклад: `DAILY`, `WEEKLY`, `HOURLY`, `ONCE`; `/F` — перезапис існуючого завдання без підтвердження).





## 4.9. Команди копіювання та стиснення (`Compress-Archive`, `xcopy`, `compact`, `makecab`)





У скрипті для створення ZIP-архівів безпосередньо в каталозі призначення використовується командлет PowerShell:


```powershell


Compress-Archive -Path '<WORKDIR>\*' -DestinationPath '<ARCHIVE_PATH>' -Force


```


де `-Path` задає вхідні файли, `-DestinationPath` — шлях до `.zip`, а `-Force` дозволяє перезапис існуючого архіву.





Додатково в екосистемі Windows CMD для копіювання та стиснення файлів застосовуються вбудовані утиліти:


- **`xcopy джерело призначення [/E] [/Y] [/I] [/D]`** — розширене копіювання файлів і дерев каталогів (`/E` — включно з порожніми підкаталогами, `/Y` — без запиту перезапису, `/I` — вважати призначення каталогом, `/D` — копіювати лише новіші файли). Повертає `0` при успіху, `1` — файли не знайдено, `4` — помилка ініціалізації/диска.


- **`compact [/C | /U] [/S:каталог] [/I] [/Q] [файл]`** — керує прозорим NTFS-стисненням файлів і папок на диску (`/C` — стиснути, `/U` — розпакувати, `/S` — рекурсивно, `/I` — продовжувати при помилках).


- **`makecab джерело призначення.cab`** — пакує файли у формат Microsoft Cabinet (`.cab`) зі стисненням LZX або MSZIP для архівного зберігання та розповсюдження.





---





# 5. ПРИКЛАД ЗАПУСКУ ТА ФРАГМЕНТ LOG-ФАЙЛУ




Виконано локальний безпечний прогін lab2.cmd без LAB2_ALLOW_DESTRUCTIVE. Використано окрему теку lab2/run-scratch-safe і тестову адресу 203.0.113.1 з документаційного діапазону. Процес завершився з кодом 0; у scratch створено журнал запуску та звіт systeminfo.



Цей прогін не надсилав електронні листи, не змінював час, не завершував сторонні процеси, не вимикав комп'ютер, не створював заплановане завдання і не архівував/видаляв робочі файли. Вивід CMD-журналу містить некоректно відображені кириличні символи через кодування консолі; це обмеження збереженого сирого логу.



![Зведення безпечного локального запуску](screenshots/dry-run-summary.png)



# 6. ПЛАНУВАЛЬНИК ЗАВДАНЬ





Для автоматичного щоденного запуску скрипта о `09:00` використовується утиліта `schtasks`:





```bat


schtasks /Create /SC DAILY /TN "Lab2SystemScript" /TR "cmd /c \"C:\path\lab2.cmd\" \"lab.log\" \"d:\baza\" \"xx.exe\" \"d:\archive\" \"192.168.1.2\" \"500\"" /ST 09:00 /F


```





При виконанні скрипта з `LAB2_ALLOW_DESTRUCTIVE=1` завдання автоматично реєструється у Планувальнику завдань Windows (`Task Scheduler`) під іменем `Lab2SystemScript`.





---





# 7. РЕЗУЛЬТАТИ ТА АНАЛІЗ



Підтверджено лише локальний прогін із вимкненими деструктивними діями: код завершення 0, створені журнал і звіт системної інформації в окремій scratch-теці. Зовнішня доступність адреси не вважалася успішною перевіркою мережі, а дії з листами, часом, процесами, архівацією, планувальником і віддаленим вимкненням не виконувались. Повний поведінковий тест цих команд потребує окремого безпечного середовища та не входить у зафіксовані результати.

# 8. ВИСНОВКИ

Розроблено командний сценарій із захищеним dry-run та TypeScript-обгорткою. Безпечний локальний запуск у scratch завершився кодом 0 і створив журнал та звіт systeminfo. Зовнішні й потенційно руйнівні команди фактично не виконувалися; кодування кирилиці у сирому CMD-журналі потребує виправлення.


Посилання на GitHub: https://github.com/RuslanTsri/StMP

---
