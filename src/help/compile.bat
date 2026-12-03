@echo off
rem Compiles the SFTPX help (English + Czech) into sftpx.chm and copies the
rem results next to the plugin build output: build\Release_x64\help\<language>\sftpx.chm
rem Requires HTML Help Workshop (hhc.exe). hhc returns 1 on success.
setlocal
set HHCEXE=
if exist "%ProgramFiles(x86)%\HTML Help Workshop\hhc.exe" set "HHCEXE=%ProgramFiles(x86)%\HTML Help Workshop\hhc.exe"
if exist "%LOCALAPPDATA%\Programs\HTML Help Workshop\hhc.exe" set "HHCEXE=%LOCALAPPDATA%\Programs\HTML Help Workshop\hhc.exe"
if "%HHCEXE%"=="" (
  echo Unable to find HTML Help Workshop ^(hhc.exe^).
  exit /b 2
)
set OUT=%~dp0..\..\build\Release_x64\help
for %%L in (english czech) do (
  pushd "%~dp0%%L"
  del /q sftpx.chm 2>nul
  "%HHCEXE%" sftpx.hhp
  if not exist sftpx.chm (
    echo Compilation of %%L help failed.
    popd
    exit /b 1
  )
  if not exist "%OUT%\%%L" mkdir "%OUT%\%%L"
  copy /y sftpx.chm "%OUT%\%%L\sftpx.chm" >nul
  popd
)
echo Help compiled into %OUT%
endlocal
exit /b 0
