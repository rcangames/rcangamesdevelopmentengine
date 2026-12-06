@echo off
REM RGDE - RCAN Games Development Engine
REM Motor-bagimsiz cekirdegi Windows icin derler.
REM
REM Onkosul: "x64 Native Tools Command Prompt for VS 2022" icinden calistirin.
REM Cikti  : Build\Native\Win64\RGDE_CORE.lib (RCANCore modulu tarafindan linklenir)
setlocal
pushd "%~dp0.."

where cl >nul 2>nul
if errorlevel 1 (
    echo HATA: MSVC ^(cl.exe^) bulunamadi.
    echo        "x64 Native Tools Command Prompt for VS 2022" icinden tekrar calistirin.
    popd & exit /b 1
)

if not exist "Build\Native\Win64" mkdir "Build\Native\Win64"

echo [1/2] Cekirdek kaynaklari derleniyor...
cl /nologo /std:c++17 /O2 /EHsc /MD /W4 /I"Engine\Core\Include" ^
   /c "Engine\Core\Private\RGDE\Core\*.cpp" /Fo"Build\Native\Win64\\"
if errorlevel 1 (
    echo HATA: derleme basarisiz.
    popd & exit /b 1
)

echo [2/2] Statik kutuphane olusturuluyor...
lib /nologo /OUT:"Build\Native\Win64\RGDE_CORE.lib" "Build\Native\Win64\*.obj"
if errorlevel 1 (
    echo HATA: lib adimi basarisiz.
    popd & exit /b 1
)

echo.
echo Tamam: Build\Native\Win64\RGDE_CORE.lib
popd
endlocal
