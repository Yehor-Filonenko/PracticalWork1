#include "Animator.h"
#include "AnimatorRegistry.h"

Animator::Animator() {
    AnimatorRegistry::instance().registerAnimator(this);
}

Animator::Animator(const AnimationClip* clip) {
    AnimatorRegistry::instance().registerAnimator(this);
    setClip(clip);
}

Animator::~Animator() {
    AnimatorRegistry::instance().unregisterAnimator(this);
}

void Animator::setClip(const AnimationClip* clip, bool autoPlay) {
    clip_ = clip;
    currentFrame_ = 0;
    elapsed_ms_ = 0.f;
    playing_ = false;
    if (clip_ && autoPlay)
        play();
}

void Animator::play() { if (clip_) playing_ = true; }
void Animator::stop() { playing_ = false; }
void Animator::reset() { currentFrame_ = 0; elapsed_ms_ = 0.f; playing_ = false; }

void Animator::setOnFrameChange(FrameCallback cb) { onFrameChange_ = std::move(cb); }
void Animator::setOnLoopEnd(LoopCallback cb) { onLoopEnd_ = std::move(cb); }

float Animator::frameDuration_ms() const {
    if (!clip_ || clip_->frames.empty()) return 100.f;
    const float dur = clip_->frames[currentFrame_].duration_ms;
    return (dur > 0.f) ? dur : (1000.f / clip_->fps);
}

void Animator::advanceFrame() {
    const int count = static_cast<int>(clip_->frames.size());
    const int next = currentFrame_ + 1;

    if (next >= count) {
        if (onLoopEnd_) onLoopEnd_();
        if (clip_->loop) {
            currentFrame_ = 0;
        }
        else {
            playing_ = false;
            return;
        }
    }
    else {
        currentFrame_ = next;
    }

    if (onFrameChange_)
        onFrameChange_(currentFrame_, clip_->frames[currentFrame_]);
}

void Animator::update(float dt_ms) {
    if (!playing_ || !clip_ || clip_->frames.empty()) return;

    elapsed_ms_ += dt_ms;
    while (elapsed_ms_ >= frameDuration_ms()) {
        elapsed_ms_ -= frameDuration_ms();
        advanceFrame();
        if (!playing_) break;
    }
}

const Frame& Animator::getCurrentFrame() const {
    static const Frame empty{};
    if (!clip_ || clip_->frames.empty()) return empty;
    return clip_->frames[currentFrame_];
}

const std::vector<std::string>& Animator::getCurrentLines() const {
    return getCurrentFrame().lines;
}
