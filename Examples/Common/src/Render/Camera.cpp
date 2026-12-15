//
// Created by alan on 15/09/2026.
//

#include "Render/Camera.h"
#include <cmath>

void Camera::ProcessMovement(Direction dir, double deltaTime) {
    float velocity = CameraSpeed * deltaTime;
    switch (dir) {
        case Direction::Forward:
            m_Position += m_Front * velocity;
            break;
        case Direction::Backward:
            m_Position -= m_Front * velocity;
            break;
        case Direction::Left:
            m_Position -= m_Right * velocity;
            break;
        case Direction::Right:
            m_Position += m_Right * velocity;
            break;
    }
    UpdateVectors();
}

void Camera::ProcessRotation(double xOffset, double yOffset) {
    xOffset *= CameraSpeed;
    yOffset *= CameraSpeed;

    m_Yaw += xOffset;
    m_Pitch += yOffset;

    if (m_Pitch > 89.0f) {
        m_Pitch = 89.0f;
    } else if (m_Pitch < -89.0f) {
        m_Pitch = -89.0f;
    }

    UpdateVectors();
}

void Camera::ProcessResize(int width, int height) {
    m_Width = width;
    m_Height = height;
}

glm::mat4 Camera::GetViewMatrix() {
    return glm::lookAtLH(m_Position, m_Position + m_Front, m_Up);
}

glm::mat4 Camera::GetProjectionMatrix() {
    return glm::infinitePerspectiveLH_ZO(glm::radians(45.0f), (float)m_Width / (float)m_Height, 0.001f);
}

void Camera::UpdateVectors() {
    glm::vec3 front;
    front.x = -sin(glm::radians(m_Yaw)) * cos(glm::radians(m_Pitch));
    front.y = sin(glm::radians(m_Pitch));
    front.z = cos(glm::radians(m_Yaw)) * cos(glm::radians(m_Pitch));

    m_Front = glm::normalize(front);
    m_Right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), m_Front));
    m_Up = glm::normalize(glm::cross(m_Front, m_Right));
}

LightCamera::LightCamera(glm::vec3 eye, glm::vec3 center) {
    glm::vec3 front = glm::normalize(center - eye);
    glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), front));
    if (std::isnan(right.x)) {
        right = glm::normalize(glm::cross(glm::vec3(0.0f, 0.0f, 1.0f), front));
    }
    glm::vec3 up = glm::normalize(glm::cross(front, right));

    m_View = glm::lookAtLH(eye, center, up);
    m_Projection = glm::orthoLH_ZO(-16.0f, 16.0f, -16.0f, 16.0f, 0.001f, 100.0f);
}