@echo off
rem Copies the plugin from the repository root into the sample project's Plugins folder.
rem Run it again after changing the plugin.
cd /d "%~dp0GAServerSample"
robocopy "%~dp0..\GameAnalytics" Plugins\GameAnalytics /MIR /XD Intermediate Binaries /NFL /NDL /NJH /NJS
if %ERRORLEVEL% GEQ 8 exit /b %ERRORLEVEL%
echo Copied ..\GameAnalytics -^> Plugins\GameAnalytics
exit /b 0
