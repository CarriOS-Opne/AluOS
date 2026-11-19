@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"
rem ===================================================================
rem  AluOS 빌드 스크립트 (Windows)
rem  - Visual Studio(cl) 가 있으면 cl 로, 없으면 clang + lld-link 로 빌드
rem  - 결과: 이 폴더의 BOOTX64.EFI
rem    (USB 의 EFI\BOOT 폴더에 BOOTX64.EFI 로 넣으면 부팅됩니다)
rem ===================================================================

where cl >nul 2>nul
if not errorlevel 1 goto build_msvc

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto try_clang
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto try_clang
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
where cl >nul 2>nul
if errorlevel 1 goto try_clang

:build_msvc
echo [MSVC] 컴파일 중...
cl /nologo /c /O2 /GS- /Gs1048576 /utf-8 /W3 /TC bootx64.c /Fo:bootx64.obj
if errorlevel 1 goto fail
link /nologo /subsystem:efi_application /entry:EfiMain /nodefaultlib /machine:x64 /out:BOOTX64.EFI bootx64.obj
if errorlevel 1 goto fail
goto done

:try_clang
where clang >nul 2>nul
if errorlevel 1 goto nocompiler
echo [clang] 컴파일 중...
clang --target=x86_64-pc-win32-coff -ffreestanding -fno-stack-protector -fshort-wchar -mno-red-zone -O2 -c bootx64.c -o bootx64.obj
if errorlevel 1 goto fail
lld-link -subsystem:efi_application -entry:EfiMain -nodefaultlib -out:BOOTX64.EFI bootx64.obj
if errorlevel 1 goto fail
goto done

:nocompiler
echo 컴파일러를 찾지 못했습니다.
echo Visual Studio (C++ 데스크톱 개발) 또는 LLVM(clang) 을 설치하세요.
goto fail

:done
del /q bootx64.obj >nul 2>nul
echo.
echo 빌드 성공: %cd%\BOOTX64.EFI
echo USB(FAT32)\EFI\BOOT\BOOTX64.EFI 로 복사하고, 글꼴은 USB\EFI\CarriOS\Font\kr.ttf 에 두세요.
pause
exit /b 0

:fail
echo.
echo 빌드 실패
pause
exit /b 1
