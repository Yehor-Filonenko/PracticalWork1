#pragma once
#include <vector>
#include <string>
#include <functional>

struct Frame {
    std::vector<std::string> lines;  // рядки спрайту цього кадру
    float duration_ms = 0.f;         // тривалість кадру (0 = use clip default)
};

struct AnimationClip {
    std::string              name;
    std::vector<Frame>       frames;
    float                    fps = 10.f;   // кадрів/сек за замовчуванням
    bool                     loop = true;

    // побудувати кліп з рівних кадрів і спільним fps
    static AnimationClip make(std::string name,
        std::vector<std::vector<std::string>> spriteFrames,
        float fps = 10.f,
        bool loop = true) {
        AnimationClip c;
        c.name = std::move(name);
        c.fps = fps;
        c.loop = loop;
        for (auto& lines : spriteFrames)
            c.frames.push_back({ std::move(lines), 0.f });
        return c;
    }
};
