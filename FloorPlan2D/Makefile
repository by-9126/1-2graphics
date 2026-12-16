CXX ?= g++
CXXFLAGS = -std=c++11 -Wall -Wextra -DFREEGLUT_STATIC
LDFLAGS  = -lfreeglut_static -lopengl32 -lglu32 -lwinmm -lgdi32

SRCS = src/main.cpp src/canvas.cpp src/ui.cpp src/algo_draw.cpp src/algo_transform.cpp src/algo_fill.cpp src/algo_clip.cpp src/io_manager.cpp src/test_runner.cpp
TARGET = build/FloorPlan2D.exe

all: $(TARGET)

$(TARGET): $(SRCS) src/types.h src/canvas.h src/ui.h src/algo_draw.h src/algo_transform.h src/algo_fill.h src/algo_clip.h src/io_manager.h src/test_runner.h
	@if not exist build mkdir build
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

clean:
	@if exist build rmdir /s /q build

.PHONY: all clean
