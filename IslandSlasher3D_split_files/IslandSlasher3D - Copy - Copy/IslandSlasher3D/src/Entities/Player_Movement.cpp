// =====================================================================================
// Player_Movement.cpp
// CHUC NANG: Toan bo VAT LY DI CHUYEN cua Player - khong lien quan gi den combat/ve hinh.
//   - UpdateMovement(): gia toc/giam toc muot theo input WASD (goi tu HandleInput trong
//     Player_Core.cpp).
//   - TryDodge() + UpdateDodgeMovement(): kich hoat va thuc thi dong tac ne (i-frame, easing
//     toc do, backstep neu khong bam huong, huy combo dang do - "dodge canceling").
//   - TryJump() + UpdateGravity(): nhay len va roi xuong theo trong luc.
//   - ClampToIsland(): gioi han Player khong di ra ngoai ban kinh dao (goi tu Game.cpp).
// Neu sau nay ban muon chinh "cam giac di chuyen" (toc do, gia toc, do cao nhay, do dai
// dodge...) thi day la file DUY NHAT can mo.
// =====================================================================================
#include "Player.h"
#include "raymath.h"

void Player::UpdateMovement(float deltaTime, Vector3 wishDir, float speedMultiplier) {
    // Gia toc/giam toc muot thay vi di chuyen cung theo input:
    // co input -> velocity tien dan toi (wishDir * speed) voi ACCELERATION
    // khong input -> velocity giam dan ve 0 voi DECELERATION (truot nhe, khong dung khuyu)
    Vector3 targetVelocity = Vector3Scale(wishDir, speed * speedMultiplier);
    float rate = (Vector3Length(wishDir) > 0.0f) ? ACCELERATION : DECELERATION;

    Vector3 diff = Vector3Subtract(targetVelocity, velocity);
    float diffLen = Vector3Length(diff);
    float maxDelta = rate * deltaTime;

    if (diffLen <= maxDelta || diffLen < 0.0001f) {
        velocity = targetVelocity;
    } else {
        velocity = Vector3Add(velocity, Vector3Scale(Vector3Normalize(diff), maxDelta));
    }

    position.x += velocity.x * deltaTime;
    position.z += velocity.z * deltaTime;
}

void Player::ClampToIsland(Vector3 islandCenter, float islandRadius) {
    Vector3 fromCenter = Vector3Subtract(position, islandCenter);
    float dist = Vector3Length(fromCenter);
    // Tru bot 1 chut de Player khong dung sat mep nhin xuyen ra ngoai
    float maxDist = islandRadius - 1.0f;
    if (dist > maxDist && dist > 0.0001f) {
        Vector3 clamped = Vector3Scale(Vector3Normalize(fromCenter), maxDist);
        position = Vector3Add(islandCenter, clamped);
        // Cham dut van toc theo huong ra ngoai de khong bi "dinh" o bien
        velocity = Vector3Scale(velocity, 0.0f);
    }
}

void Player::TryDodge(Vector3 inputDir) {
    if (isDodging || isExhausted || stamina <= 0.0f) return;
    stamina -= DODGE_STAMINA_COST;
    if (stamina < 0.0f) isExhausted = true;

    isDodging = true;
    dodgeTimer = 0.0f;

    // Dodge Canceling: Huy don chem dang do de luot ngay lap tuc
    if (attackPhase != AttackPhase::NONE) {
        attackPhase = AttackPhase::NONE;
        attackTimer = 0.0f;
        comboStep = 0;
        attackBuffered = false;
        isHeavyAttack = false;
    }

    if (Vector3Length(inputDir) > 0.0f) {
        dodgeDirection = Vector3Normalize(inputDir);
        // Quay mat ve huong luot
        facingAngle = atan2f(dodgeDirection.x, dodgeDirection.z);
    } else {
        // Khong bam nut dieu huong -> Backstep (nhay lui ve sau)
        dodgeDirection = { -sinf(facingAngle), 0.0f, -cosf(facingAngle) };
    }
}

void Player::UpdateDodgeMovement(float deltaTime) {
    if (!isDodging) return;

    const float DODGE_DURATION = 0.2f;

    // Easing: Toc do giam dan tu 25 xuong 2 de tao cam giac luot muot ma va co luc
    float t = dodgeTimer / DODGE_DURATION;
    float currentSpeed = 25.0f + (2.0f - 25.0f) * t;

    dodgeTimer += deltaTime;

    Vector3 dodgeMove = Vector3Scale(dodgeDirection, currentSpeed * deltaTime);
    position.x += dodgeMove.x;
    position.z += dodgeMove.z;

    if (dodgeTimer >= DODGE_DURATION) {
        isDodging = false;
        dodgeTimer = 0.0f;
    }
}

void Player::TryJump() {
    // Chi cho phep nhay khi dang o tren mat dat (y <= 0)
    if (position.y <= 0.0f && !isDodging) {
        verticalVelocity = JUMP_FORCE;
    }
}

void Player::UpdateGravity(float deltaTime) {
    // Luon ap dung trong luc vao moi khung hinh, bat ke dang chem hay dang luot
    verticalVelocity -= GRAVITY * deltaTime;
    position.y += verticalVelocity * deltaTime;
    if (position.y < 0.0f) {
        position.y = 0.0f;
        verticalVelocity = 0.0f;
    }
}
