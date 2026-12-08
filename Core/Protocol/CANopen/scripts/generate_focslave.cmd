@echo off
setlocal

for %%I in ("%~dp0..\..\..\..") do set "PROJECT_ROOT=%%~fI"
set "TOOL_DIR=%PROJECT_ROOT%\Tools\canfestival_objdictgen"
set "OD_FILE=%PROJECT_ROOT%\Core\Protocol\CANopen\od\FocSlave.od"
set "C_FILE=%PROJECT_ROOT%\Core\Protocol\CANopen\od\FocSlave.c"
set "H_FILE=%PROJECT_ROOT%\Core\Protocol\CANopen\od\FocSlave.h"

if not exist "%TOOL_DIR%\objdictgen.py" (
    echo [ERROR] ObjDictGen tool not found:
    echo         %TOOL_DIR%\objdictgen.py
    goto fail
)

if not exist "%OD_FILE%" (
    echo [ERROR] Object dictionary not found:
    echo         %OD_FILE%
    goto fail
)

if defined CANFESTIVAL_PYTHON (
    set "PYTHON=%CANFESTIVAL_PYTHON%"
) else (
    set "PYTHON=%LOCALAPPDATA%\Programs\Python\Py27Portable\python-2.7.18.amd64\SourceDir\python.exe"
)

if exist "%PYTHON%" goto run_generator

where py >nul 2>nul
if not errorlevel 1 (
    py -2 "%TOOL_DIR%\objdictgen.py" "%OD_FILE%" "%C_FILE%"
    if errorlevel 1 goto fail
    goto verify
)

echo [ERROR] Python 2 was not found.
echo Set CANFESTIVAL_PYTHON to the full path of python.exe.
goto fail

:run_generator
"%PYTHON%" "%TOOL_DIR%\objdictgen.py" "%OD_FILE%" "%C_FILE%"
if errorlevel 1 goto fail

:verify
if not exist "%C_FILE%" (
    echo [ERROR] Generator did not create:
    echo         %C_FILE%
    goto fail
)

if not exist "%H_FILE%" (
    echo [ERROR] Generator did not create:
    echo         %H_FILE%
    goto fail
)

echo.
echo [OK] Generated:
echo      %C_FILE%
echo      %H_FILE%
if not defined CANFESTIVAL_NO_PAUSE pause
exit /b 0

:fail
if not defined CANFESTIVAL_NO_PAUSE pause
exit /b 1
