#pragma once
#include "raylib.h"

// Tach rieng camera khoi Player de tranh logic camera bi lan vao Player::Update()
class CameraManager {
public:
    CameraManager();

    void Update(float deltaTime, Vector3 targetPosition, float targetFacingAngle);
    Camera3D& GetCamera() { return camera; }

private:
    Camera3D camera;

    float distanceFromTarget;
    float heightOffset;
    // TODO: them mouse-look (yaw/pitch nguoi choi tu dieu chinh) neu can goc nhin tu do
};
