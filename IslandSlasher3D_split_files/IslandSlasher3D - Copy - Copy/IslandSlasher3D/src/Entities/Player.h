#pragma once
#include "Character.h"
#include "Weapon.h"
#include <vector>
#include <deque>

class Enemy; // forward declare, chi can con tro trong danh sach hitEnemiesThisSwing

// 3 giai doan cua don chem: Windup (vung len) -> Active (hitbox bat) -> Recovery (thu kiem ve)
// Chi bat hitbox trong Active de tranh cam giac "an gian"
enum class AttackPhase { NONE, WINDUP, ACTIVE, RECOVERY, COOLDOWN };

class Player : public Character {
public:
    Player(Vector3 startPos);

    void Update(float deltaTime) override;
    void Draw() override;

    void HandleInput(float deltaTime);
    // heavy = true khi nguoi choi giu chuot du lau (xem HEAVY_HOLD_THRESHOLD trong HandleInput).
    // Heavy attack khong nam trong chuoi combo 3 don thuong (khong buffer combo tiep theo sau no).
    void TryAttack(bool heavy = false);
    void TryDodge(Vector3 inputDir);
    void TryJump();
    void Respawn(Vector3 spawnPosition);

    bool IsInvincible() const {
        // I-frame trong 0.15s dau tien cua pha dodge
        return isDodging && dodgeTimer < 0.15f;
    }
    bool IsHurtFlashing() const { return hurtFlashTimer > 0.0f; }

    // Gioi han Player trong ban kinh dao, goi tu Game.cpp sau moi lan Update()
    void ClampToIsland(Vector3 islandCenter, float islandRadius);

    bool IsAttackHitboxActive() const { return attackPhase == AttackPhase::ACTIVE; }
    float GetStamina() const { return stamina; }
    float GetMaxStamina() const { return maxStamina; }
    int GetComboStep() const { return comboStep; }
    bool IsExhausted() const { return isExhausted; }

    // --- B1: Heavy Attack ---
    bool IsHeavyAttack() const { return isHeavyAttack; }
    // Dang giu chuot de "sac" don nang (chi dung de ve UI/feedback, khong anh huong logic)
    bool IsChargingHeavyAttack() const { return heavyChargeTimer > 0.0f && attackPhase == AttackPhase::NONE; }
    // Ty le sac (0..1), >=1 nghia la da du de nha ra thanh Heavy Attack neu tha chuot ngay bay gio
    float GetHeavyChargeRatio() const;

    // --- B3: Finisher bonus ---
    // True khi dang o don combo thu 3 (comboStep == 2) VA 2 don truoc do (0, 1) deu trung dich
    // khong trot phat nao (comboStreakClean). Combat/Game dung de tang damage/knockback/hieu ung.
    bool IsFinisherHit() const { return comboStep == 2 && comboStreakClean; }

    // --- B2: Vet kiem (sword trail) ---
    struct TrailPoint { Vector3 pos; float age; };
    const std::deque<TrailPoint>& GetSwordTrail() const { return swordTrail; }

    void SetCameraYaw(float yaw) { cameraYaw = yaw; }

    // Muc tieu do Game chon cho aim assist. Hard aim giu mat nhan vat huong ve muc tieu
    // lien tuc, con soft aim chi can thiep trong luc nguoi choi chuan bi/dang tan cong.
    void SetAimTarget(Vector3 targetPosition, bool hardAim);
    void ClearAimTarget();

    // Lấy thông tin vũ khí hiện tại
    WeaponData GetCurrentWeapon() const;
    int GetCurrentWeaponIdx() const { return currentWeaponIdx; }
    void SwitchWeapon(int index);

    // Vi tri + ban kinh hitbox kiếm hien tai (chi co y nghia khi IsAttackHitboxActive() == true)
    Vector3 GetSwordHitboxPosition() const;
    float GetSwordHitboxRadius() const;
    float GetAttackDamage() const;

    // Vi tri hitbox kiem O FRAME TRUOC (dau frame Update() hien tai, truoc khi attackTimer duoc cong don).
    // Dung de Combat lam swept-collision (kiem tra doan di chuyen prev->current) thay vi chi 1 diem,
    // tranh truong hop kiem "nhay coc" xuyen qua enemy nho khi vu khi qua nhanh hoac FPS thap.
    Vector3 GetSwordHitboxPrevPosition() const { return prevSwordHitboxPos; }
    bool HasValidPrevSwordHitbox() const { return prevSwordHitboxValid; }

    // Chong 1 nhat chem gay damage nhieu lan len cung 1 Enemy (vi Active phase keo dai nhieu frame).
    // Combat::CheckPlayerAttackVsEnemies goi 2 ham nay truoc/sau khi gay damage.
    bool HasHitEnemyThisSwing(const Enemy* enemy) const;
    void RegisterHitEnemyThisSwing(const Enemy* enemy);

protected:
    void OnHurt(Vector3 knockbackDir) override;
    void OnDeath() override;

private:
    void UpdateAttackState(float deltaTime);
    void UpdateStamina(float deltaTime);
    void UpdateMovement(float deltaTime, Vector3 wishDir, float speedMultiplier = 1.0f);
    // Tach rieng phan di chuyen luc dodge (truoc day nam thang trong Update()) va gravity/nhay
    // ra 2 ham co ten ro rang - de Update() chi con la 1 chuoi goi Update*/Handle* de doc, va
    // de co the dat chung voi TryDodge/TryJump trong file Player_Movement.cpp.
    void UpdateDodgeMovement(float deltaTime);
    void UpdateGravity(float deltaTime);
    void StartAttack();
    // B2: lay mau vi tri dau kiem moi frame trong pha ACTIVE, lam "gia" (age) va xoa cac diem
    // da qua TRAIL_LIFETIME. Goi tu Update() moi frame, khong phu thuoc attackPhase.
    void UpdateSwordTrail(float deltaTime);

    // --- Combat timing (giay) - chinh lai cho vua tay khi playtest ---
    static constexpr float WINDUP_DURATION = 0.15f;
    static constexpr float ACTIVE_DURATION = 0.12f;
    static constexpr float RECOVERY_DURATION = 0.25f;
    static constexpr float DODGE_STAMINA_COST = 25.0f;
    static constexpr float LIGHT_STAMINA_COST = 10.0f; // moi don chem thuong/combo
    static constexpr float STAMINA_REGEN_PER_SEC = 15.0f;
    static constexpr int   MAX_COMBO_STEPS = 3;
    static constexpr float SWORD_REACH = 1.2f;
    static constexpr float SWORD_HITBOX_RADIUS = 0.8f;

    // --- B1: Heavy Attack - giu chuot >= HEAVY_HOLD_THRESHOLD giay se nha Heavy thay vi don thuong ---
    static constexpr float HEAVY_HOLD_THRESHOLD = 0.35f;
    static constexpr float HEAVY_WINDUP_DURATION = 0.5f;    // windup dai hon nhieu -> co the doc duoc va ne
    static constexpr float HEAVY_ACTIVE_DURATION = 0.18f;
    static constexpr float HEAVY_RECOVERY_DURATION = 0.45f; // ho suon lau hon, tra gia neu doan sai
    static constexpr float HEAVY_DAMAGE_MULT = 2.2f;
    static constexpr float HEAVY_STAMINA_COST = 30.0f;
    static constexpr float HEAVY_HITBOX_MULT = 1.6f;
    static constexpr float HEAVY_KNOCKBACK_MULT = 1.8f;

    // --- B3: Finisher bonus (don combo thu 3, comboStep == 2) ---
    static constexpr float FINISHER_DAMAGE_MULT = 2.8f;   // du ca 3 don, khong trot phat nao
    static constexpr float FINISHER_HITBOX_MULT = 1.5f;
    static constexpr float FINISHER_KNOCKBACK_MULT = 1.6f;
    static constexpr float COMBO3_BASE_MULT = 1.6f;       // don 3 nhung co trot 1 phat truoc do -> bonus nhe hon

    // --- B2: Vet kiem (sword trail) ---
    static constexpr float TRAIL_LIFETIME = 0.22f;   // giay truoc khi 1 diem trail bien mat
    static constexpr float TRAIL_SAMPLE_INTERVAL = 0.0f; // 0 = lay mau moi frame (du muot voi 60fps)

    // Toc do di chuyen con lai (ty le) trong luc Windup/Active, tao cam giac "nang tay" khi chem.
    // Recovery khong bi anh huong -> nguoi choi lay lai quyen dieu khien ngay sau khi kiem vung xong.
    static constexpr float ATTACK_MOVE_MULTIPLIER = 0.35f;

    // --- Movement feel: gia toc/giam toc thay vi di chuyen cung ---
    static constexpr float ACCELERATION = 40.0f;  // don vi/s^2 khi co input
    static constexpr float DECELERATION = 25.0f;  // don vi/s^2 khi tha phim (truot nhe)

    // --- Jump & Gravity ---
    static constexpr float GRAVITY = 25.0f;
    static constexpr float JUMP_FORCE = 10.0f;

    Vector3 velocity; // van toc hien tai, dung cho gia toc/giam toc muot
    float verticalVelocity; // van toc theo truc Y de xu ly nhay/roi

    AttackPhase attackPhase;
    float attackTimer;
    int comboStep;          // 0, 1, 2 (ung voi don 1/2/3 trong chuoi combo)
    bool attackBuffered;    // nguoi choi da bam click som (Windup/Active/Recovery) -> danh tiep don sau
    std::vector<const Enemy*> hitEnemiesThisSwing; // reset moi khi StartAttack() duoc goi

    // --- B1: Heavy Attack ---
    bool isHeavyAttack;      // dang thuc hien 1 don Heavy (khac voi don thuong/combo)
    float heavyChargeTimer;  // thoi gian da giu chuot trai lien tuc (chi tich luy khi attackPhase == NONE)

    // --- B3: Finisher bonus ---
    // true tu luc bat dau chuoi combo (comboStep == 0), bi set false ngay khi 1 don trong chuoi
    // (0 hoac 1) ket thuc ma khong trung enemy nao (hitEnemiesThisSwing rong luc RECOVERY ket thuc).
    bool comboStreakClean;

    // --- B2: Vet kiem (sword trail) ---
    // Luu vi tri dau kiem trong luc ACTIVE de ve vet mo dan; dung deque de pop_front re khi
    // diem cu het "tuoi tho" (TRAIL_LIFETIME), khong can dich chuyen ca mang nhu vector::erase(begin).
    std::deque<TrailPoint> swordTrail;

    // Snapshot vi tri hitbox kiem tu dau frame Update() hien tai (truoc khi attackTimer tien them),
    // dung cho swept-collision (A4). Chi hop le (prevSwordHitboxValid == true) khi frame TRUOC
    // cung dang o pha ACTIVE - neu day la frame dau tien buoc vao ACTIVE thi khong co "doan truoc" de quet.
    Vector3 prevSwordHitboxPos;
    bool prevSwordHitboxValid;

    float stamina;
    float maxStamina;

    std::vector<WeaponType> inventory;
    int currentWeaponIdx;

    bool isDodging;
    float dodgeTimer;
    Vector3 dodgeDirection;
    float cameraYaw;
    bool isExhausted;
    float hurtFlashTimer;

    Vector3 aimTargetPosition;
    bool hasAimTarget;
    bool hardAimActive;
};
