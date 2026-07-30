#include "Combat.h"
#include "../Entities/Player.h"
#include "../Entities/Enemy.h"
#include "raymath.h"

namespace Combat {

bool SphereCollision(Vector3 posA, float radiusA, Vector3 posB, float radiusB) {
    float distSq = Vector3DistanceSqr(posA, posB);
    float radiusSum = radiusA + radiusB;
    return distSq <= (radiusSum * radiusSum);
}

bool SweptSphereCollision(Vector3 startPos, Vector3 endPos, float sweepRadius,
                           Vector3 targetPos, float targetRadius) {
    // Tim diem gan nhat tren doan thang [startPos, endPos] toi targetPos (hinh chieu vuong goc,
    // ket hop clamp t ve [0, 1] de khong "tran" ra ngoai doan thang), roi kiem tra khoang cach
    // tu diem do toi targetPos nhu 1 phep test sphere-sphere thong thuong.
    Vector3 segment = Vector3Subtract(endPos, startPos);
    float segLenSq = Vector3DotProduct(segment, segment);

    float t = 0.0f;
    if (segLenSq > 0.0001f) { // doan thang co do dai dang ke (kiem thuc su di chuyen trong frame nay)
        t = Vector3DotProduct(Vector3Subtract(targetPos, startPos), segment) / segLenSq;
        t = Clamp(t, 0.0f, 1.0f);
    }
    // segLenSq gan 0 (kiem gan nhu dung yen trong frame nay) -> t = 0, closest = startPos,
    // tuong duong quay ve kiem tra point-sphere binh thuong tai startPos.

    Vector3 closestPoint = Vector3Add(startPos, Vector3Scale(segment, t));
    float distSq = Vector3DistanceSqr(closestPoint, targetPos);
    float radiusSum = sweepRadius + targetRadius;
    return distSq <= (radiusSum * radiusSum);
}

// Kiem tra enemy co cham vao THANH KIEM hay khong. Hitbox kiem la 1 capsule tu tay cam
// (swordBase) den dau kiem (swordTip), khong phai chi la 1 qua cau o dau kiem. Dieu nay
// quan trong nhat khi Player dung sat enemy: luc do luoi kiem cat qua than quai du dau kiem
// co the da vuot qua, nam qua cao, hoac dang o ben kia muc tieu.
static bool CapsuleHitsSphere(Vector3 capsuleBase, Vector3 capsuleTip, float capsuleRadius,
                              Vector3 targetPos, float targetRadius) {
    Vector3 blade = Vector3Subtract(capsuleTip, capsuleBase);
    float bladeLengthSq = Vector3DotProduct(blade, blade);
    float t = 0.0f;
    if (bladeLengthSq > 0.0001f) {
        t = Vector3DotProduct(Vector3Subtract(targetPos, capsuleBase), blade) / bladeLengthSq;
        t = Clamp(t, 0.0f, 1.0f);
    }

    Vector3 nearestPoint = Vector3Add(capsuleBase, Vector3Scale(blade, t));
    float combinedRadius = capsuleRadius + targetRadius;
    return Vector3DistanceSqr(nearestPoint, targetPos) <= combinedRadius * combinedRadius;
}

bool CheckPlayerAttackVsEnemies(Player& player,
                                 std::vector<std::unique_ptr<Enemy>>& enemies) {
    if (!player.IsAttackHitboxActive()) return false;

    // TODO: thay vong lap toan bo enemies bang SpatialGrid::QueryNearby(player.GetPosition())
    // khi so luong enemy len toi vai chuc con. Gio de vong lap don gian truoc de chay dung logic.
    Vector3 swordPos = player.GetSwordHitboxPosition();
    float swordRadius = player.GetSwordHitboxRadius();

    // A4: neu frame truoc cung dang ACTIVE thi co "doan duong" prev->current de swept-check,
    // tranh xuyen qua enemy nho khi vu khi nhanh/FPS thap. Neu day la frame dau tien vao ACTIVE
    // (chua co prev hop le) thi rot ve kiem tra point-sphere binh thuong tai swordPos.
    bool hasSweep = player.HasValidPrevSwordHitbox();
    Vector3 prevSwordPos = hasSweep ? player.GetSwordHitboxPrevPosition() : swordPos;
    Vector3 swordBase = Vector3Add(player.GetPosition(), { 0.0f, 1.0f, 0.0f });

    bool hitOccurred = false;
    for (auto& enemy : enemies) {
        if (!enemy->IsAlive()) continue;
        if (player.HasHitEnemyThisSwing(enemy.get())) continue; // da trung nhat chem nay roi

        // Ket hop 2 phep test:
        // 1. Capsule cho ca THANH kiem o frame hien tai (fix danh sat nhung khong trung).
        // 2. Swept sphere cho DAU kiem di chuyen giua 2 frame (chong xuyen qua o FPS thap).
        bool collided = CapsuleHitsSphere(swordBase, swordPos, swordRadius,
                                               enemy->GetPosition(), enemy->GetBoundingRadius()) ||
                        SweptSphereCollision(prevSwordPos, swordPos, swordRadius,
                                             enemy->GetPosition(), enemy->GetBoundingRadius());

        if (collided) {
            Vector3 knockDir = Vector3Normalize(
                Vector3Subtract(enemy->GetPosition(), player.GetPosition()));

            // B1/B3: Heavy Attack va Finisher (combo 3 hoan hao) day lui enemy manh hon don
            // thuong. Enemy::OnHurt nhan knockbackDir roi tu nhan them 1 he so co dinh, nen o day
            // chi can "phong dai" do dai vector huong truoc khi truyen xuong - khong can sua
            // Character/Enemy de biet ve cac loai don danh nay.
            float knockMult = 1.0f;
            if (player.IsHeavyAttack()) knockMult = 1.8f;
            else if (player.IsFinisherHit()) knockMult = 1.6f;

            enemy->TakeDamage(player.GetAttackDamage(), Vector3Scale(knockDir, knockMult));
            player.RegisterHitEnemyThisSwing(enemy.get());
            hitOccurred = true;
        }
    }
    return hitOccurred;
}

bool CheckEnemyAttacksVsPlayer(Player& player,
                               std::vector<std::unique_ptr<Enemy>>& enemies) {
    if (!player.IsAlive()) return false;

    bool damageOccurred = false;
    for (auto& enemy : enemies) {
        if (!enemy->IsAlive() || !enemy->IsAttackHitboxActive() || enemy->HasHitPlayerThisSwing()) continue;

        Vector3 weaponBase = enemy->GetWeaponBasePosition();
        Vector3 weaponTip = enemy->GetWeaponTipPosition();
        float weaponRadius = enemy->GetAttackHitboxRadius();
        bool capsuleHit = CapsuleHitsSphere(weaponBase, weaponTip, weaponRadius,
                                             player.GetPosition(), player.GetBoundingRadius());
        bool sweptTipHit = enemy->HasPreviousWeaponTip() &&
            SweptSphereCollision(enemy->GetPreviousWeaponTipPosition(), weaponTip, weaponRadius,
                                 player.GetPosition(), player.GetBoundingRadius());
        if (!capsuleHit && !sweptTipHit) continue;

        // I-frame thanh cong tieu thu ca nhat chem. Neu khong danh dau o day, Player co the
        // bi trung o frame ngay sau khi i-frame ket thuc du da luot xuyen qua luoi kiem.
        enemy->RegisterHitPlayerThisSwing();
        if (player.IsInvincible()) continue;

        Vector3 knockback = Vector3Subtract(player.GetPosition(), enemy->GetPosition());
        knockback.y = 0.0f;
        if (Vector3LengthSqr(knockback) < 0.0001f) {
            knockback = { sinf(enemy->GetFacingAngle()), 0.0f, cosf(enemy->GetFacingAngle()) };
        }
        player.TakeDamage(enemy->GetAttackDamage(), knockback);
        damageOccurred = true;
    }
    return damageOccurred;
}

} // namespace Combat
