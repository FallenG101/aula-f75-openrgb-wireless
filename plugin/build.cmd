@echo off
cd /d "%~dp0"
if exist ..\tooling\msvc\setup_x64.bat call ..\tooling\msvc\setup_x64.bat
set "qt=..\tooling\6.8.3\msvc2022_64"
if defined QT_ROOT set "qt=%QT_ROOT%"
set opts=-I..\tooling -I"%qt%\include" -I"%qt%\include\QtCore" -I"%qt%\include\QtGui" -I"%qt%\include\QtWidgets"
"%qt%\bin\moc.exe" %opts% F75.cpp -o F75.moc
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /MD /DNOMINMAX /DQT_NO_DEBUG /Zc:__cplusplus /permissive- %opts% /LD F75.cpp /link /LIBPATH:"%qt%\lib" Qt6Core.lib Qt6Widgets.lib Qt6Gui.lib hid.lib /OUT:F75Wireless.dll
