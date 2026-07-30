// =====================================================================================
// Game.cpp
// CHUC NANG: "Bo nao" dieu phoi vong lap chinh - Init/Update/Draw/Shutdown va state machine
//   (MENU/PLAYING/PAUSED/WIN/LOSE). Day la noi DAU TIEN nen doc de hieu "1 frame game chay
//   nhu the nao", nhung KHONG chua chi tiet ve HUD (xem GameHUD.cpp) hay spawn quai
//   (xem GameSpawning.cpp) - ca 2 duoc tach rieng vi se phinh to o Tuan 3/4.
// =====================================================================================
#include "Game.h"
#include "../System/Combat.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#if defined(_WIN32)
// Khong include windows.h vi no trung ten Rectangle/CloseWindow/ShowCursor voi raylib.
// Khai bao toi thieu MessageBeep tu user32.dll la du de phat alert system.
extern "C" int __stdcall MessageBeep(unsigned int uType);
static constexpr unsigned int SYSTEM_ALERT_EXCLAMATION = 0x00000030u;
#endif

Game::Game()
    : state(GameState::MENU), screenWidth(1280), screenHeight(720),
      uiFont{}, uiFontLoaded(false), spatialGrid(4.0f), useSpatialGrid(true),
      hardAimTarget(nullptr), hitStopTimer(0.0f) {}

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
    uiFont = LoadFontEx("C:/Windows/Fonts/verdana.ttf", 32, nullptr, 0);
    uiFontLoaded = true;

    map.Load();
    player = std::make_unique<Player>(Vector3{ 0.0f, 0.0f, 0.0f });

    // Spawn mot so quai ban dau vua phai (khong qua nhieu, khong qua vang)
    SpawnWave(5); // dinh nghia o GameSpawning.cpp

    // TODO: khi co UI Menu that, chi vao PLAYING sau khi bam Start
    state = GameState::PLAYING;
    DisableCursor();
}

void Game::Update(float deltaTime) {
    switch (state) {
        case GameState::MENU:    UpdateMenu(); break;
        case GameState::PLAYING: UpdatePlaying(deltaTime); break;
        case GameState::LOSE:    UpdateLose(); break;
        default: break; // PAUSED / WIN: TODO xu ly rieng
    }

    // Toggle nhanh de benchmark co/khong Spatial Grid (Tuan 4)
    if (IsKeyPressed(KEY_G)) useSpatialGrid = !useSpatialGrid;
    // F1/F2/F3: Spawn nhanh de benchmark FPS (phim 1/2/3 danh cho doi vu khi)
    if (IsKeyPressed(KEY_F1)) SpawnWave(10);
    if (IsKeyPressed(KEY_F2)) SpawnWave(25);
    if (IsKeyPressed(KEY_F3)) SpawnWave(50);
}

void Game::UpdateMenu() {
    // TODO: UI nut Start/Quit
    if (IsKeyPressed(KEY_ENTER)) state = GameState::PLAYING;
}

void Game::UpdateLose() {
    // Giu the gioi dang co nguyen ven nhu Minecraft: Enemy khong bi xoa/reset, chi Player
    // quay ve spawn va hoi day chi so khi nguoi choi chon Respawn.
    if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) {
        player->Respawn({0.0f, 0.0f, 0.0f});
        hardAimTarget = nullptr;
        hitStopTimer = 0.0f;
        state = GameState::PLAYING;
    }
}

void Game::UpdatePlaying(float deltaTime) {
    // Hien/an con tro chuot bang nut ALT
    if (IsKeyPressed(KEY_LEFT_ALT) || IsKeyPressed(KEY_RIGHT_ALT)) {
        if (IsCursorHidden()) EnableCursor();
        else DisableCursor();
    }

    // Doi vu khi bang con lan chuot (scroll len = vu khi truoc, scroll xuong = vu khi sau)
    // Bo sung them phim 1/2/3 da xu ly trong Player::HandleInput
    float scroll = GetMouseWheelMove();
    if (scroll > 0.0f) {
        int newIdx = ((player->GetCurrentWeaponIdx() - 1) % 3 + 3) % 3;
        player->SwitchWeapon(newIdx);
    } else if (scroll < 0.0f) {
        int newIdx = (player->GetCurrentWeaponIdx() + 1) % 3;
        player->SwitchWeapon(newIdx);
    }

    if (hitStopTimer > 0.0f) {
        hitStopTimer -= deltaTime;
        if (hitStopTimer < 0.0f) hitStopTimer = 0.0f;
    } else {
        UpdateAimTargeting();
        player->SetCameraYaw(cameraManager.GetYaw());
        player->Update(deltaTime);
        player->ClampToIsland(Vector3{ 0.0f, 0.0f, 0.0f }, map.GetIslandRadius());

        Vector3 playerPos = player->GetPosition();

        if (useSpatialGrid) {
            spatialGrid.Clear();
            for (size_t i = 0; i < enemies.size(); ++i) {
                if (enemies[i]->IsAlive()) spatialGrid.Insert(static_cast<int>(i), enemies[i]->GetPosition());
            }
        }

        for (auto& enemy : enemies) {
            enemy->UpdateAI(deltaTime, playerPos);
            if (enemy->ConsumeAlertTriggered()) {
                // Dung am thanh he thong Windows de co feedback ngay ma khong can them asset
                // .wav. Khi lam AudioManager o tuan 3, co the thay dong nay bang Sound rieng.
                #if defined(_WIN32)
                MessageBeep(SYSTEM_ALERT_EXCLAMATION);
                #endif
            }
        }

        bool hit = Combat::CheckPlayerAttackVsEnemies(*player, enemies);
        if (hit) {
            // B1/B3: don Heavy hoac Finisher (combo 3 hoan hao) trung dich nen "nang tay" hon
            // ro ret - dong bang lau hon + rung camera manh hon don thuong, giup nguoi choi
            // cam nhan duoc su khac biet ma khong can hieu ung do hoa phuc tap.
            bool bigHit = player->IsHeavyAttack() || player->IsFinisherHit();
            hitStopTimer = bigHit ? 0.14f : 0.08f;
            cameraManager.AddScreenShake(bigHit ? 0.28f : 0.15f, bigHit ? 0.4f : 0.25f);
        }

        // 2.2: Enemy chi co the gay damage trong Active frame. Combat tu xu ly capsule
        // hitbox, swept collision, 1 hit moi swing va i-frame trong luc Player dodge.
        if (Combat::CheckEnemyAttacksVsPlayer(*player, enemies)) {
            cameraManager.AddScreenShake(0.12f, 0.20f);
        }

        // Don enemy da chet va het thoi gian "linger"
        enemies.erase(
            std::remove_if(enemies.begin(), enemies.end(),
                [](const std::unique_ptr<Enemy>& e) { return e->ShouldBeRemoved(); }),
            enemies.end());

        // Enemy bi xoa co the la muc tieu hard aim. Xac nhan lai con tro ngay sau erase
        // de frame sau khong bao gio dereference mot con tro da het han.
        if (!IsHardAimTargetValid()) hardAimTarget = nullptr;

        if (!player->IsAlive()) state = GameState::LOSE;
    }

    // Camera luon update de hieu ung rung khong bi dong bang
    cameraManager.Update(deltaTime, player->GetPosition(), map);
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(SKYBLUE);

    BeginMode3D(cameraManager.GetCamera());
    map.Draw();
    player->Draw();
    for (auto& enemy : enemies) enemy->Draw();

    // Chi bao 3D ro rang cho hard aim. Soft aim co chu ky ngan theo tung don nen khong
    // ve marker de tranh HUD bi nhay lien tuc khi co nhieu quai quanh nguoi choi.
    if (IsHardAimTargetValid()) {
        Vector3 markerPos = hardAimTarget->GetPosition();
        markerPos.y += 1.1f;
        DrawSphereWires(markerPos, hardAimTarget->GetBoundingRadius() + 0.25f, 10, 10, YELLOW);
        DrawLine3D(Vector3Add(player->GetPosition(), {0.0f, 1.0f, 0.0f}), markerPos, Fade(YELLOW, 0.45f));
    }
    EndMode3D();

    DrawHUD(); // dinh nghia o GameHUD.cpp
    if (state == GameState::LOSE) DrawLoseScreen();
    DrawTextEx(uiFont, TextFormat("%d FPS", GetFPS()),
               {12.0f, static_cast<float>(screenHeight - 22)}, 12.0f, 1.0f, LIGHTGRAY);
    EndDrawing();
}

void Game::DrawLoseScreen() {
    DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.62f));
    const char* title = "YOU DIED";
    const char* prompt = "Press [R] or [ENTER] to Respawn";
    Vector2 titleSize = MeasureTextEx(uiFont, title, 46.0f, 1.0f);
    Vector2 promptSize = MeasureTextEx(uiFont, prompt, 20.0f, 1.0f);
    DrawTextEx(uiFont, title, {(screenWidth - titleSize.x) / 2.0f, screenHeight / 2.0f - 54.0f}, 46.0f, 1.0f, RED);
    DrawTextEx(uiFont, prompt, {(screenWidth - promptSize.x) / 2.0f, screenHeight / 2.0f + 12.0f}, 20.0f, 1.0f, WHITE);
}

void Game::Shutdown() {
    if (uiFontLoaded) {
        UnloadFont(uiFont);
        uiFontLoaded = false;
    }
    if (IsWindowReady()) CloseWindow();
}

bool Game::IsHardAimTargetValid() const {
    if (hardAimTarget == nullptr || !hardAimTarget->IsAlive()) return false;
    // Hard aim khong nen giu mot muc tieu da chay qua xa. 20m la nguong tha khoa co
    // hysteresis nhe so voi 16m luc chon, tranh bat/tat lien tuc o dung bien range.
    if (player && Vector3Distance(player->GetPosition(), hardAimTarget->GetPosition()) > 20.0f) return false;
    return std::any_of(enemies.begin(), enemies.end(), [this](const std::unique_ptr<Enemy>& enemy) {
        return enemy.get() == hardAimTarget;
    });
}

Enemy* Game::FindBestAimTarget(float maxRange, float maxAngleDegrees) const {
    if (!player) return nullptr;

    Vector3 playerPos = player->GetPosition();
    Vector3 cameraForward = { sinf(cameraManager.GetYaw()), 0.0f, cosf(cameraManager.GetYaw()) };
    float minDot = cosf(maxAngleDegrees * DEG2RAD);
    Enemy* best = nullptr;
    float bestScore = -1000000.0f;

    for (const auto& enemy : enemies) {
        if (!enemy->IsAlive()) continue;
        Vector3 toEnemy = Vector3Subtract(enemy->GetPosition(), playerPos);
        toEnemy.y = 0.0f;
        float distance = Vector3Length(toEnemy);
        if (distance < 0.01f || distance > maxRange) continue;

        Vector3 direction = Vector3Scale(toEnemy, 1.0f / distance);
        float alignment = Vector3DotProduct(cameraForward, direction);
        if (alignment < minDot) continue;

        // Huong camera quan trong hon khoang cach: quái ngay truoc tam ngam duoc chon,
        // nhung mot quái gan hon se thang khi hai muc tieu nam gan cung mot huong.
        float score = alignment * 100.0f - distance * 2.0f;
        if (score > bestScore) {
            bestScore = score;
            best = enemy.get();
        }
    }
    return best;
}

void Game::CycleHardAimTarget(int direction) {
    if (!IsHardAimTargetValid()) {
        hardAimTarget = FindBestAimTarget(16.0f, 100.0f);
        return;
    }

    std::vector<Enemy*> candidates;
    for (const auto& enemy : enemies) {
        if (!enemy->IsAlive()) continue;
        if (Vector3Distance(enemy->GetPosition(), player->GetPosition()) <= 16.0f) {
            candidates.push_back(enemy.get());
        }
    }
    if (candidates.empty()) {
        hardAimTarget = nullptr;
        return;
    }

    auto current = std::find(candidates.begin(), candidates.end(), hardAimTarget);
    size_t index = (current == candidates.end()) ? 0 : static_cast<size_t>(current - candidates.begin());
    int count = static_cast<int>(candidates.size());
    index = static_cast<size_t>((static_cast<int>(index) + direction + count) % count);
    hardAimTarget = candidates[index];
}

void Game::UpdateAimTargeting() {
    if (IsKeyPressed(KEY_TAB)) {
        hardAimTarget = IsHardAimTargetValid() ? nullptr : FindBestAimTarget(16.0f, 100.0f);
    }
    if (IsHardAimTargetValid() && IsKeyPressed(KEY_Q)) CycleHardAimTarget(-1);
    if (IsHardAimTargetValid() && IsKeyPressed(KEY_E)) CycleHardAimTarget(1);

    if (IsHardAimTargetValid()) {
        player->SetAimTarget(hardAimTarget->GetPosition(), true);
        return;
    }

    // Soft aim co range ngan hon va chi uu tien goc truoc camera. Player chi dung target
    // nay trong luc tan cong, nen di chuyen binh thuong van tu do 100%.
    Enemy* softTarget = FindBestAimTarget(7.5f, 70.0f);
    if (softTarget != nullptr) player->SetAimTarget(softTarget->GetPosition(), false);
    else player->ClearAimTarget();
}
