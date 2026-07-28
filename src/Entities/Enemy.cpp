#include "Enemy.h"
#include "raymath.h"

Enemy::Enemy(Vector3 startPos, float detectRadius, float attackRadius)
    : Character(startPos, /*maxHp=*/40.0f, /*moveSpeed=*/2.5f),
      state(EnemyState::IDLE), stateTimer(0.0f),
      detectRadius(detectRadius), attackRadius(attackRadius),
      patrolTarget(startPos), knockbackVelocity({0, 0, 0}) {}

void Enemy::Update(float deltaTime) {
    // Goi rieng qua UpdateAI(deltaTime, playerPos) tu Game.cpp/Combat.cpp
    // vi Enemy can biet vi tri Player de Chase/Attack.
}

void Enemy::UpdateAI(float deltaTime, Vector3 playerPosition) {
    if (!isAlive && state != EnemyState::DEAD) {
        state = EnemyState::DEAD;
        stateTimer = 0.0f;
    }

    stateTimer += deltaTime;

    switch (state) {
        case EnemyState::IDLE:    UpdateIdle(deltaTime); break;
        case EnemyState::PATROL:  UpdatePatrol(deltaTime); break;
        case EnemyState::CHASE:   UpdateChase(deltaTime, playerPosition); break;
        case EnemyState::ATTACK:  UpdateAttack(deltaTime, playerPosition); break;
        case EnemyState::HURT:    UpdateHurt(deltaTime); break;
        case EnemyState::DEAD:    break; // cho ShouldBeRemoved() xu ly
    }
}

void Enemy::Draw() {
    Color color;
    switch (state) {
        case EnemyState::CHASE:  color = ORANGE; break;
        case EnemyState::ATTACK: color = RED; break;
        case EnemyState::HURT:   color = PINK; break;
        case EnemyState::DEAD:   color = DARKGRAY; break;
        default:                 color = MAROON; break;
    }
    DrawCube(position, 0.7f, 1.5f, 0.7f, color);
}

bool Enemy::ShouldBeRemoved() const {
    return state == EnemyState::DEAD && stateTimer >= DEATH_LINGER_DURATION;
}

void Enemy::UpdateIdle(float deltaTime) {
    // TODO: sau X giay dung yen -> chuyen sang PATROL voi 1 diem ngau nhien quanh spawn
}

void Enemy::UpdatePatrol(float deltaTime) {
    // TODO: di chuyen ve patrolTarget; toi noi -> quay lai IDLE
    // Neu khoang cach toi player < detectRadius -> chuyen CHASE
}

void Enemy::UpdateChase(float deltaTime, Vector3 playerPosition) {
    Vector3 toPlayer = Vector3Subtract(playerPosition, position);
    float dist = Vector3Length(toPlayer);

    if (dist <= attackRadius) {
        state = EnemyState::ATTACK;
        stateTimer = 0.0f;
        return;
    }
    if (dist > detectRadius * 1.5f) {
        // Player chay qua xa -> bo cuoc, ve lai PATROL
        state = EnemyState::PATROL;
        stateTimer = 0.0f;
        return;
    }

    Vector3 dir = Vector3Normalize(toPlayer);
    facingAngle = atan2f(dir.x, dir.z);
    position = Vector3Add(position, Vector3Scale(dir, speed * deltaTime));
}

void Enemy::UpdateAttack(float deltaTime, Vector3 playerPosition) {
    // TODO: giong Player - nen co Windup/Active/Recovery rieng cho Enemy
    // Sau khi danh xong, kiem tra lai khoang cach de quyet dinh CHASE tiep hay ATTACK lai
}

void Enemy::UpdateHurt(float deltaTime) {
    // Ap dung knockbackVelocity giam dan (Lerp ve 0), khoa dieu khien AI
    if (stateTimer >= HURT_STAGGER_DURATION) {
        state = EnemyState::CHASE;
        stateTimer = 0.0f;
    }
}

void Enemy::OnHurt(Vector3 knockbackDir) {
    state = EnemyState::HURT;
    stateTimer = 0.0f;
    knockbackVelocity = Vector3Scale(knockbackDir, 4.0f);
}

void Enemy::OnDeath() {
    state = EnemyState::DEAD;
    stateTimer = 0.0f;
}
