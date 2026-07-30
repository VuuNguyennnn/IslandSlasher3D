#pragma once
#include "Character.h"

// FSM co ban. Da them Hurt/Death so voi ban ke hoach goc de combat co "phan hoi" ro rang hon
enum class EnemyState { IDLE, PATROL, ALERT, CHASE, ATTACK, RETURN, HURT, DEAD };
enum class EnemyAttackPhase { NONE, WINDUP, ACTIVE, RECOVERY };
enum class EnemyVariant { GRUNT, SCOUT, BRUTE };

class Enemy : public Character {
public:
    explicit Enemy(Vector3 startPos, EnemyVariant variant = EnemyVariant::GRUNT);

    void Update(float deltaTime) override;
    void Draw() override;

    // Player.h se duoc forward-declare o Combat.cpp, khong include truc tiep o day
    void UpdateAI(float deltaTime, Vector3 playerPosition);

    EnemyState GetState() const { return state; }
    bool ShouldBeRemoved() const; // true khi da het animation chet, cho phep xoa khoi vector

    // Cube placeholder co kich thuoc 0.7 x 1.5 x 0.7, nen ban kinh 0.5 cua Character
    // qua nho va lam hitbox khong khop hinh anh. 0.9 phu het than cube.
    float GetBoundingRadius() const override { return 0.9f; }

    // Duoc dung o muc 2.2 de Combat chi gay damage cho Player dung luc don quai ACTIVE.
    bool IsAttackHitboxActive() const { return attackPhase == EnemyAttackPhase::ACTIVE; }
    float GetAttackDamage() const { return attackDamage; }
    float GetAttackRange() const { return attackRadius; }
    EnemyVariant GetVariant() const { return variant; }
    bool ConsumeAlertTriggered();

    // Hitbox vũ khí dùng chung cho Combat va Draw. Capsule tu tay cam den dau vu khi khop
    // voi animation Windup/Active/Recovery, thay vi damage quanh than Enemy.
    Vector3 GetWeaponBasePosition() const;
    Vector3 GetWeaponTipPosition() const;
    float GetAttackHitboxRadius() const { return attackHitboxRadius; }
    Vector3 GetPreviousWeaponTipPosition() const { return previousWeaponTipPosition; }
    bool HasPreviousWeaponTip() const { return previousWeaponTipValid; }
    bool HasHitPlayerThisSwing() const { return hitPlayerThisSwing; }
    void RegisterHitPlayerThisSwing() { hitPlayerThisSwing = true; }

protected:
    void OnHurt(Vector3 knockbackDir) override;
    void OnDeath() override;

private:
    void UpdateIdle(float deltaTime, Vector3 playerPosition);
    void UpdatePatrol(float deltaTime, Vector3 playerPosition);
    void UpdateAlert(float deltaTime, Vector3 playerPosition);
    void UpdateChase(float deltaTime, Vector3 playerPosition);
    void UpdateAttack(float deltaTime, Vector3 playerPosition);
    void UpdateReturn(float deltaTime);
    void UpdateHurt(float deltaTime);
    Vector3 GetWeaponDirection() const;

    EnemyState state;
    float stateTimer;

    float detectRadius;
    float attackRadius;
    float attackDamage;
    float attackHitboxRadius;

    Vector3 patrolTarget;
    Vector3 spawnPosition;
    Vector3 knockbackVelocity;
    EnemyVariant variant;
    float idleDuration;
    bool alertTriggered;

    EnemyAttackPhase attackPhase;
    float attackTimer;
    Vector3 previousWeaponTipPosition;
    bool previousWeaponTipValid;
    bool hitPlayerThisSwing;

    static constexpr float HURT_STAGGER_DURATION = 0.3f;
    static constexpr float KNOCKBACK_DECAY_PER_SEC = 9.0f;
    static constexpr float KNOCKBACK_STOP_SPEED = 0.08f;
    static constexpr float DEATH_LINGER_DURATION = 1.0f; // giu xac lai 1s truoc khi xoa (cho fade-out)
    static constexpr float IDLE_DURATION = 1.5f;
    static constexpr float PATROL_RADIUS = 3.5f;
    static constexpr float PATROL_ARRIVAL_DISTANCE = 0.25f;
    static constexpr float ALERT_DURATION = 0.60f;
    static constexpr float MAX_LEASH_DISTANCE = 13.0f;
    static constexpr float RETURN_ARRIVAL_DISTANCE = 0.35f;
    static constexpr float ATTACK_WINDUP_DURATION = 0.35f;
    static constexpr float ATTACK_ACTIVE_DURATION = 0.16f;
    static constexpr float ATTACK_RECOVERY_DURATION = 0.55f;
};
