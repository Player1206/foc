@echo off
setlocal

for %%I in ("%~dp0..\..\..\..") do set "PROJECT_ROOT=%%~fI"
set "TOOL_DIR=%PROJECT_ROOT%\Tools\canfestival_objdictgen"
set "OD_FILE=%PROJECT_ROOT%\Core\Protocol\CANopen\od\FocSlave.od"

if not exist "%TOOL_DIR%\objdictedit.py" (
    echo [ERROR] ObjDictEdit tool not found:
    echo         %TOOL_DIR%\objdictedit.py
    pause
    exit /b 1
)

if not exist "%OD_FILE%" (
    echo [ERROR] Object dictionary not found:
    echo         %OD_FILE%
    pause
    exit /b 1
)

if defined CANFESTIVAL_PYTHONW (
    set "PYTHONW=%CANFESTIVAL_PYTHONW%"
) else (
    set "PYTHONW=%LOCALAPPDATA%\Programs\Python\Py27Portable\python-2.7.18.amd64\SourceDir\pythonw.exe"
)

if exist "%PYTHONW%" goto run_gui

where pyw >nul 2>nul
if not errorlevel 1 (
    start "" pyw -2 "%TOOL_DIR%\objdictedit.py" "%OD_FILE%"
    exit /b 0
)

echo [ERROR] Python 2 GUI launcher was not found.
echo Set CANFESTIVAL_PYTHONW to the full path of pythonw.exe.
pause
exit /b 1

:run_gui
start "" "%PYTHONW%" "%TOOL_DIR%\objdictedit.py" "%OD_FILE%"
exit /b 0
