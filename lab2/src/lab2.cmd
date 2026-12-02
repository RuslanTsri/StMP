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
