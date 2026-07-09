#include "AnimatorRegistry.h"
#include <algorithm>

AnimatorRegistry& AnimatorRegistry::instance() {
    static AnimatorRegistry s;
    return s;
}

void AnimatorRegistry::registerAnimator(Animator* anim) {
    animators_.push_back(anim);
}

void AnimatorRegistry::unregisterAnimator(Animator* anim) {
    animators_.erase(std::ranges::remove(animators_, anim).begin(),
        animators_.end());
}

void AnimatorRegistry::update(float dt_ms) {
    for (Animator* a : animators_)
        a->update(dt_ms);
}
