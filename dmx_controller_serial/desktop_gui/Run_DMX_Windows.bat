@echo off
echo Starting DMX Controller...

:: Change to the directory where this batch file is located
cd /d "%~dp0"

:: Check if the Python script exists in the same folder
if exist "dmx_gui.py" (
    :: Clean up any existing pycache folder
    if exist "__pycache__" rd /s /q "__pycache__"

    :: Use pythonw.exe to launch the GUI without keeping a console window open
    :: The -B flag prevents Python from creating the __pycache__ folder
    start "" "venv\bin\pythonw.exe" -B "dmx_gui.py"
) else (
    echo.
    echo Error: Could not find dmx_gui.py in this directory.
    echo Make sure you keep this file inside the desktop_gui folder!
    echo.
    pause
)
