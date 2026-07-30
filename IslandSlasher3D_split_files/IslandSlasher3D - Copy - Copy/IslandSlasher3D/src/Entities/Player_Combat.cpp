// =====================================================================================
// Player_Combat.cpp
// CHUC NANG: Toan bo logic CHIEN DAU cua Player - khong lien quan gi den di chuyen/ve hinh.
//   - TryAttack() / StartAttack(): kich hoat 1 don chem (thuong, combo tiep theo, hoac Heavy).
//   - UpdateAttackState(): FSM Windup -> Active -> Recovery -> Cooldown, tinh thoi luong
//     tung pha theo vu khi + co phai Heavy Attack khong.
//   - GetSwordHitboxPosition(): quy dao 3D cua dau kiem theo thoi gian (dung chung cho ve hinh
//     VA cho Combat.cpp kiem tra va cham - PHAI khop chinh xac voi UpdateAttackState).
//   - GetSwordHitboxRadius() / GetAttackDamage() / GetHeavyChargeRatio(): cac cong thuc tinh
//     "sat thuong bao nhieu, hitbox to co nao" theo B1 (Heavy) / B3 (Finisher).
//   - HasHitEnemyThisSwing() / RegisterHitEnemyThisSwing(): chong 1 nhat chem gay damage
//     nhieu lan len cung 1 Enemy (Active phase keo dai nhieu frame).
//   - SwitchWeapon() / GetCurrentWeapon(): quan ly vu khi dang cam trong inventory.
// Neu sau nay ban muon them vu khi moi, chinh damage/combo, hoac them don danh moi
// (VD B4 - Parry) thi day la file DUY NHAT can mo.
// =====================================================================================
#include "Player.h"
#include "raymath.h"

WeaponData Player::GetCurrentWeapon() const {
    return WeaponDB::GetWeapon(inventory[currentWeaponIdx]);
}

void Player::SwitchWeapon(int index) {
    if (index >= 0 && index < (int)inventory.size()) {
        currentWeaponIdx = index;
        if (attackPhase != AttackPhase::NONE) {
            attackPhase = AttackPhase::NONE;
            attackTimer = 0.0f;
            comboStep = 0;
            attackBuffered = false;
        }
    }
}

float Player::GetSwordHitboxRadius() const {
    float r = GetCurrentWeapon().hitboxRadius;
    if (isHeavyAttack) return r * HEAVY_HITBOX_MULT;
    if (comboStep == 2) return r * (IsFinisherHit() ? FINISHER_HITBOX_MULT : (FINISHER_HITBOX_MULT * 0.8f));
    return r;
}

float Player::GetAttackDamage() const {
    float dmg = GetCurrentWeapon().damage;
    if (isHeavyAttack) return dmg * HEAVY_DAMAGE_MULT;
    // B3: don combo thu 3 luon manh hon don thuong, nhung chi dat toi da (FINISHER_DAMAGE_MULT)
    // neu ca 2 don truoc do (0 va 1) deu trung dich - khuyen khich choi chinh xac ca chuoi combo
    // thay vi chi spam click cho toi khi ra don 3.
    if (comboStep == 2) return dmg * (IsFinisherHit() ? FINISHER_DAMAGE_MULT : COMBO3_BASE_MULT);
    return dmg;
}

float Player::GetHeavyChargeRatio() const {
    if (attackPhase != AttackPhase::NONE) return 0.0f;
    return Clamp(heavyChargeTimer / HEAVY_HOLD_THRESHOLD, 0.0f, 1.0f);
}

Vector3 Player::GetSwordHitboxPosition() const {
    // Active duration thuc te phu thuoc loai don (thuong/Heavy) VA toc do vu khi dang cam -
    // phai tinh giong het cong thuc trong UpdateAttackState() de hitbox chay dung nhip voi timer,
    // khong thi Heavy Attack (activeDur khac ACTIVE_DURATION binh thuong) se bi lech quy dao.
    float activeDur = (isHeavyAttack ? HEAVY_ACTIVE_DURATION : ACTIVE_DURATION) / GetCurrentWeapon().speedMultiplier;

    float t = 0.0f;
    if (attackPhase == AttackPhase::WINDUP) t = 0.0f;
    else if (attackPhase == AttackPhase::ACTIVE) t = attackTimer / activeDur;
    else if (attackPhase == AttackPhase::RECOVERY) t = 1.0f;

    if (!isHeavyAttack && (comboStep == 0 || comboStep == 1)) {
        // Chem ngang (0: Trai sang Phai, 1: Phai sang Trai)
        float startAngle = facingAngle - PI / 2.5f;
        float endAngle = facingAngle + PI / 2.5f;
        if (comboStep == 1) { // nguoc lai
            float temp = startAngle;
            startAngle = endAngle;
            endAngle = temp;
        }

        float currentAngle = startAngle + (endAngle - startAngle) * t;
        Vector3 direction = { sinf(currentAngle), 0.0f, cosf(currentAngle) };

        // Them chieu cao nhe vao giua nhat chem de kiem di theo duong cong 3D
        float heightOffset = 1.0f + sinf(t * PI) * 0.5f;

        Vector3 hitPos = Vector3Add(position, {0, heightOffset, 0});
        hitPos = Vector3Add(hitPos, Vector3Scale(direction, GetCurrentWeapon().reach));
        return hitPos;
    } else {
        // comboStep == 2 hoac isHeavyAttack: Chem bo thang tu tren xuong (Overhead Slam)
        // -> dung chung quy dao cho don combo cuoi va Heavy Attack vi ca 2 deu la "don nang",
        // khong can viet rieng them 1 kieu quy dao thu 3.
        Vector3 forward = { sinf(facingAngle), 0.0f, cosf(facingAngle) };

        // Bat dau tu tren cao gan nguoi -> Dap xuong dat xa ra
        float currentY = 2.5f + (0.2f - 2.5f) * t;
        float currentDist = 0.5f + (GetCurrentWeapon().reach * 1.5f - 0.5f) * t;

        Vector3 hitPos = Vector3Add(position, {0, currentY, 0});
        hitPos = Vector3Add(hitPos, Vector3Scale(forward, currentDist));
        return hitPos;
    }
}

void Player::TryAttack(bool heavy) {
    if (isDodging || isExhausted || stamina <= 0.0f) return;

    if (attackPhase == AttackPhase::NONE) {
        stamina -= heavy ? HEAVY_STAMINA_COST : LIGHT_STAMINA_COST;
        if (stamina < 0.0f) isExhausted = true;

        comboStep = 0;
        comboStreakClean = true; // B3: bat dau 1 chuoi combo moi, chua trot phat nao
        isHeavyAttack = heavy;
        StartAttack();
    } else if (!isHeavyAttack && !attackBuffered && comboStep < MAX_COMBO_STEPS - 1 &&
               (attackPhase == AttackPhase::WINDUP ||
                attackPhase == AttackPhase::ACTIVE ||
                attackPhase == AttackPhase::RECOVERY)) {
        // Heavy Attack khong nam trong chuoi combo -> khong cho buffer tiep don sau no
        // (isHeavyAttack luon false o day vi Heavy chi bat dau tu nhanh attackPhase == NONE ben tren).
        stamina -= LIGHT_STAMINA_COST;
        if (stamina < 0.0f) isExhausted = true;

        // A1 - Input buffering mo rong: truoc day chi nhan click luc RECOVERY, nen bam som
        // 1 chut (con dang Windup/Active) se bi "nuot mat". Gio nhan som ngay tu Windup,
        // ghi nhan 1 lan (!attackBuffered de tranh tru stamina lap lai neu bam nhieu lan lien tuc),
        // roi tu dong chuyen sang don combo tiep theo khi Recovery cua don hien tai ket thuc
        // (logic thuc thi buffer nam trong UpdateAttackState, khong doi).
        attackBuffered = true;
    }
}

void Player::StartAttack() {
    attackPhase = AttackPhase::WINDUP;
    attackTimer = 0.0f;
    hitEnemiesThisSwing.clear(); // don danh sach hit cu, cho phep danh trung lai o don combo tiep theo
}

bool Player::HasHitEnemyThisSwing(const Enemy* enemy) const {
    for (const Enemy* e : hitEnemiesThisSwing) {
        if (e == enemy) return true;
    }
    return false;
}

void Player::RegisterHitEnemyThisSwing(const Enemy* enemy) {
    hitEnemiesThisSwing.push_back(enemy);
}

void Player::UpdateAttackState(float deltaTime) {
    if (attackPhase == AttackPhase::NONE) return;

    attackTimer += deltaTime;
    WeaponData weapon = GetCurrentWeapon();

    // speedMultiplier > 1 la danh nhanh hon -> thoi gian cua moi pha se ngan hon.
    // B1: Heavy Attack dung bo hang so rieng (windup dai hon nhieu -> co the "doc" duoc va ne,
    // recovery cung lau hon -> tra gia neu doan sai), van nhan chung voi speedMultiplier cua
    // vu khi dang cam de dao ngan (Dagger) vung Heavy nhanh hon dao dai (Greatsword) mot chut.
    float windupDur, activeDur, recoveryDur;
    if (isHeavyAttack) {
        windupDur = HEAVY_WINDUP_DURATION / weapon.speedMultiplier;
        activeDur = HEAVY_ACTIVE_DURATION / weapon.speedMultiplier;
        recoveryDur = HEAVY_RECOVERY_DURATION / weapon.speedMultiplier;
    } else {
        windupDur = WINDUP_DURATION / weapon.speedMultiplier;
        activeDur = ACTIVE_DURATION / weapon.speedMultiplier;
        recoveryDur = RECOVERY_DURATION / weapon.speedMultiplier;
    }

    switch (attackPhase) {
        case AttackPhase::WINDUP:
            if (attackTimer >= windupDur) {
                attackPhase = AttackPhase::ACTIVE;
                attackTimer = 0.0f;

                // Lunge nhe ve phia truoc (Forward momentum) khi bat dau chem
                float lungeStrength = weapon.lungeStrength;
                if (isHeavyAttack) lungeStrength *= 1.8f;
                else if (comboStep == 2) lungeStrength *= 1.5f;
                Vector3 forward = { sinf(facingAngle), 0.0f, cosf(facingAngle) };
                velocity = Vector3Add(velocity, Vector3Scale(forward, lungeStrength));
            }
            break;
        case AttackPhase::ACTIVE:
            if (attackTimer >= activeDur) {
                attackPhase = AttackPhase::RECOVERY;
                attackTimer = 0.0f;
            }
            break;
        case AttackPhase::RECOVERY:
            if (attackTimer >= recoveryDur) {
                // B3: don vua ket thuc (Windup->Active->Recovery) ma khong trung enemy nao
                // (hitEnemiesThisSwing con rong luc nay) -> "trot phat", mat co hoi Finisher
                // du sau co bam den don combo thu 3 di nua.
                if (hitEnemiesThisSwing.empty()) comboStreakClean = false;

                if (!isHeavyAttack && attackBuffered) {
                    comboStep++;
                    attackBuffered = false;
                    StartAttack();
                } else {
                    attackPhase = AttackPhase::COOLDOWN;
                    attackTimer = 0.0f;
                    comboStep = 0;
                    isHeavyAttack = false;
                    attackBuffered = false;
                }
            }
            break;
        case AttackPhase::COOLDOWN:
            if (attackTimer >= 0.3f) { // Thoi gian delay truoc khi cho phep chem combo moi
                attackPhase = AttackPhase::NONE;
                attackTimer = 0.0f;
            }
            break;
        default:
            break;
    }
}
