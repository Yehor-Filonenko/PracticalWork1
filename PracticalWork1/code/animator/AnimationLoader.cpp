#include "AnimationLoader.h"
#include "../io/FileIO.h"

namespace AnimationLoader {

    AnimationClip load(const std::string& baseName,
        const std::string& baseDir,
        const JsonValue& json) {
        if (!json.has("animation"))
            return AnimationClip{};

        const JsonValue& animJson = json.at("animation");
        float fps = animJson.has("fps") ? animJson.getFloat("fps") : 10.f;
        bool  loop = animJson.has("loop") ? animJson.getBool("loop") : true;

        const std::string framesDir = baseDir + "/" + baseName + "/";

        std::vector<std::vector<std::string>> frames;

        // До пропусків у нумерації кадрів (0,1,3,4 без 2):
        // Зупиняє лише після кількох пропусків поспіль.
        int misses = 0;
        for (int i = 0; misses < 8; ++i) {
            const std::string path = framesDir + baseName + "_" + std::to_string(i) + ".txt";

            // readLines повертає [] як для відсутнього, так і для порожнього файлу;
            // BOM обрізається всередині readLines.
            std::vector<std::string> lines = FileIO::readLines(path);
            if (lines.empty()) { ++misses; continue; }
            misses = 0;

            frames.push_back(std::move(lines));
        }

        if (frames.empty())
            return AnimationClip{};

        return AnimationClip::make(baseName, std::move(frames), fps, loop);
    }

    bool isAnimated(const AnimationClip& clip) {
        return !clip.frames.empty();
    }
}
