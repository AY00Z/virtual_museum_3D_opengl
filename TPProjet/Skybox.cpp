#include "Skybox.hpp"
#include <vector>


static std::vector<Vertex3D> createCubeVertices()
{
    std::vector<Vertex3D> vertices;
    for (int i = 0; i < 8; ++i)
    {
        glm::vec3 p((i & 1) ? 1.f : -1.f, (i & 2) ? 1.f : -1.f, (i & 4) ? 1.f : -1.f);
        vertices.push_back(Vertex3D(p, p, glm::vec2(0.f, 0.f)));
    }
    return vertices;
}

// Les 6 faces du cube 
static std::vector<uint32_t> createCubeIndices()
{
    return {
        0, 2, 6, 0, 6, 4, // face x = -1
        1, 5, 7, 1, 7, 3, // face x = +1
        0, 4, 5, 0, 5, 1, // face y = -1 
        2, 3, 7, 2, 7, 6, // face y = +1 
        0, 1, 3, 0, 3, 2, // face z = -1
        4, 6, 7, 4, 7, 5  // face z = +1
    };
}

Skybox::Skybox(const glimac::FilePath &vsPath, const glimac::FilePath &fsPath)
    : m_program(glimac::loadProgram(vsPath, fsPath)),
      m_cube(createCubeVertices(), createCubeIndices())
{
    m_uViewProjMatrixLocation = glGetUniformLocation(m_program.getGLId(), "uViewProjMatrix");
}

void Skybox::draw(const glm::mat4 &view, const glm::mat4 &projection)
{
    // On garde seulement la ROTATION de la caméra ==> le ciel suit la caméra
    glm::mat4 viewWithoutTranslation = glm::mat4(glm::mat3(view));

    m_program.use();
    glUniformMatrix4fv(m_uViewProjMatrixLocation, 1, GL_FALSE,
                       glm::value_ptr(projection * viewWithoutTranslation));

    // Le ciel n'écrit pas dans le buffer de profondeur 
    glDepthMask(GL_FALSE);
    m_cube.draw();
    glDepthMask(GL_TRUE);
}