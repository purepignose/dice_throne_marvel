@echo off
setlocal
cd /d "%~dp0"
if not defined SFML_HOME set "SFML_HOME=C:\SFML-2.6.2"
if not exist openal32.dll copy /y "%SFML_HOME%\bin\openal32.dll" openal32.dll >nul
if not exist openal32.dll exit /b 1
set "TEMP=%CD%"
set "TMP=%CD%"
g++ -std=c++17 -Wall -Wextra -Wno-missing-field-initializers -DSFML_STATIC -I"%SFML_HOME%\include" -L"%SFML_HOME%\lib" -finput-charset=UTF-8 -fexec-charset=UTF-8 -x c++ src/unity.inc -o Panther.exe -mwindows -static -lsfml-graphics-s -lsfml-window-s -lsfml-network-s -lsfml-audio-s -lsfml-system-s -lopenal32 -lFLAC -lvorbisenc -lvorbisfile -lvorbis -logg -lfreetype -lopengl32 -lgdi32 -lwinmm -lws2_32 %*
exit /b %errorlevel%
