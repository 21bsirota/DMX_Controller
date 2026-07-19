#!/bin/bash
echo "Starting DMX Controller..."

# Change to the directory where this script is located
DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
cd "$DIR"

# Ensure the virtual environment exists
if [ -d "venv" ]; then
    source venv/bin/activate
    
    # Clean up any existing pycache folder
    rm -rf __pycache__
    
    # Run the GUI in the background
    # The -B flag prevents Python from creating the __pycache__ folder
    python3 -B dmx_gui.py &
else
    echo "Error: Virtual environment not found in this folder."
    echo "Make sure you keep this file inside the desktop_gui folder!"
    read -p "Press enter to exit..."
fi
