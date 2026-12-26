#pragma once

#include <cstdint>
#include <vector>
#include "Vertex3D.hpp"
#include <string>


namespace Shapes
{

    void buildSphere(float radius, int discLat, int discLong,
                     std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices);

    void buildRectangle(float width, float height,
                        std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices);

                        

    void buildBox(float width, float height, float depth,
                  std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices);


    bool loadObj(const std::string &path,
                 std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices);
}