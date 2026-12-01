@echo off
REM ─────────────────────────────────────────────────────────────────────────
REM  build.bat — builds the Citu Compiler using MSVC (Visual Studio 2022)
REM  Usage:  build.bat
REM  Output: build\citu_compiler.exe
REM ─────────────────────────────────────────────────────────────────────────

set VSDEVCMD="E:\Visual studio 2022\visual studio community\Common7\Tools\VsDevCmd.bat"
set SRC=%~dp0src
set OUT=%~dp0build

if not exist "%OUT%" mkdir "%OUT%"

call %VSDEVCMD% -arch=x64

cl.exe /std:c++17 /EHsc /O2 ^
  /Fe:"%OUT%\citu_compiler.exe" ^
  "%SRC%\main.cpp" ^
  "%SRC%\lexer.cpp" ^
  "%SRC%\parser.cpp" ^
  "%SRC%\symbol_table_impl.cpp" ^
  "%SRC%\semantic_analyzer.cpp" ^
  "%SRC%\tac_generator.cpp" ^
  "%SRC%\tac_optimizer.cpp"

if %ERRORLEVEL% == 0 (
    echo.
    echo Build succeeded: %OUT%\citu_compiler.exe
) else (
    echo.
    echo Build FAILED.
    exit /b 1
)
