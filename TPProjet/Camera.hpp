#pragma once

#include <glimac/glm.hpp>


class Camera
{
public:
    Camera(const glm::vec3 &position, float yaw, float pitch);

    // Tourne la tête (valeurs en degrés)
    void rotate(float deltaYaw, float deltaPitch);

    void move(float forward, float right);

    // Matrice View à envoyer au shader
    glm::mat4 getViewMatrix() const;

    glm::vec3 getPosition() const { return m_position; }
    void setPosition(const glm::vec3 &position) { m_position = position; }

private:
    // Direction du regard calculée à partir des deux angles
    glm::vec3 getFrontVector() const;

    glm::vec3 m_position;
    float m_yaw;
    float m_pitch;
};