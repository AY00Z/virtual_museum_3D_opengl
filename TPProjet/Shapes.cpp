#include "Shapes.hpp"
#include <glimac/Sphere.hpp>

namespace Shapes
{
    void buildSphere(float radius, int discLat, int discLong,
                     std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices)
    {
        glimac::Sphere sphere(radius, discLat, discLong);

       
        const glimac::ShapeVertex *data = sphere.getDataPointer();
        for (GLsizei i = 0; i < sphere.getVertexCount(); ++i)
        {
            uint32_t index = static_cast<uint32_t>(vertices.size());
            vertices.push_back(Vertex3D(data[i].position, data[i].normal, data[i].texCoords));
            indices.push_back(index); 
        }
    }
}