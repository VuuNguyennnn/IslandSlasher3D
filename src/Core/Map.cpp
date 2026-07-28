#include "Map.h"

Map::Map() : islandRadius(30.0f) {}

void Map::Load() {
    // TODO: sinh vi tri cay/da ngau nhien (hoac doc tu file) trong ban kinh dao
    props.push_back({ { 5.0f, 0.0f, 5.0f }, 0.5f });
    props.push_back({ { -8.0f, 0.0f, 3.0f }, 0.6f });
}

void Map::Draw() {
    // Nen dao (placeholder: 1 mat phang tron gia lap bang hinh vuong lon)
    DrawPlane({ 0.0f, 0.0f, 0.0f }, { islandRadius * 2, islandRadius * 2 }, DARKGREEN);

    for (const auto& prop : props) {
        DrawCylinder(prop.position, prop.radius, prop.radius * 0.6f, 3.0f, 8, BROWN);
    }
}

float Map::GetGroundHeight(Vector3 position) const {
    return 0.0f; // TODO: thay bang sample tu height-map khi co dia hinh gap ghenh
}
