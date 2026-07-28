#pragma once
#include "raylib.h"
#include <vector>
#include <memory>

class Player;
class Enemy;

// He thong kiem tra va cham giua Player va Enemy.
// Tach rieng khoi Player/Enemy de tuan thu Single Responsibility:
// Player/Enemy chi biet "minh dang danh" hay "minh bi danh", khong tu kiem tra va cham.
namespace Combat {

    // Duoc goi moi frame tu Game::Update(). Dung SpatialGrid de chi kiem tra
    // Enemy nam trong ban kinh gan Player thay vi toan bo danh sach.
    void CheckPlayerAttackVsEnemies(Player& player,
                                     std::vector<std::unique_ptr<Enemy>>& enemies);

    // Kiem tra va cham don gian giua 2 hinh cau (bounding sphere)
    bool SphereCollision(Vector3 posA, float radiusA, Vector3 posB, float radiusB);

} // namespace Combat
