#pragma once

#include <cstdint>
#include <vector>
#include "Vertex3D.hpp"

// Plan du musée 

namespace MuseumLayout
{
    const float WALL_HEIGHT = 5.f;

    // Salle 1 
    const float ROOM1_XMIN = -21.f;
    const float ROOM1_XMAX = -1.f;

    // Salle 2 
    const float ROOM2_XMIN = 1.f;
    const float ROOM2_XMAX = 21.f;

    // profondeur de la salle 
    const float ROOM_ZMIN = -12.f;
    const float ROOM_ZMAX = 12.f;

    // Passage entre les deux salles 
    const float PASSAGE_ZMIN = -2.f;
    const float PASSAGE_ZMAX = 2.f;

    // Distance minimale entre le visiteur et un mur 
    const float PLAYER_RADIUS = 0.3f;

    // Renvoie true si le visiteur peut se tenir au point (x, z) du sol
    bool isWalkable(float x, float z);


    void buildFloors(std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices);
    void buildWalls(std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices);
}