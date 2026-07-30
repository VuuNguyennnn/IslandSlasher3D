#pragma once
#include "raylib.h"
#include <string>

enum class WeaponType {
    SWORD,          // Can bang
    GREATSWORD,     // Cham, dam to, tam xa
    DAGGER          // Nhanh, dam be, tam ngan
};

struct WeaponData {
    WeaponType type;
    std::string name;
    float damage;
    float reach;
    float hitboxRadius;
    float speedMultiplier;  // Nhan vao duration cua combo (thap hon 1 la cham, cao hon 1 la nhanh)
    float lungeStrength;    // Luc day toi khi chem
    Color color;            // Mau sac hien thi tren UI va luoi kiem
};

class WeaponDB {
public:
    static WeaponData GetWeapon(WeaponType type);
};
