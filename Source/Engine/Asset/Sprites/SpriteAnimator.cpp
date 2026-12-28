#include "AmethystPCH.h"
#include "SpriteAnimator.h"
#include "Core/Logging/Logging.h"

#include <cmath>

CSpriteAnimator::CSpriteAnimator(std::shared_ptr<const CSpriteSheet> SpriteSheet)
    : m_SpriteSheet(std::move(SpriteSheet)) {}

bool CSpriteAnimator::Play(const std::string_view Name, ESpritePlayMode SpritePlayMode)
{
    const FSpriteAnimation* Animation = m_SpriteSheet ? m_SpriteSheet->FindAnimation(Name) : nullptr;
    if (!Animation)
    {
        ENGINE_LOG_WARN_TAG("Asset Manager", "An animation called '{}' doesn't exist!", Name);
        return false;
    }

    if (Animation != m_Animation || SpritePlayMode == ESpritePlayMode::Restart)
    {
        m_Animation = Animation;
        m_Time = 0.0f;
    }

    return true;
}

void CSpriteAnimator::Restart()
{
    m_Time = 0.0f;
}

void CSpriteAnimator::Update(const float DeltaTime)
{
    if (!m_Animation)
        return;

    const float Duration = static_cast<float>(m_Animation->Frames.size()) / m_Animation->FramesPerSecond;

    m_Time += DeltaTime;
    m_Time = m_Animation->bShouldLoop ? std::fmod(m_Time, Duration) : (m_Time < Duration ? m_Time : Duration);
}

bool CSpriteAnimator::IsFinished() const
{
    return m_Animation && !m_Animation->bShouldLoop && m_Time >= static_cast<float>(m_Animation->Frames.size()) / m_Animation->FramesPerSecond;
}

const FSpriteFrame* CSpriteAnimator::GetFrame() const
{
    if (!m_Animation)
        return nullptr;

    uint64 Index = static_cast<uint64>(m_Time * m_Animation->FramesPerSecond);
    if (Index >= m_Animation->Frames.size())
        Index = m_Animation->Frames.size() - 1; // A finished animation holds its last frame.

    return &m_SpriteSheet->GetFrame(m_Animation->Frames[Index]);
}
