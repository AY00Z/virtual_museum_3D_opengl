#pragma once

#include <glad/glad.h>
#include <glimac/FilePath.hpp>


class Texture
{
public:
    explicit Texture(const glimac::FilePath &imagePath);
    ~Texture();
    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;
    void bind(GLuint unit) const;

private:
    GLuint m_id;
};