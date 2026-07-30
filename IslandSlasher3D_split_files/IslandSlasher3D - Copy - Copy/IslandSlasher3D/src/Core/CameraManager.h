#pragma once
#include "raylib.h"

class Map;

// Tach rieng camera khoi Player de tranh logic camera bi lan vao Player::Update()
class CameraManager {
public:
    CameraManager();

    void Update(float deltaTime, Vector3 targetPosition, const Map& map);
    float GetYaw() const { return yaw; }
    Camera3D& GetCamera() { return camera; }

    void AddScreenShake(float duration, float intensity) {
        shakeTimer = duration;
        shakeIntensity = intensity;
    }

private:
    Camera3D camera;

    float distanceFromTarget;
    float heightOffset;
    float yaw;
    float pitch;
    static constexpr float CAMERA_LERP_SPEED = 15.0f; // Tang toc do de camera bam muot hon

    float shakeTimer = 0.0f;
    float shakeIntensity = 0.0f;
    Vector3 basePosition;
    Vector3 baseTarget;
};
