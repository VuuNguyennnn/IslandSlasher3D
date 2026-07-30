#include "Map.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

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

Vector3 Map::ResolveCameraCollision(Vector3 focusPosition, Vector3 desiredCameraPosition,
                                    float cameraRadius) const {
    // Khong cho camera chui xuong duoi mat dat khi nguoi choi ngua chuot len/xuong qua manh.
    desiredCameraPosition.y = std::max(desiredCameraPosition.y,
                                       GetGroundHeight(desiredCameraPosition) + cameraRadius);

    Vector3 segment = Vector3Subtract(desiredCameraPosition, focusPosition);
    float segmentLength = Vector3Length(segment);
    if (segmentLength < 0.0001f) return desiredCameraPosition;

    float closestT = 1.0f;
    for (const auto& prop : props) {
        // DrawCylinder cao 3m; dung sphere bao quanh phan than/tan cay de camera co mot
        // collider on dinh ngay ca khi sau nay thay mesh. Tam sphere nam giua chieu cao cay.
        Vector3 obstacleCenter = { prop.position.x, 1.5f, prop.position.z };
        float obstacleRadius = std::max(prop.radius + cameraRadius, 0.90f + cameraRadius);

        Vector3 fromCenter = Vector3Subtract(focusPosition, obstacleCenter);
        float a = Vector3DotProduct(segment, segment);
        float b = 2.0f * Vector3DotProduct(fromCenter, segment);
        float c = Vector3DotProduct(fromCenter, fromCenter) - obstacleRadius * obstacleRadius;
        float discriminant = b * b - 4.0f * a * c;
        if (discriminant < 0.0f) continue;

        float hitT = (-b - sqrtf(discriminant)) / (2.0f * a);
        if (hitT >= 0.0f && hitT < closestT) closestT = hitT;
    }

    if (closestT < 1.0f) {
        // Dung truoc vat can mot chut de camera khong nhap nhay do floating point va khong
        // nam nua trong mesh. Camera van cach Player toi thieu 0.75m de tranh zoom qua gan.
        float safetyT = 0.18f / segmentLength;
        float minDistanceT = std::min(0.75f / segmentLength, 1.0f);
        float safeT = std::max(minDistanceT, closestT - safetyT);
        desiredCameraPosition = Vector3Add(focusPosition, Vector3Scale(segment, safeT));
    }

    return desiredCameraPosition;
}
