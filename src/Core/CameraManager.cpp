#include "CameraManager.h"
#include "raymath.h"

CameraManager::CameraManager()
    : distanceFromTarget(6.0f), heightOffset(3.5f) {
    camera.position = { 0.0f, 5.0f, -6.0f };
    camera.target = { 0.0f, 1.0f, 0.0f };
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;
}

void CameraManager::Update(float deltaTime, Vector3 targetPosition, float targetFacingAngle) {
    // Camera bam theo phia sau lung nhan vat, dua theo facingAngle
    Vector3 offset = {
        -sinf(targetFacingAngle) * distanceFromTarget,
        heightOffset,
        -cosf(targetFacingAngle) * distanceFromTarget
    };

    // TODO: dung Vector3Lerp de camera di chuyen muot thay vi bam cung theo target
    camera.position = Vector3Add(targetPosition, offset);
    camera.target = Vector3Add(targetPosition, { 0.0f, 1.2f, 0.0f });
}
