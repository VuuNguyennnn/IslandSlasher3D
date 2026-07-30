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
    bool CheckPlayerAttackVsEnemies(Player& player,
                                     std::vector<std::unique_ptr<Enemy>>& enemies);

    // Kiem tra capsule vu khi Enemy trong Active frame voi Player. Tra ve true chi khi
    // Player that su nhan damage; dodge i-frame se tieu thu don nhung khong tru mau.
    bool CheckEnemyAttacksVsPlayer(Player& player,
                                    std::vector<std::unique_ptr<Enemy>>& enemies);

    // Kiem tra va cham don gian giua 2 hinh cau (bounding sphere)
    bool SphereCollision(Vector3 posA, float radiusA, Vector3 posB, float radiusB);

    // A4: Swept-collision - kiem tra 1 "vien dan" hinh cau ban kinh sweepRadius di chuyen
    // tu startPos den endPos (doan duong hitbox kiem di trong 1 frame) co cham hinh cau
    // (targetPos, targetRadius) hay khong, thay vi chi kiem tra 1 diem endPos duy nhat.
    // Can thiet vi vu khi nhanh (VD Twin Daggers 1.6x speed) hoac FPS thap co the khien
    // hitbox "nhay coc" qua enemy nho giua 2 frame neu chi test point-sphere thong thuong.
    bool SweptSphereCollision(Vector3 startPos, Vector3 endPos, float sweepRadius,
                               Vector3 targetPos, float targetRadius);

} // namespace Combat
