#pragma once

#include "SpriteSheet.h"

// Controls what CSpriteAnimator::Play does when passed the currently active animation.
// Switching animations always starts from the first frame.
enum class ESpritePlayMode : uint8
{
    // Leaves playback where it is, so calling Play() every frame is safe. A finished animation stays on its last frame.
    ContinueIfCurrent,

    // Self-explanatory. Jumps back to the first frame.
    Restart
};

// Used for animation a sprite sheet based on the sprite sheet's own JSON info.
class AMETHYST_API CSpriteAnimator
{
public:
    explicit CSpriteAnimator(std::shared_ptr<const CSpriteSheet> SpriteSheet);

    bool Play(std::string_view Name, ESpritePlayMode SpritePlayMode = ESpritePlayMode::ContinueIfCurrent);
    void Restart(); // Restarts the animation that was last successfully played.
    void Update(float DeltaTime); // TODO: (Ayydxn) Probably should use the song position instead of delta time.

    // Only ever true for animations that don't loop.
    bool IsFinished() const;

    // All null until an animation has been played.
    const FSpriteAnimation* GetAnimation() const { return m_Animation; }
    const FSpriteFrame* GetFrame() const;
    const CSpriteSheet* GetSpriteSheet() const { return m_SpriteSheet.get(); }
private:
    const FSpriteAnimation* m_Animation = nullptr;

    std::shared_ptr<const CSpriteSheet> m_SpriteSheet;

    float m_Time = 0.0f;
};
