#include "CameraManager.h"
#include "Map.h"
#include "raymath.h"
#include <cmath>

CameraManager::CameraManager()
    : distanceFromTarget(6.0f), heightOffset(1.2f), yaw(0.0f), pitch(0.5f) {
    camera.position = { 0.0f, 5.0f, -6.0f };
    camera.target = { 0.0f, 1.0f, 0.0f };
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    basePosition = camera.position;
    baseTarget = camera.target;
}

void CameraManager::Update(float deltaTime, Vector3 targetPosition, const Map& map) {
    if (shakeTimer > 0.0f) {
        shakeTimer -= deltaTime;
        if (shakeTimer <= 0.0f) {
            shakeTimer = 0.0f;
            shakeIntensity = 0.0f;
        }
    }

    if (IsCursorHidden()) {
        Vector2 mouseDelta = GetMouseDelta();
        float sensitivity = 0.003f;
        
        yaw -= mouseDelta.x * sensitivity;
        pitch += mouseDelta.y * sensitivity;
        
        float maxPitch = 85.0f * DEG2RAD;
        if (pitch > maxPitch) pitch = maxPitch;
        if (pitch < -maxPitch) pitch = -maxPitch;
    }

    Vector3 offset = {
        -distanceFromTarget * cosf(pitch) * sinf(yaw),
        distanceFromTarget * sinf(pitch),
        -distanceFromTarget * cosf(pitch) * cosf(yaw)
    };

    Vector3 desiredTarget = Vector3Add(targetPosition, { 0.0f, heightOffset, 0.0f });
    Vector3 desiredPosition = Vector3Add(desiredTarget, offset);
    desiredPosition = map.ResolveCameraCollision(desiredTarget, desiredPosition);

    float t = 1.0f - expf(-CAMERA_LERP_SPEED * deltaTime);
    basePosition = Vector3Lerp(basePosition, desiredPosition, t);
    // Vi basePosition duoc lerp tu frame truoc, kiem tra lan nua de no khong cat qua vat can
    // trong luc camera di chuyen nhanh tu vi tri cu sang vi tri moi.
    basePosition = map.ResolveCameraCollision(desiredTarget, basePosition);
    baseTarget = Vector3Lerp(baseTarget, desiredTarget, t);

    if (shakeTimer > 0.0f) {
        // Phat sinh offset ngau nhien cho camera shake
        float shakeOffsetX = (GetRandomValue(-100, 100) / 100.0f) * shakeIntensity;
        float shakeOffsetY = (GetRandomValue(-100, 100) / 100.0f) * shakeIntensity;
        float shakeOffsetZ = (GetRandomValue(-100, 100) / 100.0f) * shakeIntensity;
        
        Vector3 shakeVec = {shakeOffsetX, shakeOffsetY, shakeOffsetZ};
        camera.position = Vector3Add(basePosition, shakeVec);
        camera.target = Vector3Add(baseTarget, shakeVec);
    } else {
        camera.position = basePosition;
        camera.target = baseTarget;
    }
}
