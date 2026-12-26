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

    
    void buildRectangle(float width, float height,
                        std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices)
    {
        float w = width / 2.f;
        float h = height / 2.f;
        glm::vec3 normal(0.f, 0.f, 1.f);
        uint32_t first = static_cast<uint32_t>(vertices.size());


        vertices.push_back(Vertex3D(glm::vec3(-w, -h, 0.f), normal, glm::vec2(0.f, 1.f))); 
        vertices.push_back(Vertex3D(glm::vec3(w, -h, 0.f), normal, glm::vec2(1.f, 1.f)));  
        vertices.push_back(Vertex3D(glm::vec3(w, h, 0.f), normal, glm::vec2(1.f, 0.f)));   
        vertices.push_back(Vertex3D(glm::vec3(-w, h, 0.f), normal, glm::vec2(0.f, 0.f))); 

        indices.insert(indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
    }
}