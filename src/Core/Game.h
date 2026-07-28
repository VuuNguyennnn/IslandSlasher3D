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

private:
    void Init();
    void Update(float deltaTime);
    void Draw();
    void Shutdown();

    void UpdateMenu();
    void UpdatePlaying(float deltaTime);
    void DrawHUD(); // HP bar, Stamina bar (2D overlay, ve sau EndMode3D)

    void SpawnEnemy(Vector3 position);
    // Dung cho Tuan 4: spawn nhanh N con quai de benchmark FPS
    void SpawnWave(int count);

    GameState state;
    int screenWidth;
    int screenHeight;

    CameraManager cameraManager;
    Map map;

    std::unique_ptr<Player> player;
    std::vector<std::unique_ptr<Enemy>> enemies;

    SpatialGrid spatialGrid;
    bool useSpatialGrid; // toggle bang phim de so sanh benchmark co/khong toi uu (Tuan 4)
};
