#include "Enemy.h"
#include "raymath.h"

namespace {
struct EnemyStats {
    float maxHp;
    float moveSpeed;
    float detectRadius;
    float attackRadius;
    float attackDamage;
    float hitboxRadius;
    Color markerColor;
};

EnemyStats GetStats(EnemyVariant variant) {
    switch (variant) {
        case EnemyVariant::SCOUT: return { 28.0f, 2.45f, 9.5f, 1.25f, 8.0f, 0.38f, SKYBLUE };
        case EnemyVariant::BRUTE: return { 70.0f, 1.45f, 7.0f, 2.10f, 20.0f, 0.68f, ORANGE };
        default:                  return { 40.0f, 2.00f, 8.0f, 1.50f, 12.0f, 0.52f, GREEN };
    }
}

float RandomIdleDuration() {
    return 0.9f + static_cast<float>(GetRandomValue(0, 130)) / 100.0f;
}
} // namespace

Enemy::Enemy(Vector3 startPos, EnemyVariant variant)
    : Character(startPos, GetStats(variant).maxHp, GetStats(variant).moveSpeed),
      state(EnemyState::IDLE), stateTimer(0.0f),
      detectRadius(GetStats(variant).detectRadius), attackRadius(GetStats(variant).attackRadius),
      attackDamage(GetStats(variant).attackDamage), attackHitboxRadius(GetStats(variant).hitboxRadius),
      patrolTarget(startPos), spawnPosition(startPos),
      knockbackVelocity({0, 0, 0}), variant(variant), idleDuration(RandomIdleDuration()),
      alertTriggered(false),
      attackPhase(EnemyAttackPhase::NONE), attackTimer(0.0f),
      previousWeaponTipPosition({0.0f, 0.0f, 0.0f}), previousWeaponTipValid(false),
      hitPlayerThisSwing(false) {}

void Enemy::Update(float deltaTime) {
    // Goi rieng qua UpdateAI(deltaTime, playerPos) tu Game.cpp/Combat.cpp
    // vi Enemy can biet vi tri Player de Chase/Attack.
}

void Enemy::UpdateAI(float deltaTime, Vector3 playerPosition) {
    if (!isAlive && state != EnemyState::DEAD) {
        state = EnemyState::DEAD;
        stateTimer = 0.0f;
    }

    // Chup vi tri dau vu khi o frame truoc de Combat quet ca doan di chuyen cua luoi kiem.
    previousWeaponTipValid = IsAttackHitboxActive();
    previousWeaponTipPosition = previousWeaponTipValid ? GetWeaponTipPosition() : Vector3{0.0f, 0.0f, 0.0f};

    stateTimer += deltaTime;

    // Enemy chi duoi trong vung quanh spawn. Khi Player keo no qua xa, no tu quay ve
    // nha, tranh hien tuong ca dan quai bi keo di khap map va khong bao gio reset.
    if (state == EnemyState::CHASE && Vector3Distance(position, spawnPosition) > MAX_LEASH_DISTANCE) {
        state = EnemyState::RETURN;
        stateTimer = 0.0f;
    }

    switch (state) {
        case EnemyState::IDLE:    UpdateIdle(deltaTime, playerPosition); break;
        case EnemyState::PATROL:  UpdatePatrol(deltaTime, playerPosition); break;
        case EnemyState::ALERT:   UpdateAlert(deltaTime, playerPosition); break;
        case EnemyState::CHASE:   UpdateChase(deltaTime, playerPosition); break;
        case EnemyState::ATTACK:  UpdateAttack(deltaTime, playerPosition); break;
        case EnemyState::RETURN:  UpdateReturn(deltaTime); break;
        case EnemyState::HURT:    UpdateHurt(deltaTime); break;
        case EnemyState::DEAD:    break; // cho ShouldBeRemoved() xu ly
    }
}

void Enemy::Draw() {
    Color variantColor = GetStats(variant).markerColor;
    Color color = MAROON;
    switch (state) {
        case EnemyState::ALERT:  color = PURPLE; break;
        case EnemyState::CHASE:  color = ORANGE; break;
        case EnemyState::ATTACK:
            color = (attackPhase == EnemyAttackPhase::ACTIVE) ? RED : ORANGE;
            break;
        case EnemyState::HURT:   color = PINK; break;
        case EnemyState::DEAD:   color = DARKGRAY; break;
        default:                 color = MAROON; break;
    }
    // Animation thu tuc cho placeholder: body lao nhe ve truoc dung luc Active. Vi tri
    // gameplay khong doi o day; day chi la visual feedback, con hitbox that se duoc noi o 2.2.
    Vector3 forward = { sinf(facingAngle), 0.0f, cosf(facingAngle) };
    Vector3 right = { cosf(facingAngle), 0.0f, -sinf(facingAngle) };
    Vector3 visualPosition = position;
    if (state == EnemyState::ATTACK && attackPhase == EnemyAttackPhase::ACTIVE) {
        visualPosition = Vector3Add(visualPosition, Vector3Scale(forward, 0.18f));
    }

    DrawCube(visualPosition, 0.7f, 1.5f, 0.7f, color);
    // Cham mau tren dau giup nhan biet variant ngay ca khi state dang doi mau:
    // xanh la Grunt, xanh duong Scout, cam Brute.
    DrawSphere(Vector3Add(visualPosition, {0.0f, 1.0f, 0.0f}), 0.10f, variantColor);

    // Ve tay cam va vu khi don gian de thay ro animation danh, thay vi cube doi mau nhung
    // nguoi choi khong biet Enemy dang lam gi. Cac huong duoi day duoc noi suy theo phase.
    Vector3 shoulder = Vector3Add(visualPosition, Vector3Scale(right, 0.24f));
    shoulder.y += 1.15f;
    Vector3 hand = GetWeaponBasePosition();
    Vector3 weaponTip = GetWeaponTipPosition();
    DrawLine3D(shoulder, hand, DARKBROWN);
    DrawSphere(hand, 0.10f, DARKBROWN);
    DrawLine3D(hand, weaponTip, (state == EnemyState::ATTACK) ? LIGHTGRAY : GRAY);
    DrawSphere(weaponTip, 0.07f, (state == EnemyState::ATTACK && attackPhase == EnemyAttackPhase::ACTIVE) ? RED : LIGHTGRAY);

    // Telegraph don danh: vang luc windup de Player co thoi gian doc va ne, do luc Active.
    // Day la feedback truc quan trong truoc khi noi damage that o muc 2.2.
    if (state == EnemyState::ATTACK && attackPhase != EnemyAttackPhase::RECOVERY) {
        Color telegraphColor = (attackPhase == EnemyAttackPhase::ACTIVE) ? RED : YELLOW;
        DrawSphereWires(Vector3Add(position, {0.0f, 0.8f, 0.0f}), 1.05f, 8, 8, telegraphColor);
    }

    // Brute co tam danh/damage cao hon nen duoc them telegraph hinh quat tren mat dat.
    // Vung vang = sap chem, do = hitbox dang Active; Player co the doc huong va dodge ra
    // ngoai hinh quat thay vi phai doan chi bang khoang cach toi Enemy.
    if (variant == EnemyVariant::BRUTE && state == EnemyState::ATTACK &&
        (attackPhase == EnemyAttackPhase::WINDUP || attackPhase == EnemyAttackPhase::ACTIVE)) {
        const int segments = 12;
        const float halfAngle = 42.0f * DEG2RAD;
        Color groundTelegraph = (attackPhase == EnemyAttackPhase::ACTIVE) ? RED : YELLOW;
        Vector3 center = Vector3Add(position, {0.0f, 0.035f, 0.0f});
        Vector3 previousPoint = center;

        for (int i = 0; i <= segments; ++i) {
            float angle = facingAngle - halfAngle + (2.0f * halfAngle * i / segments);
            Vector3 edgePoint = {
                center.x + sinf(angle) * attackRadius,
                center.y,
                center.z + cosf(angle) * attackRadius
            };
            DrawLine3D(center, edgePoint, Fade(groundTelegraph, 0.35f));
            if (i > 0) DrawLine3D(previousPoint, edgePoint, groundTelegraph);
            previousPoint = edgePoint;
        }
    }

    // Icon ! bang hinh khoi 3D de khong phu thuoc font 3D. Chi hien trong ALERT, dong bo
    // voi alert sound va cho Player mot dau hieu ro rang rang minh vua bi phat hien.
    if (state == EnemyState::ALERT) {
        float pulse = 1.0f + sinf(stateTimer * 14.0f) * 0.15f;
        Vector3 iconPos = Vector3Add(position, {0.0f, 2.25f, 0.0f});
        DrawCube(iconPos, 0.14f * pulse, 0.38f * pulse, 0.12f, YELLOW);
        DrawSphere(Vector3Add(iconPos, {0.0f, -0.30f * pulse, 0.0f}), 0.09f * pulse, YELLOW);
    }
}

Vector3 Enemy::GetWeaponBasePosition() const {
    Vector3 forward = { sinf(facingAngle), 0.0f, cosf(facingAngle) };
    Vector3 right = { cosf(facingAngle), 0.0f, -sinf(facingAngle) };
    Vector3 visualPosition = position;
    if (state == EnemyState::ATTACK && attackPhase == EnemyAttackPhase::ACTIVE) {
        visualPosition = Vector3Add(visualPosition, Vector3Scale(forward, 0.18f));
    }
    Vector3 hand = Vector3Add(visualPosition, Vector3Scale(right, 0.42f));
    hand.y += 0.82f;
    return hand;
}

Vector3 Enemy::GetWeaponDirection() const {
    Vector3 forward = { sinf(facingAngle), 0.0f, cosf(facingAngle) };
    Vector3 right = { cosf(facingAngle), 0.0f, -sinf(facingAngle) };
    Vector3 neutralDir = Vector3Normalize(Vector3Add(Vector3Scale(forward, 0.30f), {0.0f, -0.95f, 0.0f}));
    Vector3 windupDir = Vector3Normalize(Vector3Add(Vector3Add(Vector3Scale(forward, -0.75f),
                                                                 Vector3Scale(right, 0.30f)),
                                                   {0.0f, 0.95f, 0.0f}));
    Vector3 slashDir = Vector3Normalize(Vector3Add(Vector3Add(Vector3Scale(forward, 1.0f),
                                                                Vector3Scale(right, -0.18f)),
                                                  {0.0f, -0.25f, 0.0f}));
    if (attackPhase == EnemyAttackPhase::WINDUP) {
        return Vector3Normalize(Vector3Lerp(neutralDir, windupDir,
            Clamp(attackTimer / ATTACK_WINDUP_DURATION, 0.0f, 1.0f)));
    }
    if (attackPhase == EnemyAttackPhase::ACTIVE) {
        return Vector3Normalize(Vector3Lerp(windupDir, slashDir,
            Clamp(attackTimer / ATTACK_ACTIVE_DURATION, 0.0f, 1.0f)));
    }
    if (attackPhase == EnemyAttackPhase::RECOVERY) {
        return Vector3Normalize(Vector3Lerp(slashDir, neutralDir,
            Clamp(attackTimer / ATTACK_RECOVERY_DURATION, 0.0f, 1.0f)));
    }
    return neutralDir;
}

Vector3 Enemy::GetWeaponTipPosition() const {
    return Vector3Add(GetWeaponBasePosition(), Vector3Scale(GetWeaponDirection(), attackRadius));
}

bool Enemy::ConsumeAlertTriggered() {
    bool triggered = alertTriggered;
    alertTriggered = false;
    return triggered;
}

bool Enemy::ShouldBeRemoved() const {
    return state == EnemyState::DEAD && stateTimer >= DEATH_LINGER_DURATION;
}

void Enemy::UpdateIdle(float deltaTime, Vector3 playerPosition) {
    // Dang dung yen van luon quan sat Player, khong bat Player phai doi Enemy di tuan xong.
    if (Vector3Distance(position, playerPosition) <= detectRadius) {
        state = EnemyState::ALERT;
        stateTimer = 0.0f;
        alertTriggered = true;
        return;
    }

    if (stateTimer >= idleDuration) {
        // Random theo hinh tron quanh diem spawn, giu Enemy o khu vuc no thuoc ve thay vi
        // troi dan mai theo thoi gian. sqrt(t) tao phan bo deu tren dien tich hinh tron.
        float angle = static_cast<float>(GetRandomValue(0, 3599)) * 0.1f * DEG2RAD;
        float radius = sqrtf(static_cast<float>(GetRandomValue(0, 10000)) / 10000.0f) * PATROL_RADIUS;
        patrolTarget = {
            spawnPosition.x + cosf(angle) * radius,
            spawnPosition.y,
            spawnPosition.z + sinf(angle) * radius
        };
        state = EnemyState::PATROL;
        stateTimer = 0.0f;
    }
}

void Enemy::UpdatePatrol(float deltaTime, Vector3 playerPosition) {
    if (Vector3Distance(position, playerPosition) <= detectRadius) {
        state = EnemyState::ALERT;
        stateTimer = 0.0f;
        alertTriggered = true;
        return;
    }

    Vector3 toTarget = Vector3Subtract(patrolTarget, position);
    toTarget.y = 0.0f;
    float distance = Vector3Length(toTarget);
    if (distance <= PATROL_ARRIVAL_DISTANCE) {
        position = patrolTarget;
        state = EnemyState::IDLE;
        stateTimer = 0.0f;
        idleDuration = RandomIdleDuration();
        return;
    }

    Vector3 direction = Vector3Scale(toTarget, 1.0f / distance);
    facingAngle = atan2f(direction.x, direction.z);
    position = Vector3Add(position, Vector3Scale(direction, speed * 0.55f * deltaTime));
}

void Enemy::UpdateAlert(float deltaTime, Vector3 playerPosition) {
    // "Nhin thay" Player: Enemy dung lai, quay mat ve phia Player va cho mot nhip ngan
    // truoc khi duoi. State nay tao khoanh khac de Player nhan ra minh da bi phat hien.
    Vector3 toPlayer = Vector3Subtract(playerPosition, position);
    toPlayer.y = 0.0f;
    if (Vector3LengthSqr(toPlayer) > 0.0001f) {
        facingAngle = atan2f(toPlayer.x, toPlayer.z);
    }

    if (stateTimer >= ALERT_DURATION) {
        if (Vector3Distance(position, playerPosition) <= detectRadius * 1.2f) {
            state = EnemyState::CHASE;
        } else {
            state = EnemyState::IDLE;
            idleDuration = RandomIdleDuration();
        }
        stateTimer = 0.0f;
    }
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
        // Player chay qua xa -> bo cuoc va quay ve diem spawn, khong tu lap tuc patrol tu
        // mot diem xa la nhu the Enemy van bi "keo" theo Player qua nua map.
        state = EnemyState::RETURN;
        stateTimer = 0.0f;
        return;
    }

    Vector3 dir = Vector3Normalize(toPlayer);
    facingAngle = atan2f(dir.x, dir.z);
    position = Vector3Add(position, Vector3Scale(dir, speed * deltaTime));
}

void Enemy::UpdateReturn(float deltaTime) {
    Vector3 toSpawn = Vector3Subtract(spawnPosition, position);
    toSpawn.y = 0.0f;
    float distance = Vector3Length(toSpawn);
    if (distance <= RETURN_ARRIVAL_DISTANCE) {
        position = spawnPosition;
        state = EnemyState::IDLE;
        stateTimer = 0.0f;
        idleDuration = RandomIdleDuration();
        return;
    }

    Vector3 direction = Vector3Scale(toSpawn, 1.0f / distance);
    facingAngle = atan2f(direction.x, direction.z);
    position = Vector3Add(position, Vector3Scale(direction, speed * 0.85f * deltaTime));
}

void Enemy::UpdateAttack(float deltaTime, Vector3 playerPosition) {
    Vector3 toPlayer = Vector3Subtract(playerPosition, position);
    toPlayer.y = 0.0f;
    float distance = Vector3Length(toPlayer);

    // Chi kiem tra tam danh TRUOC KHI bat dau don moi. Mot khi da vao Windup, Enemy phai
    // commit het Windup -> Active -> Recovery, ke ca Player dodge ra xa. Nho vay nguoi choi
    // thay duoc don "danh hut" thay vi Enemy huy animation va quay lai duoi ngay lap tuc.
    if (attackPhase == EnemyAttackPhase::NONE && distance > attackRadius) {
        state = EnemyState::CHASE;
        stateTimer = 0.0f;
        return;
    }

    if (attackPhase == EnemyAttackPhase::NONE && distance > 0.0001f) {
        Vector3 direction = Vector3Scale(toPlayer, 1.0f / distance);
        // Khoa huong ngay khi bat dau Windup. Player dodge sang ben se khien don chem bay qua
        // vi Enemy khong "bẻ lái" theo Player trong luc animation dang chay.
        facingAngle = atan2f(direction.x, direction.z);
    }

    if (attackPhase == EnemyAttackPhase::NONE) {
        attackPhase = EnemyAttackPhase::WINDUP;
        attackTimer = 0.0f;
        hitPlayerThisSwing = false;
        return;
    }

    attackTimer += deltaTime;
    switch (attackPhase) {
        case EnemyAttackPhase::WINDUP:
            if (attackTimer >= ATTACK_WINDUP_DURATION) {
                attackPhase = EnemyAttackPhase::ACTIVE;
                attackTimer = 0.0f;
            }
            break;
        case EnemyAttackPhase::ACTIVE:
            if (attackTimer >= ATTACK_ACTIVE_DURATION) {
                attackPhase = EnemyAttackPhase::RECOVERY;
                attackTimer = 0.0f;
            }
            break;
        case EnemyAttackPhase::RECOVERY:
            if (attackTimer >= ATTACK_RECOVERY_DURATION) {
                attackPhase = EnemyAttackPhase::NONE;
                attackTimer = 0.0f;
                // Chi sau khi danh xong moi quyet dinh duoi theo hay bat dau don moi.
                if (distance > attackRadius) {
                    state = (Vector3Distance(position, spawnPosition) > MAX_LEASH_DISTANCE)
                        ? EnemyState::RETURN : EnemyState::CHASE;
                    stateTimer = 0.0f;
                }
            }
            break;
        default:
            break;
    }
}

void Enemy::UpdateHurt(float deltaTime) {
    // Knockback khong chi la state/animation: cong van toc vao position moi frame de Enemy
    // that su bi day lui. Exponential decay doc lap FPS (e^(-k*dt)) giup luc day manh luc dau
    // roi giam tu nhien, khong dung dot ngot nhu nhan vat "truot bang".
    position = Vector3Add(position, Vector3Scale(knockbackVelocity, deltaTime));
    float decay = expf(-KNOCKBACK_DECAY_PER_SEC * deltaTime);
    knockbackVelocity = Vector3Scale(knockbackVelocity, decay);

    if (Vector3LengthSqr(knockbackVelocity) <= KNOCKBACK_STOP_SPEED * KNOCKBACK_STOP_SPEED) {
        knockbackVelocity = {0.0f, 0.0f, 0.0f};
    }

    // Het stagger thi Enemy moi duoc phep tro lai AI. Van toc da decay trong suot hurt state,
    // nen khi Chase lai se khong con "gia toc du" tu don knockback cu.
    if (stateTimer >= HURT_STAGGER_DURATION) {
        state = EnemyState::CHASE;
        stateTimer = 0.0f;
        knockbackVelocity = {0.0f, 0.0f, 0.0f};
    }
}

void Enemy::OnHurt(Vector3 knockbackDir) {
    state = EnemyState::HURT;
    stateTimer = 0.0f;
    attackPhase = EnemyAttackPhase::NONE;
    attackTimer = 0.0f;
    hitPlayerThisSwing = false;
    knockbackDir.y = 0.0f;
    float knockbackStrength = Vector3Length(knockbackDir);
    if (knockbackStrength > 0.0001f) {
        // Combat truyen vector co do dai lon hon cho Heavy/Finisher, nen giu lai magnitude
        // nay de cac don manh day Enemy xa hon don thuong.
        knockbackVelocity = Vector3Scale(Vector3Normalize(knockbackDir), 6.0f * knockbackStrength);
    } else {
        knockbackVelocity = {0.0f, 0.0f, 0.0f};
    }
}

void Enemy::OnDeath() {
    state = EnemyState::DEAD;
    stateTimer = 0.0f;
    attackPhase = EnemyAttackPhase::NONE;
    attackTimer = 0.0f;
    hitPlayerThisSwing = false;
}
