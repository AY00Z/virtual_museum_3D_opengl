#include "Shapes.hpp"
#include <glimac/Sphere.hpp>
#include <src/tiny_obj_loader.h>
#include <iostream>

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

    
  
    static void addFace(std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices,
                        const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c, const glm::vec3 &d,
                        const glm::vec3 &normal)
    {
        uint32_t first = static_cast<uint32_t>(vertices.size());
        vertices.push_back(Vertex3D(a, normal, glm::vec2(0.f, 0.f)));
        vertices.push_back(Vertex3D(b, normal, glm::vec2(1.f, 0.f)));
        vertices.push_back(Vertex3D(c, normal, glm::vec2(1.f, 1.f)));
        vertices.push_back(Vertex3D(d, normal, glm::vec2(0.f, 1.f)));
        indices.insert(indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
    }

    void buildBox(float width, float height, float depth,
                  std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices)
    {
        float x = width / 2.f;
        float z = depth / 2.f;
        float h = height;

     
        addFace(vertices, indices, {-x, 0, z}, {x, 0, z}, {x, h, z}, {-x, h, z}, {0, 0, 1});     
        addFace(vertices, indices, {x, 0, -z}, {-x, 0, -z}, {-x, h, -z}, {x, h, -z}, {0, 0, -1}); 
        addFace(vertices, indices, {x, 0, z}, {x, 0, -z}, {x, h, -z}, {x, h, z}, {1, 0, 0});     
        addFace(vertices, indices, {-x, 0, -z}, {-x, 0, z}, {-x, h, z}, {-x, h, -z}, {-1, 0, 0}); 
        addFace(vertices, indices, {-x, h, z}, {x, h, z}, {x, h, -z}, {-x, h, -z}, {0, 1, 0});    
        addFace(vertices, indices, {-x, 0, -z}, {x, 0, -z}, {x, 0, z}, {-x, 0, z}, {0, -1, 0});   
    }

    bool loadObj(const std::string &path,
                 std::vector<Vertex3D> &vertices, std::vector<uint32_t> &indices)
    {
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string error = tinyobj::LoadObj(shapes, materials, path.c_str());
        if (!error.empty() || shapes.empty())
        {
            std::cerr << "Impossible de charger le modèle " << path << " : " << error << std::endl;
            return false;
        }

        // Un fichier .obj peut contenir plusieurs morceaux on les met tous dans le même Mesh
        for (const tinyobj::shape_t &shape : shapes)
        {
            const tinyobj::mesh_t &mesh = shape.mesh;
            uint32_t first = static_cast<uint32_t>(vertices.size());
            size_t vertexCount = mesh.positions.size() / 3;

            for (size_t i = 0; i < vertexCount; ++i)
            {
                glm::vec3 position(mesh.positions[3 * i], mesh.positions[3 * i + 1], mesh.positions[3 * i + 2]);
        
                glm::vec3 normal(0.f, 1.f, 0.f);
                if (mesh.normals.size() >= 3 * (i + 1))
                    normal = glm::vec3(mesh.normals[3 * i], mesh.normals[3 * i + 1], mesh.normals[3 * i + 2]);
                glm::vec2 uv(0.f, 0.f);
                if (mesh.texcoords.size() >= 2 * (i + 1))
                    uv = glm::vec2(mesh.texcoords[2 * i], mesh.texcoords[2 * i + 1]);

                vertices.push_back(Vertex3D(position, normal, uv));
            }
            for (unsigned int index : mesh.indices)
                indices.push_back(first + index);
        }
        return true;
    }
}