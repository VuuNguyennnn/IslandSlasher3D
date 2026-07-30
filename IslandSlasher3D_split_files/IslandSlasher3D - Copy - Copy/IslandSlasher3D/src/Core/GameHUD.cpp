// =====================================================================================
// GameHUD.cpp
// CHUC NANG: Ve toan bo HUD 2D overlay (goi tu Game::Draw() SAU EndMode3D()) - HP bar,
//   Stamina bar, o vu khi dang cam. Hoan toan khong doi gameplay state, chi DOC state tu
//   Player (qua cac getter cong khai) roi ve ra man hinh.
// Day se la file PHINH TO NHAT trong Tuan 3 khi lam Menu Start/Quit, Pause menu, man hinh
//   Thang/Thua, minimap... - tach rieng tu bay gio de khi do khong lam Game.cpp phinh to
//   lan nua.
// =====================================================================================
#include "Game.h"
#include "raymath.h"

void Game::DrawHUD() {
    const Font& font = GetUIFont();

    // Thanh mau Enemy ve o HUD 2D (sau EndMode3D) nen luon huong ve man hinh, khong can
    // xoay billboard theo camera. Khong ve con so theo yeu cau, chi thanh mau gon tren dau quai.
    constexpr int enemyHpWidth = 48;
    constexpr int enemyHpHeight = 6;
    for (const auto& enemy : enemies) {
        if (!enemy->IsAlive()) continue;

        Vector3 barWorldPosition = Vector3Add(enemy->GetPosition(), {0.0f, 2.05f, 0.0f});
        const Camera3D& camera = cameraManager.GetCamera();

        // GetWorldToScreen van tra ve toa do voi diem nam SAU camera. Kiem tra dot product
        // truoc de tranh thanh mau "ao" xuat hien tren bau troi/ngoai map.
        Vector3 cameraForward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
        Vector3 cameraToEnemy = Vector3Subtract(barWorldPosition, camera.position);
        if (Vector3DotProduct(cameraForward, cameraToEnemy) <= 0.0f) continue;

        Vector2 barScreenPosition = GetWorldToScreen(barWorldPosition, camera);
        int x = static_cast<int>(barScreenPosition.x) - enemyHpWidth / 2;
        int y = static_cast<int>(barScreenPosition.y);
        if (x < 0 || x + enemyHpWidth > screenWidth || y < 0 || y + enemyHpHeight > screenHeight) {
            continue;
        }

        float hpRatio = enemy->GetHp() / enemy->GetMaxHp();
        hpRatio = Clamp(hpRatio, 0.0f, 1.0f);
        Color hpColor = (hpRatio <= 0.25f) ? RED : (hpRatio <= 0.55f ? ORANGE : LIME);
        DrawRectangle(x - 1, y - 1, enemyHpWidth + 2, enemyHpHeight + 2, Fade(BLACK, 0.85f));
        DrawRectangle(x, y, enemyHpWidth, enemyHpHeight, DARKGRAY);
        DrawRectangle(x, y, static_cast<int>(enemyHpWidth * hpRatio), enemyHpHeight, hpColor);
    }

    const int hudX = 10;
    const int hudY = 10;
    const int hudWidth = 280;
    const int hudHeight = 116;
    const int barX = hudX + 15;
    const int barWidth = hudWidth - 30;

    DrawRectangle(hudX, hudY, hudWidth, hudHeight, Fade(BLACK, 0.58f));
    DrawRectangleLines(hudX, hudY, hudWidth, hudHeight, GRAY);

    DrawTextEx(font, "PLAYER", {static_cast<float>(barX), static_cast<float>(hudY + 9)}, 14.0f, 1.0f, LIGHTGRAY);

    // HP bar
    float hpRatio = player->GetHp() / player->GetMaxHp();
    if (hpRatio < 0.0f) hpRatio = 0.0f;
    DrawTextEx(font, "HP", {static_cast<float>(barX), static_cast<float>(hudY + 29)}, 13.0f, 1.0f, WHITE);
    DrawTextEx(font, TextFormat("%d / %d", static_cast<int>(ceilf(player->GetHp())),
                                static_cast<int>(player->GetMaxHp())),
               {static_cast<float>(hudX + 205), static_cast<float>(hudY + 29)}, 13.0f, 1.0f, WHITE);
    DrawRectangle(barX, hudY + 45, barWidth, 14, DARKGRAY);
    DrawRectangle(barX, hudY + 45, static_cast<int>(barWidth * hpRatio), 14, RED);

    // Stamina bar
    float displayStamina = player->GetStamina();
    if (displayStamina < 0.0f) displayStamina = 0.0f;

    float stRatio = displayStamina / player->GetMaxStamina();
    Color stColor = player->IsExhausted() ? ORANGE : GREEN;
    const char* staminaStatus = "READY";
    if (player->IsExhausted()) {
        staminaStatus = "EXHAUSTED";
        stColor = ORANGE;
    } else if (stRatio <= 0.25f) {
        staminaStatus = "LOW";
        stColor = YELLOW;
    }

    DrawTextEx(font, "STAMINA", {static_cast<float>(barX), static_cast<float>(hudY + 67)}, 13.0f, 1.0f, WHITE);
    DrawTextEx(font, TextFormat("%d / %d - %s", static_cast<int>(ceilf(displayStamina)),
                                static_cast<int>(player->GetMaxStamina()), staminaStatus),
               {static_cast<float>(hudX + 115), static_cast<float>(hudY + 67)}, 13.0f, 1.0f, stColor);
    DrawRectangle(barX, hudY + 83, barWidth, 14, DARKGRAY);
    DrawRectangle(barX, hudY + 83, static_cast<int>(barWidth * stRatio), 14, stColor);

    if (player->IsExhausted()) {
        DrawTextEx(font, "EXHAUSTED: wait for full recovery", {static_cast<float>(barX), static_cast<float>(hudY + 101)}, 10.0f, 1.0f, ORANGE);
    } else if (stRatio <= 0.25f) {
        DrawTextEx(font, "LOW: save enough stamina to dodge", {static_cast<float>(barX), static_cast<float>(hudY + 101)}, 10.0f, 1.0f, YELLOW);
    }

    // Ve o vu khi (Weapon Slot) o goc duoi ben phai
    WeaponData weapon = player->GetCurrentWeapon();

    int wWidth = 160;
    int wHeight = 70;
    int wX = screenWidth - wWidth - 20;
    int wY = screenHeight - wHeight - 20;

    // Background vu khi
    DrawRectangle(wX, wY, wWidth, wHeight, Fade(BLACK, 0.6f));
    DrawRectangleLines(wX, wY, wWidth, wHeight, weapon.color);

    // Icon don gian bang hinh chu nhat mau vu khi
    DrawRectangle(wX + 15, wY + 15, 40, 40, weapon.color);

    // Ten vu khi
    DrawTextEx(font, weapon.name.c_str(), {static_cast<float>(wX + 65), static_cast<float>(wY + 17)}, 18.0f, 1.0f, WHITE);

    // Phim tat de doi
    DrawTextEx(font, "[1] [2] [3]", {static_cast<float>(wX + 65), static_cast<float>(wY + 44)}, 11.0f, 1.0f, LIGHTGRAY);

    // Huong dan aim ngan gon de nguoi choi tu phat hien co che ma khong can mo menu.
    const bool hardAim = IsHardAimTargetValid();
    Color aimColor = hardAim ? YELLOW : LIGHTGRAY;
    const char* aimText = hardAim ? "AIM LOCKED  [Q/E SWITCH]" : "TAB: AIM LOCK";
    DrawTextEx(font, aimText, {static_cast<float>(hudX + 5), static_cast<float>(hudY + hudHeight + 8)},
               14.0f, 1.0f, aimColor);
}
