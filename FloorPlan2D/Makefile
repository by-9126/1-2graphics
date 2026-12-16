CXX ?= g++
CXXFLAGS = -std=c++11 -Wall -Wextra -DFREEGLUT_STATIC
LDFLAGS  = -lfreeglut_static -lopengl32 -lglu32 -lwinmm -lgdi32

SRCS = src/main.cpp src/canvas.cpp src/ui.cpp src/algo_draw.cpp src/algo_transform.cpp
TARGET = build/FloorPlan2D.exe

all: $(TARGET)

$(TARGET): $(SRCS) src/types.h src/canvas.h src/ui.h src/algo_draw.h src/algo_transform.h
	@if not exist build mkdir build
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

clean:
	@if exist build rmdir /s /q build

.PHONY: all clean
