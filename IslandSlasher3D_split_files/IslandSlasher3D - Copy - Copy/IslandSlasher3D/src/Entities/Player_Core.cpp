// =====================================================================================
// Player_Core.cpp
// CHUC NANG: "Bo nao" dieu phoi cua Player moi frame.
//   - Constructor: khoi tao toan bo state ban dau.
//   - Update(): goi lan luot cac ham Update*/Handle* con (thu tu goi QUAN TRONG, xem comment
//     ben trong). Day la noi DUY NHAT nen doc dau tien khi debug "Player lam gi moi frame".
//   - HandleInput(): doc phim/chuot moi frame, quy doi thanh wishDir/lenh hanh dong,
//     roi goi cac ham TryAttack/TryDodge/TryJump/SwitchWeapon (dinh nghia o cac file khac).
//   - UpdateStamina(): hoi phuc the luc theo thoi gian.
//   - OnHurt()/OnDeath(): hook duoc Character::TakeDamage() goi khi Player bi trung don.
// KHONG chua: logic di chuyen thuc te (Player_Movement.cpp), logic combat/vu khi
//   (Player_Combat.cpp), ve hinh (Player_VisualEffects.cpp).
// =====================================================================================
#include "Player.h"
#include "raymath.h"

Player::Player(Vector3 startPos)
    : Character(startPos, /*maxHp=*/100.0f, /*moveSpeed=*/5.0f),
      velocity({0, 0, 0}), verticalVelocity(0.0f),
      attackPhase(AttackPhase::NONE), attackTimer(0.0f),
      comboStep(0), attackBuffered(false),
      isHeavyAttack(false), heavyChargeTimer(0.0f), comboStreakClean(true),
      prevSwordHitboxPos({0, 0, 0}), prevSwordHitboxValid(false),
      stamina(100.0f), maxStamina(100.0f),
      isDodging(false), dodgeTimer(0.0f), dodgeDirection({0, 0, 0}),
      cameraYaw(0.0f), isExhausted(false), hurtFlashTimer(0.0f),
      aimTargetPosition({0, 0, 0}), hasAimTarget(false), hardAimActive(false) {
    inventory = {WeaponType::SWORD, WeaponType::GREATSWORD, WeaponType::DAGGER};
    currentWeaponIdx = 0;
}

void Player::Update(float deltaTime) {
    if (!isAlive) return;

    // A4: chup lai vi tri hitbox kiem CUOI FRAME TRUOC (tuc dau frame nay, truoc khi
    // UpdateAttackState() tien attackTimer). Chi hop le neu frame truoc CUNG dang ACTIVE -
    // neu frame nay moi vua chuyen sang ACTIVE thi chua co "doan duong" nao de quet ca.
    // PHAI o dau ham, truoc khi bat ky ham Update* nao khac thay doi attackPhase/attackTimer.
    prevSwordHitboxValid = (attackPhase == AttackPhase::ACTIVE);
    prevSwordHitboxPos = prevSwordHitboxValid ? GetSwordHitboxPosition() : Vector3{0, 0, 0};

    HandleInput(deltaTime);        // doc phim/chuot, kich hoat cac Try* (Player_Core.cpp goi ham o file khac)
    UpdateAttackState(deltaTime);  // (Player_Combat.cpp) tien FSM Windup/Active/Recovery/Cooldown
    UpdateStamina(deltaTime);      // (Player_Core.cpp) hoi phuc the luc
    if (hurtFlashTimer > 0.0f) hurtFlashTimer -= deltaTime;
    UpdateSwordTrail(deltaTime);   // (Player_VisualEffects.cpp) cap nhat vet kiem B2
    UpdateDodgeMovement(deltaTime);// (Player_Movement.cpp) di chuyen thuc te trong luc dodge
    UpdateGravity(deltaTime);      // (Player_Movement.cpp) trong luc + cham dat
}

void Player::HandleInput(float deltaTime) {
    Vector3 inputDir = { 0.0f, 0.0f, 0.0f };
    if (IsKeyDown(KEY_W)) inputDir.z += 1.0f;
    if (IsKeyDown(KEY_S)) inputDir.z -= 1.0f;
    if (IsKeyDown(KEY_A)) inputDir.x += 1.0f;
    if (IsKeyDown(KEY_D)) inputDir.x -= 1.0f;

    // A2: "khoa" huong chem trong luc Windup/Active de hitbox chem theo dung huong da cam ket
    // luc bat dau vung kiem, tranh truong hop dao WASD giua chung lam duong kiem bi lech/xoay.
    // Recovery va cac pha con lai van cho xoay tu do de nguoi choi ngam huong cho don combo tiep theo.
    bool canTurn = (attackPhase != AttackPhase::WINDUP && attackPhase != AttackPhase::ACTIVE);

    Vector3 wishDir = { 0.0f, 0.0f, 0.0f };
    if (Vector3Length(inputDir) > 0.0f) {
        inputDir = Vector3Normalize(inputDir);

        float s = sinf(cameraYaw);
        float c = cosf(cameraYaw);

        wishDir.x = inputDir.z * s + inputDir.x * c;
        wishDir.z = inputDir.z * c - inputDir.x * s;

        wishDir = Vector3Normalize(wishDir);
        if (canTurn && !hardAimActive) {
            facingAngle = atan2f(wishDir.x, wishDir.z);
        }
    }

    // Soft aim chi sua huong khi nguoi choi thuc su muon danh (giu/tha chuot hoac dang
    // trong animation). Hard aim thi giu huong lien tuc, ke ca khi strafing bang WASD.
    bool attackAimRequested = attackPhase != AttackPhase::NONE ||
                              IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
                              IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (hasAimTarget && canTurn && (hardAimActive || attackAimRequested)) {
        Vector3 toTarget = Vector3Subtract(aimTargetPosition, position);
        toTarget.y = 0.0f;
        if (Vector3LengthSqr(toTarget) > 0.0001f) {
            facingAngle = atan2f(toTarget.x, toTarget.z);
        }
    }

    // A3: con lai ATTACK_MOVE_MULTIPLIER toc do trong luc Windup/Active de don chem co "trong luong",
    // khong con luon full toc nhu di chuyen binh thuong. Recovery tra lai toc do binh thuong.
    float moveSpeedMultiplier = (attackPhase == AttackPhase::WINDUP || attackPhase == AttackPhase::ACTIVE)
        ? ATTACK_MOVE_MULTIPLIER : 1.0f;

    if (!isDodging) {
        UpdateMovement(deltaTime, wishDir, moveSpeedMultiplier); // dinh nghia o Player_Movement.cpp
    }

    // B1 - Heavy Attack: chi cho phep "sac" don nang khi dang ranh tay (attackPhase == NONE).
    // Giu chuot >= HEAVY_HOLD_THRESHOLD giay roi tha -> Heavy Attack (cham, damage cao).
    // Tha som hon nguong -> don thuong (danh ngay, mo dau chuoi combo nhu cu).
    // Neu dang giua 1 don combo (WINDUP/ACTIVE/RECOVERY), khong charge nua - bam la an ngay
    // (giu dung cam giac combo "mau tay" nhu truoc, chi Heavy moi can giu lau).
    if (attackPhase == AttackPhase::NONE && !isDodging) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) heavyChargeTimer += deltaTime;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            bool wantHeavy = heavyChargeTimer >= HEAVY_HOLD_THRESHOLD;
            TryAttack(wantHeavy); // dinh nghia o Player_Combat.cpp
            heavyChargeTimer = 0.0f;
        }
    } else {
        heavyChargeTimer = 0.0f;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) TryAttack(false);
    }
    if (IsKeyPressed(KEY_LEFT_SHIFT)) TryDodge(wishDir); // dinh nghia o Player_Movement.cpp
    if (IsKeyPressed(KEY_SPACE)) TryJump();              // dinh nghia o Player_Movement.cpp

    if (IsKeyPressed(KEY_ONE)) SwitchWeapon(0);   // dinh nghia o Player_Combat.cpp
    if (IsKeyPressed(KEY_TWO)) SwitchWeapon(1);
    if (IsKeyPressed(KEY_THREE)) SwitchWeapon(2);
}

void Player::SetAimTarget(Vector3 targetPosition, bool hardAim) {
    aimTargetPosition = targetPosition;
    hasAimTarget = true;
    hardAimActive = hardAim;
}

void Player::ClearAimTarget() {
    hasAimTarget = false;
    hardAimActive = false;
}

void Player::UpdateStamina(float deltaTime) {
    if (!isDodging && stamina < maxStamina) {
        float regenRate = isExhausted ? (STAMINA_REGEN_PER_SEC * 0.4f) : STAMINA_REGEN_PER_SEC;
        stamina += regenRate * deltaTime;

        if (stamina >= maxStamina) {
            stamina = maxStamina;
            isExhausted = false; // Hoi phuc hoan toan -> het tho doc
        }
    }
}

void Player::OnHurt(Vector3 knockbackDir) {
    // Day lui nhe de Player cam nhan duoc don trung, nhung khong khoa input: dodge van la
    // cong cu thoat hiem quan trong neu con du stamina.
    if (Vector3LengthSqr(knockbackDir) > 0.0001f) {
        velocity = Vector3Add(velocity, Vector3Scale(Vector3Normalize(knockbackDir), 7.0f));
    }
    hurtFlashTimer = 0.16f;
}

void Player::OnDeath() {
    // Game.cpp kiem tra IsAlive() sau Combat va chuyen sang GameState::LOSE.
}

void Player::Respawn(Vector3 spawnPosition) {
    position = spawnPosition;
    hp = maxHp;
    isAlive = true;

    velocity = {0.0f, 0.0f, 0.0f};
    verticalVelocity = 0.0f;
    stamina = maxStamina;
    isExhausted = false;
    isDodging = false;
    dodgeTimer = 0.0f;
    dodgeDirection = {0.0f, 0.0f, 0.0f};

    attackPhase = AttackPhase::NONE;
    attackTimer = 0.0f;
    comboStep = 0;
    attackBuffered = false;
    isHeavyAttack = false;
    heavyChargeTimer = 0.0f;
    comboStreakClean = true;
    hitEnemiesThisSwing.clear();
    swordTrail.clear();
    prevSwordHitboxValid = false;
    hurtFlashTimer = 0.0f;
    ClearAimTarget();
}
