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
    src\chinh.cpp src\bang_ve.cpp src\giao_dien.cpp src\thuat_toan_ve.cpp src\thuat_toan_bien_doi.cpp src\thuat_toan_to_mau.cpp src\thuat_toan_xen.cpp src\quan_ly_tep_lich_su.cpp src\trinh_kiem_thu.cpp ^
    -o build\FloorPlan2D.exe ^
    -lfreeglut_static -lopengl32 -lglu32 -lwinmm -lgdi32

if errorlevel 1 (
    echo [ERROR] Build failed!
    exit /b 1
)

echo [OK] Build succeeded: build\FloorPlan2D.exe
endlocal
