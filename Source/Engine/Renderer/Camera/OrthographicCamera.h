#pragma once

#include "Core/CoreDefines.h"

#include <glm/glm.hpp>

class AMETHYST_API COrthographicCamera
{
public:
    explicit COrthographicCamera(const glm::vec2& ViewportSize = { 1280.0f, 720.0f });

    glm::mat4 GetViewProjectionMatrix() const;

    // How much of the world is visible at a zoom of 1.
    const glm::vec2& GetViewportSize() const { return m_ViewportSize; }
    void SetViewportSize(const glm::vec2& ViewSize) { m_ViewportSize = ViewSize; }

    // The point in the world at the center of the screen.
    const glm::vec2& GetPosition() const { return m_Position; }
    void SetPosition(const glm::vec2& Position) { m_Position = Position; }

    float GetZoomLevel() const { return m_ZoomLevel; }
    void SetZoomLevel(float ZoomLevel);

    // In degrees, around the center of the screen.
    float GetRotation() const { return m_Rotation; }
    void SetRotation(float Rotation) { m_Rotation = Rotation; }
private:
    glm::vec2 m_ViewportSize;
    glm::vec2 m_Position;

    float m_ZoomLevel = 1.0f;
    float m_Rotation = 0.0f;
};
