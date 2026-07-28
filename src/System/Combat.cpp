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

void CheckPlayerAttackVsEnemies(Player& player,
                                 std::vector<std::unique_ptr<Enemy>>& enemies) {
    if (!player.IsAttackHitboxActive()) return;

    // TODO: thay vong lap toan bo enemies bang SpatialGrid::QueryNearby(player.GetPosition())
    // khi so luong enemy len toi vai chuc con. Gio de vong lap don gian truoc de chay dung logic.
    for (auto& enemy : enemies) {
        if (!enemy->IsAlive()) continue;

        // TODO: thay bang hitbox thuc (vi tri dau kiem, khong phai vi tri Player)
        Vector3 swordApprox = player.GetPosition();
        if (SphereCollision(swordApprox, 1.2f, enemy->GetPosition(), enemy->GetBoundingRadius())) {
            Vector3 knockDir = Vector3Normalize(
                Vector3Subtract(enemy->GetPosition(), player.GetPosition()));
            enemy->TakeDamage(/*amount=*/10.0f, knockDir);
        }
    }
}

} // namespace Combat
