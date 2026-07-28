#pragma once
#include "Character.h"

// 3 giai doan cua don chem: Windup (vung len) -> Active (hitbox bat) -> Recovery (thu kiem ve)
// Chi bat hitbox trong Active de tranh cam giac "an gian"
enum class AttackPhase { NONE, WINDUP, ACTIVE, RECOVERY };

class Player : public Character {
public:
    Player(Vector3 startPos);

    void Update(float deltaTime) override;
    void Draw() override;

    void HandleInput(float deltaTime);
    void TryAttack();
    void TryDodge();

    bool IsAttackHitboxActive() const { return attackPhase == AttackPhase::ACTIVE; }
    float GetStamina() const { return stamina; }
    float GetMaxStamina() const { return maxStamina; }

protected:
    void OnHurt(Vector3 knockbackDir) override;
    void OnDeath() override;

private:
    void UpdateAttackState(float deltaTime);
    void UpdateStamina(float deltaTime);

    // --- Combat timing (giay) - chinh lai cho vua tay khi playtest ---
    static constexpr float WINDUP_DURATION = 0.15f;
    static constexpr float ACTIVE_DURATION = 0.12f;
    static constexpr float RECOVERY_DURATION = 0.25f;
    static constexpr float DODGE_STAMINA_COST = 25.0f;
    static constexpr float STAMINA_REGEN_PER_SEC = 15.0f;

    AttackPhase attackPhase;
    float attackTimer;

    float stamina;
    float maxStamina;

    bool isDodging;
    float dodgeTimer;
    Vector3 dodgeDirection;
};
