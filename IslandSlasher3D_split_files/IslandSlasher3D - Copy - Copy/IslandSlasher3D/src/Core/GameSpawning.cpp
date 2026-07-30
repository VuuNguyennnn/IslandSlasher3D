// =====================================================================================
// GameSpawning.cpp
// CHUC NANG: Toan bo logic SINH QUAI - tach rieng khoi vong lap chinh vi day la noi se
//   phinh to dan khi lam Boss (Tuan 3, spawn co dieu kien/theo trigger) va Benchmark
//   (Tuan 4, spawn hang loat de do FPS).
//   - SpawnEnemy(): tao 1 Enemy tai vi tri chi dinh.
//   - SpawnWave(count): rai "count" Enemy NGAU NHIEN trong pham vi hinh tron cua dao (co
//     margin voi mep dao va ban kinh toi thieu quanh Player) - da FIX loi cu spawn theo luoi
//     vuong khien quai bi văng ra ngoai map voi wave lon.
// =====================================================================================
#include "Game.h"

void Game::SpawnEnemy(Vector3 position) {
    // Phan bo variant: Grunt la pho bien, Scout nhanh/de, Brute cham/trau/tam danh dai.
    int roll = GetRandomValue(0, 99);
    EnemyVariant variant = (roll < 60) ? EnemyVariant::GRUNT
                         : (roll < 85) ? EnemyVariant::SCOUT
                                       : EnemyVariant::BRUTE;
    enemies.push_back(std::make_unique<Enemy>(position, variant));
}

void Game::SpawnWave(int count) {
    // FIX: truoc day rai theo luoi vuong (x = i%20 * 2, toi da 38 don vi) khong lien quan gi
    // toi ban kinh dao (30) - nen voi wave lon (50/100 quai) se co quai spawn hang ngoai dao,
    // hien ra nhu "cuc khoi mau do lo lung ngoai map". Gio rai ngau nhien THEO HINH TRON trong
    // ban kinh dao, co margin de khong spawn dinh vao mep dao, va co ban kinh toi thieu de
    // khong spawn de len ngay vi tri Player (Player thuong dung gan goc toa do luc bat dau game).
    float islandRadius = map.GetIslandRadius();
    float spawnMargin = 2.0f;
    float minSpawnRadius = 5.0f;
    float maxSpawnRadius = islandRadius - spawnMargin;
    if (maxSpawnRadius < minSpawnRadius) maxSpawnRadius = minSpawnRadius;

    for (int i = 0; i < count; ++i) {
        float angleDeg = static_cast<float>(GetRandomValue(0, 3599)) / 10.0f; // 0-360 do, buoc 0.1 do
        float angleRad = angleDeg * DEG2RAD;

        // Ban kinh phai ti le voi sqrt(t) (t la so ngau nhien 0-1) de mat do quai trai deu tren
        // toan bo dien tich hinh tron - neu lay r = t * maxSpawnRadius thang thi diem se don day
        // dac quanh tam dao, thua thot ngoai ria. Cong them minSpawnRadius de day vung spawn ra
        // xa khoi tam (noi Player hay dung luc bat dau) thay vi bat dau tu 0.
        float t = static_cast<float>(GetRandomValue(0, 10000)) / 10000.0f;
        float r = minSpawnRadius + sqrtf(t) * (maxSpawnRadius - minSpawnRadius);

        Vector3 spawnPos = { r * cosf(angleRad), 0.0f, r * sinf(angleRad) };
        SpawnEnemy(spawnPos);
    }
}
