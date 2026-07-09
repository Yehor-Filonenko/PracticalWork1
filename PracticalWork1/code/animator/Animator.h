#pragma once
#include "AnimationClip.h"
#include <functional>

class Animator {
public:
    using FrameCallback = std::function<void(int frameIndex, const Frame&)>;
    using LoopCallback = std::function<void()>;

    Animator();
    explicit Animator(const AnimationClip* clip);
    ~Animator();

    // Копіювання заборонено, Animator зареєстрований в AnimatorSystem за вказівником
    Animator(const Animator&) = delete;
    Animator& operator=(const Animator&) = delete;
    Animator(Animator&&) = default;
    Animator& operator=(Animator&&) = default;

    void setClip(const AnimationClip* clip, bool autoPlay = true);

    void play();
    void stop();
    void reset();

    void setOnFrameChange(FrameCallback cb);
    void setOnLoopEnd(LoopCallback cb);

    void update(float dt_ms);

    const Frame& getCurrentFrame()      const;
    const std::vector<std::string>& getCurrentLines()      const;
    bool                             hasClip()              const { return clip_ != nullptr; }

private:
    const AnimationClip* clip_ = nullptr;
    int                  currentFrame_ = 0;
    float                elapsed_ms_ = 0.f;
    bool                 playing_ = false;

    FrameCallback onFrameChange_;
    LoopCallback  onLoopEnd_;

    float frameDuration_ms() const;
    void  advanceFrame();
};
