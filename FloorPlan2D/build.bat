@echo off
setlocal

set "CXX=g++"
where g++ >nul 2>nul
if errorlevel 1 (
    if exist "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" (
        set "CXX=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe"
    ) else (
        echo [ERROR] g++ not found in PATH or Dev-Cpp MinGW64.
        exit /b 1
    )
)

if not exist "build" mkdir build

echo Compiling FloorPlan2D with "%CXX%"...
"%CXX%" -std=c++11 -O2 -Wall -Wextra -DFREEGLUT_STATIC ^
    src\main.cpp src\canvas.cpp src\ui.cpp src\algo_draw.cpp src\algo_transform.cpp src\algo_fill.cpp src\algo_clip.cpp src\io_manager.cpp src\test_runner.cpp ^
    -o build\FloorPlan2D.exe ^
    -lfreeglut_static -lopengl32 -lglu32 -lwinmm -lgdi32

if errorlevel 1 (
    echo [ERROR] Build failed!
    exit /b 1
)

echo [OK] Build succeeded: build\FloorPlan2D.exe
endlocal
