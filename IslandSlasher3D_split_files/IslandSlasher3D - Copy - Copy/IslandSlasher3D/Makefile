# Build cho MinGW-w64 tren Windows (g++).
# Link tinh (static) voi libraylib.a nen khong can raylib.dll khi chay .exe.
# Neu muon link dong, doi RAYLIB_LIB thanh -lraylibdll va giu raylib.dll canh file .exe.

CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Iinclude
LDFLAGS = -Llib -lraylib -lopengl32 -lgdi32 -lwinmm -luser32

TARGET = IslandSlasher3D.exe

SRCS = main.cpp \
       src/Core/Game.cpp \
       src/Core/GameHUD.cpp \
       src/Core/GameSpawning.cpp \
       src/Core/Map.cpp \
       src/Core/CameraManager.cpp \
       src/Entities/Player_Core.cpp \
       src/Entities/Player_Movement.cpp \
       src/Entities/Player_Combat.cpp \
       src/Entities/Player_VisualEffects.cpp \
       src/Entities/Enemy.cpp \
       src/Entities/Weapon.cpp \
       src/System/Combat.cpp

OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	del /Q /F $(subst /,\,$(OBJS)) $(TARGET) 2>NUL || rm -f $(OBJS) $(TARGET)

.PHONY: all clean
