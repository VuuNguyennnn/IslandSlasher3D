#pragma once
#include "raylib.h"

// Class co so cho moi thuc the co the chien dau (Player, Enemy, Boss)
class Character {
public:
    Character(Vector3 startPos, float maxHp, float moveSpeed)
        : position(startPos), hp(maxHp), maxHp(maxHp), speed(moveSpeed),
          facingAngle(0.0f), isAlive(true) {}

    virtual ~Character() = default;

    virtual void Update(float deltaTime) = 0;
    virtual void Draw() = 0;

    // Goi khi bi trung don. Enemy/Player se override de xu ly Hurt state, knockback...
    virtual void TakeDamage(float amount, Vector3 knockbackDir) {
        if (!isAlive) return;
        hp -= amount;
        if (hp <= 0.0f) {
            hp = 0.0f;
            isAlive = false;
            OnDeath();
        } else {
            OnHurt(knockbackDir);
        }
    }

    Vector3 GetPosition() const { return position; }
    void SetPosition(Vector3 newPos) { position = newPos; }
    float GetHp() const { return hp; }
    float GetMaxHp() const { return maxHp; }
    bool IsAlive() const { return isAlive; }
    float GetFacingAngle() const { return facingAngle; }

    // Ban cau bao quanh nhan vat, dung cho Combat/SpatialGrid
    virtual float GetBoundingRadius() const { return 0.5f; }

protected:
    virtual void OnHurt(Vector3 knockbackDir) {}
    virtual void OnDeath() {}

    Vector3 position;
    float hp;
    float maxHp;
    float speed;
    float facingAngle; // Radian, huong nhan vat dang quay mat toi
    bool isAlive;
};
