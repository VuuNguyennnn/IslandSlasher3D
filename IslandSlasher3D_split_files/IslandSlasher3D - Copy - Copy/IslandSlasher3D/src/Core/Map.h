#pragma once
#include "raylib.h"
#include <vector>

// Ve dia hinh dao va cac chuong ngai vat (cay, da...)
// Tuan sau co the mo rong: doc height-map tu anh, hoac collision voi cay
class Map {
public:
    Map();

    void Load();   // TODO: load model/texture dao that su
    void Draw();

    float GetGroundHeight(Vector3 position) const; // TODO: cho dia hinh khong bang phang
    float GetIslandRadius() const { return islandRadius; }

    // Keo camera vao truoc chướng ngai vat tren doan tu diem nhin cua Player den vi tri
    // camera mong muon. CameraManager goi ham nay moi frame truoc khi gan camera.position.
    Vector3 ResolveCameraCollision(Vector3 focusPosition, Vector3 desiredCameraPosition,
                                   float cameraRadius = 0.30f) const;

private:
    struct StaticProp {
        Vector3 position;
        float radius; // dung cho collision don gian voi cay/da
    };

    float islandRadius;
    std::vector<StaticProp> props;
};
