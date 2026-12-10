@echo off
setlocal
if "%JUCE_DIR%"=="" set JUCE_DIR=C:\JUCE
echo Using JUCE at: %JUCE_DIR%
cmake -S . -B build -DJUCE_DIR="%JUCE_DIR%"
if errorlevel 1 goto failed
cmake --build build --config Release
if errorlevel 1 goto failed
echo.
echo Build finished. Check build\AIVocalMixer_artefacts\Release\VST3\
pause
exit /b 0
:failed
echo.
echo Build failed. Check the error above and send it to ChatGPT.
pause
exit /b 1
