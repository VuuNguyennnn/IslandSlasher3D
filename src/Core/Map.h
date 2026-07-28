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

private:
    struct StaticProp {
        Vector3 position;
        float radius; // dung cho collision don gian voi cay/da
    };

    float islandRadius;
    std::vector<StaticProp> props;
};
