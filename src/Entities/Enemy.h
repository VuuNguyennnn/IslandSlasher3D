#pragma once
#include "Character.h"

// FSM co ban. Da them Hurt/Death so voi ban ke hoach goc de combat co "phan hoi" ro rang hon
enum class EnemyState { IDLE, PATROL, CHASE, ATTACK, HURT, DEAD };

class Enemy : public Character {
public:
    Enemy(Vector3 startPos, float detectRadius = 8.0f, float attackRadius = 1.5f);

    void Update(float deltaTime) override;
    void Draw() override;

    // Player.h se duoc forward-declare o Combat.cpp, khong include truc tiep o day
    void UpdateAI(float deltaTime, Vector3 playerPosition);

    EnemyState GetState() const { return state; }
    bool ShouldBeRemoved() const; // true khi da het animation chet, cho phep xoa khoi vector

protected:
    void OnHurt(Vector3 knockbackDir) override;
    void OnDeath() override;

private:
    void UpdateIdle(float deltaTime);
    void UpdatePatrol(float deltaTime);
    void UpdateChase(float deltaTime, Vector3 playerPosition);
    void UpdateAttack(float deltaTime, Vector3 playerPosition);
    void UpdateHurt(float deltaTime);

    EnemyState state;
    float stateTimer;

    float detectRadius;
    float attackRadius;

    Vector3 patrolTarget;
    Vector3 knockbackVelocity;

    static constexpr float HURT_STAGGER_DURATION = 0.3f;
    static constexpr float DEATH_LINGER_DURATION = 1.0f; // giu xac lai 1s truoc khi xoa (cho fade-out)
};
