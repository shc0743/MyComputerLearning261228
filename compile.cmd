@if "%DEBUG%"=="" @echo off
@goto start
:lib

:getprop
setlocal EnableExtensions DisableDelayedExpansion
set "FILE=%~1"
set "KEY=%~2"
set "OUTVAR=%~3"
if "%OUTVAR%"=="" set "OUTVAR=RESULT"
set "VAL="
if "%~1"=="" (
    endlocal & set "%OUTVAR%=" & exit /b 1
)
if not exist "%FILE%" (
    endlocal & set "%OUTVAR%=" & exit /b 2
)
for /f "usebackq tokens=1* delims==" %%I in ("%FILE%") do (
    if /i "%%I"=="%KEY%" (
        set "VAL=%%J"
        goto :GetProp_Found
    )
)
endlocal & set "%OUTVAR%=" & exit /b 3
:GetProp_Found
endlocal & set "%OUTVAR%=%VAL%"
exit /b 0

:start
del /Q dist\*.exe dist\*.dll 2>nul
(dir dist >nul 2>&1) && rmdir dist
mkdir dist || (echo Cannot create output directory! & exit /B 1)
call :getprop build.properties BuildCommand BuildCommand
call :getprop build.properties BeforeBuild BeforeBuild
call :getprop build.properties PostBuild PostBuild
if "%BuildCommand%"=="" (echo Invalid build command! & exit /B 1)
if not "%BeforeBuild%"=="" "%ComSpec%" /D /S /C "%BeforeBuild%" || (echo Before Build step failure! & exit /B 1)
"%ComSpec%" /D /S /C "%BuildCommand% %*" || (echo Build failed! & exit /B 1)
if not "%PostBuild%"=="" "%ComSpec%" /D /S /C "%PostBuild%" || (echo Post Build step failure! & exit /B 1)
