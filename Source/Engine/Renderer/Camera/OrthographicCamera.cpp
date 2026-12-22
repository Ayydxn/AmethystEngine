#include "AmethystPCH.h"
#include "OrthographicCamera.h"

#include <glm/gtc/matrix_transform.hpp>

COrthographicCamera::COrthographicCamera(const glm::vec2& ViewportSize)
    : m_ViewportSize(ViewportSize), m_Position(ViewportSize * 0.5f) {}

glm::mat4 COrthographicCamera::GetViewProjectionMatrix() const
{
    const glm::vec2 HalfSize = m_ViewportSize / (2.0f * m_ZoomLevel);

    // Bottom is positive and top is negative because world +Y points down and D3D12's clip space +Y points up.
    // TODO: (Ayydxn) Above. Adjust for Vulkan.
    const glm::mat4 Projection = glm::orthoRH_ZO(-HalfSize.x, HalfSize.x, HalfSize.y, -HalfSize.y, -1.0f, 1.0f);

    const glm::mat4 CameraTransform = glm::translate(glm::mat4(1.0f), { m_Position.x, m_Position.y, 0.0f }) *
        glm::rotate(glm::mat4(1.0f), glm::radians(m_Rotation), { 0.0f, 0.0f, 1.0f });

    return Projection * glm::inverse(CameraTransform);
}

void COrthographicCamera::SetZoomLevel(float ZoomLevel)
{
    verifyEnginef(ZoomLevel > 0.0f, "Camera zoom must be greater than 0, but was {}!", ZoomLevel)
    if (ZoomLevel > 0.0f)
        m_ZoomLevel = ZoomLevel;
}
