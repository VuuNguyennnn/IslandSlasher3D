#pragma once
#include "raylib.h"
#include "CameraManager.h"
#include "Map.h"
#include "../Entities/Player.h"
#include "../Entities/Enemy.h"
#include "../System/SpatialGrid.h"
#include <vector>
#include <memory>

enum class GameState { MENU, PLAYING, PAUSED, WIN, LOSE };

class Game {
public:
    Game();
    ~Game();

    void Run(); // Vong lap chinh: while (!WindowShouldClose()) { Update(); Draw(); }
    const Font& GetUIFont() const { return uiFont; }

private:
    void Init();
    void Update(float deltaTime);
    void Draw();
    void Shutdown();

    void UpdateMenu();
    void UpdatePlaying(float deltaTime);
    void UpdateLose();
    void DrawHUD(); // HP bar, Stamina bar (2D overlay, ve sau EndMode3D)
    void DrawLoseScreen();

    // Aim: hard aim la target do nguoi choi khoa, soft aim duoc chon lai moi frame de
    // ho tro huong chem ma khong cuop quyen dieu khien camera/movement.
    void UpdateAimTargeting();
    Enemy* FindBestAimTarget(float maxRange, float maxAngleDegrees) const;
    void CycleHardAimTarget(int direction);
    bool IsHardAimTargetValid() const;

    void SpawnEnemy(Vector3 position);
    // Dung cho Tuan 4: spawn nhanh N con quai de benchmark FPS
    void SpawnWave(int count);

    GameState state;
    int screenWidth;
    int screenHeight;
    Font uiFont;
    bool uiFontLoaded;

    CameraManager cameraManager;
    Map map;

    std::unique_ptr<Player> player;
    std::vector<std::unique_ptr<Enemy>> enemies;

    SpatialGrid spatialGrid;
    bool useSpatialGrid;
    Enemy* hardAimTarget;
    
    float hitStopTimer;
};
