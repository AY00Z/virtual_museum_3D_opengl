#include "Texture.hpp"
#include <glimac/Image.hpp>
#include <iostream>

Texture::Texture(const glimac::FilePath &imagePath)
{
    glGenTextures(1, &m_id);
    glBindTexture(GL_TEXTURE_2D, m_id);

    // Chargement de l'image 
    std::unique_ptr<glimac::Image> image = glimac::loadImage(imagePath);
    if (image)
    {
  
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image->getWidth(), image->getHeight(), 0,
                     GL_RGBA, GL_FLOAT, image->getPixels());
    }
    else
    {
        // Image introuvable : texture rose de 1 pixel, pour que le problème se voie tout de suite (pour tester)
        std::cerr << "Texture introuvable : " << imagePath << std::endl;
        const float pink[4] = {1.f, 0.f, 1.f, 1.f};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_FLOAT, pink);
    }

    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(GL_TEXTURE_2D, 0);
}

Texture::~Texture()
{
    glDeleteTextures(1, &m_id);
}

void Texture::bind(GLuint unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_id);
}