#pragma once

#include <glad/glad.h>
#include <glimac/Program.hpp>
#include <glimac/FilePath.hpp>
#include <glimac/glm.hpp>
#include "Mesh.hpp"


class Skybox
{
public:
    Skybox(const glimac::FilePath &vsPath, const glimac::FilePath &fsPath);

    // Dessine le ciel
    void draw(const glm::mat4 &view, const glm::mat4 &projection);

private:
    glimac::Program m_program;
    Mesh m_cube;
    GLint m_uViewProjMatrixLocation;
};