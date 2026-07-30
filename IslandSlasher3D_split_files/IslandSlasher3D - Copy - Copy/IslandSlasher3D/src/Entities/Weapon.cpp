#include "Weapon.h"

WeaponData WeaponDB::GetWeapon(WeaponType type) {
    switch (type) {
        case WeaponType::SWORD:
            return {
                WeaponType::SWORD,
                "Longsword",
                10.0f,     // damage
                1.2f,      // reach
                0.8f,      // hitboxRadius
                1.0f,      // speedMultiplier (chuan)
                12.0f,     // lungeStrength
                GRAY       // color
            };
        case WeaponType::GREATSWORD:
            return {
                WeaponType::GREATSWORD,
                "Greatsword",
                25.0f,     // damage cao
                1.8f,      // reach dai
                1.2f,      // hitbox rong
                0.6f,      // speed cham (0.6x)
                18.0f,     // lunge manh
                ORANGE     // color
            };
        case WeaponType::DAGGER:
            return {
                WeaponType::DAGGER,
                "Twin Daggers",
                5.0f,      // damage thap
                0.8f,      // reach ngan
                0.6f,      // hitbox be
                1.6f,      // speed cuc nhanh (1.6x)
                6.0f,      // lunge yeu
                SKYBLUE    // color
            };
        default:
            return GetWeapon(WeaponType::SWORD);
    }
}
