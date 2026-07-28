#include "Player.h"
#include "raymath.h"

Player::Player(Vector3 startPos)
    : Character(startPos, /*maxHp=*/100.0f, /*moveSpeed=*/5.0f),
      attackPhase(AttackPhase::NONE), attackTimer(0.0f),
      stamina(100.0f), maxStamina(100.0f),
      isDodging(false), dodgeTimer(0.0f), dodgeDirection({0, 0, 0}) {}

void Player::Update(float deltaTime) {
    if (!isAlive) return;

    HandleInput(deltaTime);
    UpdateAttackState(deltaTime);
    UpdateStamina(deltaTime);

    // TODO: xu ly dodge di chuyen (lerp theo dodgeDirection trong dodgeTimer)
}

void Player::Draw() {
    // TODO: thay bang model/animation that. Tam thoi ve capsule/cube placeholder.
    DrawCube(position, 0.6f, 1.8f, 0.6f, isAlive ? BLUE : GRAY);

    // Debug: hien hitbox luc Active de de playtest can chinh timing
    if (IsAttackHitboxActive()) {
        Vector3 forward = { sinf(facingAngle), 0.0f, cosf(facingAngle) };
        Vector3 swordPos = Vector3Add(position, Vector3Scale(forward, 1.2f));
        DrawSphereWires(swordPos, 0.8f, 6, 6, RED);
    }
}

void Player::HandleInput(float deltaTime) {
    Vector3 move = { 0.0f, 0.0f, 0.0f };
    // Camera dat sau lung Player va nhin ve huong +Z (xem CameraManager),
    // nen "tien" (W) phai la +Z, khong phai -Z nhu ban dau.
    if (IsKeyDown(KEY_W)) move.z += 1.0f;
    if (IsKeyDown(KEY_S)) move.z -= 1.0f;
    if (IsKeyDown(KEY_A)) move.x += 1.0f;
    if (IsKeyDown(KEY_D)) move.x -= 1.0f;

    if (Vector3Length(move) > 0.0f) {
        move = Vector3Normalize(move);
        facingAngle = atan2f(move.x, move.z);
        if (!isDodging && attackPhase == AttackPhase::NONE) {
            position = Vector3Add(position, Vector3Scale(move, speed * deltaTime));
        }
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) TryAttack();
    if (IsKeyPressed(KEY_SPACE)) TryDodge();
}

void Player::TryAttack() {
    // Chi cho phep danh don moi khi khong dang trong chuoi danh/dodge hien tai
    if (attackPhase == AttackPhase::NONE && !isDodging) {
        attackPhase = AttackPhase::WINDUP;
        attackTimer = 0.0f;
    }
}

void Player::TryDodge() {
    if (isDodging || stamina < DODGE_STAMINA_COST) return;
    stamina -= DODGE_STAMINA_COST;
    isDodging = true;
    dodgeTimer = 0.0f;
    dodgeDirection = { sinf(facingAngle), 0.0f, cosf(facingAngle) };
    // TODO: them i-frame (bat kha thi bien miendich va cham) trong luc dodge
}

void Player::UpdateAttackState(float deltaTime) {
    if (attackPhase == AttackPhase::NONE) return;

    attackTimer += deltaTime;
    switch (attackPhase) {
        case AttackPhase::WINDUP:
            if (attackTimer >= WINDUP_DURATION) {
                attackPhase = AttackPhase::ACTIVE;
                attackTimer = 0.0f;
            }
            break;
        case AttackPhase::ACTIVE:
            if (attackTimer >= ACTIVE_DURATION) {
                attackPhase = AttackPhase::RECOVERY;
                attackTimer = 0.0f;
            }
            break;
        case AttackPhase::RECOVERY:
            if (attackTimer >= RECOVERY_DURATION) {
                attackPhase = AttackPhase::NONE;
                attackTimer = 0.0f;
            }
            break;
        default:
            break;
    }
}

void Player::UpdateStamina(float deltaTime) {
    if (!isDodging && stamina < maxStamina) {
        stamina += STAMINA_REGEN_PER_SEC * deltaTime;
        if (stamina > maxStamina) stamina = maxStamina;
    }
}

void Player::OnHurt(Vector3 knockbackDir) {
    // TODO: knockback player, phat animation stagger, rung camera nhe
}

void Player::OnDeath() {
    // TODO: trigger GameState::LOSE tu Game.cpp (qua callback hoac observer)
}
