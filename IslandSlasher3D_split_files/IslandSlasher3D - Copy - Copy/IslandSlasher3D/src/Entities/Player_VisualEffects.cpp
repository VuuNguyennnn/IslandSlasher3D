// =====================================================================================
// Player_VisualEffects.cpp
// CHUC NANG: Toan bo phan VE HINH cua Player - hoan toan khong doi state, chi DOC state
//   da duoc tinh o cac file khac (Player_Combat.cpp, Player_Movement.cpp) roi ve ra man hinh.
//   - Draw(): ve cube placeholder cho than Player, hitbox kiem (debug), duong kiem, cham
//     danh dau combo step, hao quang Heavy Attack, chi bao dang sac don nang, va vet kiem (B2).
//   - UpdateSwordTrail(): duy nhat ham trong file nay CO thay doi state (them/xoa diem trong
//     deque swordTrail) - de canh no cung Draw() vi ca 2 phuc vu chung 1 hieu ung "vet kiem".
// Day la file DUY NHAT can sua khi thay the cube/sphere placeholder bang model 3D that
// (xem IslandSlasher3D_Roadmap_v2.md - luc do them model se khong dung gi den 3 file con lai.
// =====================================================================================
#include "Player.h"
#include "raymath.h"

void Player::Draw() {
    // TODO: thay bang model/animation that. Tam thoi ve cube placeholder.
    Color playerColor = !isAlive ? GRAY : (IsHurtFlashing() ? RED : BLUE);
    DrawCube(position, 0.6f, 1.8f, 0.6f, playerColor);

    // Debug: hien hitbox kiem that (theo dau kiem, khong phai quanh than Player nua)
    if (IsAttackHitboxActive()) {
        Vector3 swordPos = GetSwordHitboxPosition();
        DrawSphereWires(swordPos, GetSwordHitboxRadius(), 6, 6, RED);
    }

    // Ve duong kiem (hinh anh kiem don gian bang line)
    if (attackPhase != AttackPhase::NONE && attackPhase != AttackPhase::COOLDOWN) {
        Vector3 swordBase = Vector3Add(position, {0.0f, 1.0f, 0.0f}); // Tu giua nguoi
        Vector3 swordTip = GetSwordHitboxPosition();
        DrawLine3D(swordBase, swordTip, GetCurrentWeapon().color);
    }

    // Debug: so thu tu combo tren dau Player, xoa khi da co UI/animation that.
    // Vang thuong cho don 1/2, cam cho don 3, do ruc (+ to hon) rieng cho Finisher hoan hao (B3).
    if (comboStep > 0 && !isHeavyAttack && attackPhase != AttackPhase::NONE && attackPhase != AttackPhase::COOLDOWN) {
        Vector3 textPos = Vector3Add(position, {0.0f, 2.2f, 0.0f});
        Color markerColor = (comboStep == 2) ? (IsFinisherHit() ? RED : ORANGE) : YELLOW;
        float markerSize = (comboStep == 2 && IsFinisherHit()) ? 0.13f : 0.08f;
        DrawSphere(textPos, markerSize, markerColor);
    }

    // B1: danh dau don Heavy dang thuc hien - hao quang tim/do lon quanh Player, de nhan biet
    // khac han don thuong ke ca chua co model that.
    if (isHeavyAttack && attackPhase != AttackPhase::NONE && attackPhase != AttackPhase::COOLDOWN) {
        DrawSphereWires(Vector3Add(position, {0, 1.0f, 0}), 1.0f, 8, 8, PURPLE);
    }

    // B1: chi bao "sac" don nang khi dang giu chuot - vong tron mo rong dan tren dau Player,
    // chuyen sang mau trang sang khi da du nguong (san sang nha Heavy Attack neu tha chuot ngay).
    if (IsChargingHeavyAttack()) {
        float ratio = GetHeavyChargeRatio();
        Vector3 chargePos = Vector3Add(position, {0.0f, 2.4f, 0.0f});
        Color chargeColor = (ratio >= 1.0f) ? WHITE : Fade(PURPLE, 0.4f + ratio * 0.6f);
        DrawSphereWires(chargePos, 0.15f + ratio * 0.25f, 6, 6, chargeColor);
    }

    // B2: vet kiem - noi cac diem da luu bang line, mo dan theo tuoi (diem cang cu cang mo).
    // Ve nhu 1 chuoi doan thang don gian (khong can model/texture that) nhung du de "an gian"
    // cam giac co duong kiem luot qua khong gian.
    const std::deque<TrailPoint>& trail = swordTrail;
    for (size_t i = 1; i < trail.size(); ++i) {
        float ageRatio = trail[i].age / TRAIL_LIFETIME; // 0 = moi, 1 = sap bien mat
        float alpha = 1.0f - Clamp(ageRatio, 0.0f, 1.0f);
        Color trailColor = Fade(GetCurrentWeapon().color, alpha * 0.85f);
        DrawLine3D(trail[i - 1].pos, trail[i].pos, trailColor);
    }
}

void Player::UpdateSwordTrail(float deltaTime) {
    // Chi lay mau diem moi trong luc hitbox that su "bat" (ACTIVE) - dung dung luc kiem
    // dang vung nhanh nhat, cung la luc can hieu ung "vet mo" ro nhat.
    if (attackPhase == AttackPhase::ACTIVE) {
        swordTrail.push_back({ GetSwordHitboxPosition(), 0.0f });
    }

    // "Gia hoa" toan bo diem trong trail, xoa diem da qua TRAIL_LIFETIME o dau deque
    // (diem cu nhat luon nam o dau vi push_back them vao cuoi -> pop_front la O(1)).
    for (auto& p : swordTrail) p.age += deltaTime;
    while (!swordTrail.empty() && swordTrail.front().age >= TRAIL_LIFETIME) {
        swordTrail.pop_front();
    }
}
