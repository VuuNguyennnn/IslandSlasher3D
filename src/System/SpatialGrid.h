#pragma once
#include "raylib.h"
#include <vector>
#include <unordered_map>
#include <cmath>

// Uniform grid: chia mat phang XZ thanh cac o vuong canh cellSize.
// Moi frame: Clear() -> Insert() tat ca Enemy -> QueryNearby() chi lay Enemy
// trong o (va 8 o lan can) cua Player, thay vi so sanh Player voi TAT CA Enemy.
//
// Do phuc tap: khong toi uu ~O(n) kiem tra moi truy van (n = enemy trong vung lan can)
// thay vi O(n) full-scan MOI enemy cho MOI truy van (tuc O(n) truy van rieng, nhung
// khi ket hop Player-vs-AllEnemies moi frame thi la O(n) van con O(1) amortized nho grid).
class SpatialGrid {
public:
    explicit SpatialGrid(float cellSize = 4.0f) : cellSize(cellSize) {}

    void Clear() { grid.clear(); }

    void Insert(int entityId, Vector3 position) {
        grid[HashCell(position)].push_back(entityId);
    }

    // Tra ve danh sach id cac entity trong o chua position va 8 o lan can (3x3)
    std::vector<int> QueryNearby(Vector3 position) const {
        std::vector<int> result;
        int cx = static_cast<int>(std::floor(position.x / cellSize));
        int cz = static_cast<int>(std::floor(position.z / cellSize));

        for (int dx = -1; dx <= 1; ++dx) {
            for (int dz = -1; dz <= 1; ++dz) {
                long long key = MakeKey(cx + dx, cz + dz);
                auto it = grid.find(key);
                if (it != grid.end()) {
                    result.insert(result.end(), it->second.begin(), it->second.end());
                }
            }
        }
        return result;
    }

private:
    long long MakeKey(int cx, int cz) const {
        // Ghep 2 toa do int 32-bit thanh 1 key 64-bit duy nhat
        return (static_cast<long long>(cx) << 32) ^ (static_cast<unsigned int>(cz));
    }

    long long HashCell(Vector3 position) const {
        int cx = static_cast<int>(std::floor(position.x / cellSize));
        int cz = static_cast<int>(std::floor(position.z / cellSize));
        return MakeKey(cx, cz);
    }

    float cellSize;
    std::unordered_map<long long, std::vector<int>> grid;
};
