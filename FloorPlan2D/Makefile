CXX ?= g++
CXXFLAGS = -std=c++11 -O2 -Wall -Wextra -DFREEGLUT_STATIC
LDFLAGS  = -lfreeglut_static -lopengl32 -lglu32 -lwinmm -lgdi32

SRCS = src/chinh.cpp src/bang_ve.cpp src/giao_dien.cpp src/thuat_toan_ve.cpp src/thuat_toan_bien_doi.cpp src/thuat_toan_to_mau.cpp src/thuat_toan_xen.cpp src/quan_ly_tep_lich_su.cpp src/trinh_kiem_thu.cpp
HDRS = src/kieu_du_lieu.h src/bang_ve.h src/giao_dien.h src/thuat_toan_ve.h src/thuat_toan_bien_doi.h src/thuat_toan_to_mau.h src/thuat_toan_xen.h src/quan_ly_tep_lich_su.h src/trinh_kiem_thu.h
TARGET = build/FloorPlan2D.exe

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	@if not exist build mkdir build
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

clean:
	@if exist build rmdir /s /q build

.PHONY: all clean
