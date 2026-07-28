#include "Game.h"
#include "../System/Combat.h"
#include <algorithm>

Game::Game()
    : state(GameState::MENU), screenWidth(1280), screenHeight(720),
      spatialGrid(4.0f), useSpatialGrid(true) {}

Game::~Game() { Shutdown(); }

void Game::Run() {
    Init();
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        Update(dt);
        Draw();
    }
    Shutdown();
}

void Game::Init() {
    InitWindow(screenWidth, screenHeight, "IslandSlasher3D");
    SetTargetFPS(60);

    map.Load();
    player = std::make_unique<Player>(Vector3{ 0.0f, 0.0f, 0.0f });

    // TODO: khi co UI Menu that, chi vao PLAYING sau khi bam Start
    state = GameState::PLAYING;
}

void Game::Update(float deltaTime) {
    switch (state) {
        case GameState::MENU:    UpdateMenu(); break;
        case GameState::PLAYING: UpdatePlaying(deltaTime); break;
        default: break; // PAUSED / WIN / LOSE: TODO xu ly rieng
    }

    // Toggle nhanh de benchmark co/khong Spatial Grid (Tuan 4)
    if (IsKeyPressed(KEY_G)) useSpatialGrid = !useSpatialGrid;
    if (IsKeyPressed(KEY_ONE))   SpawnWave(10);
    if (IsKeyPressed(KEY_TWO))   SpawnWave(50);
    if (IsKeyPressed(KEY_THREE)) SpawnWave(100);
}

void Game::UpdateMenu() {
    // TODO: UI nut Start/Quit
    if (IsKeyPressed(KEY_ENTER)) state = GameState::PLAYING;
}

void Game::UpdatePlaying(float deltaTime) {
    player->Update(deltaTime);
    cameraManager.Update(deltaTime, player->GetPosition(), 0.0f);

    Vector3 playerPos = player->GetPosition();

    if (useSpatialGrid) {
        spatialGrid.Clear();
        for (size_t i = 0; i < enemies.size(); ++i) {
            if (enemies[i]->IsAlive()) spatialGrid.Insert(static_cast<int>(i), enemies[i]->GetPosition());
        }
        // TODO: dung spatialGrid.QueryNearby(playerPos) de chi Update() cac Enemy gan Player
        // (con lai co the update "re" hon, vd chi Patrol tick moi vai frame)
    }

    for (auto& enemy : enemies) {
        enemy->UpdateAI(deltaTime, playerPos);
    }

    Combat::CheckPlayerAttackVsEnemies(*player, enemies);

    // Don enemy da chet va het thoi gian "linger"
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(),
            [](const std::unique_ptr<Enemy>& e) { return e->ShouldBeRemoved(); }),
        enemies.end());

    if (!player->IsAlive()) state = GameState::LOSE;
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(SKYBLUE);

    BeginMode3D(cameraManager.GetCamera());
    map.Draw();
    player->Draw();
    for (auto& enemy : enemies) enemy->Draw();
    EndMode3D();

    DrawHUD();
    DrawFPS(10, 10);
    EndDrawing();
}

void Game::DrawHUD() {
    // HP bar
    float hpRatio = player->GetHp() / 100.0f;
    DrawRectangle(20, 40, 200, 20, DARKGRAY);
    DrawRectangle(20, 40, static_cast<int>(200 * hpRatio), 20, RED);

    // Stamina bar
    float stRatio = player->GetStamina() / player->GetMaxStamina();
    DrawRectangle(20, 65, 200, 14, DARKGRAY);
    DrawRectangle(20, 65, static_cast<int>(200 * stRatio), 14, GREEN);
}

void Game::SpawnEnemy(Vector3 position) {
    enemies.push_back(std::make_unique<Enemy>(position));
}

void Game::SpawnWave(int count) {
    // TODO: rai vi tri ngau nhien trong ban kinh dao thay vi 1 hang thang
    for (int i = 0; i < count; ++i) {
        SpawnEnemy(Vector3{ static_cast<float>(i % 20) * 2.0f, 0.0f, static_cast<float>(i / 20) * 2.0f + 5.0f });
    }
}

void Game::Shutdown() {
    if (IsWindowReady()) CloseWindow();
}
