#include "Player.h"
#include "../window/Layout.h"
#include "../io/JsonValue.h"
#include "../io/FileIO.h"

#include <string>
#include <algorithm>
#include <vector>

// Завантаження одного кліпу: читає кадри з baseDir/<clipName>/<clipName>_N.txt,
// а fps і loop бере з переданих параметрів.
namespace {

    AnimationClip loadClipFromDir(const std::string& baseDir,
        const std::string& clipName,
        float fps,
        bool  loop) {
        std::vector<std::vector<std::string>> frames;

        // зупиняємось лише після кількох пропусків кадрів поспіль.
        int misses = 0;
        for (int i = 0; misses < 8; ++i) {
            const std::string path =
                baseDir + "/" + clipName + "/" + clipName + "_" + std::to_string(i) + ".txt";

            // readLines повертає [] як для відсутнього, так і для порожнього файлу
            // (BOM обрізається всередині);
            std::vector<std::string> lines = FileIO::readLines(path);
            if (lines.empty()) { ++misses; continue; }
            misses = 0;

            frames.push_back(std::move(lines));
        }

        if (frames.empty())
            return AnimationClip{}; // кадрів немає анімація просто не малюється

        return AnimationClip::make(clipName, std::move(frames), fps, loop);
    }

    struct ClipParams { float fps; bool loop; };

    // Читає fps/loop одного кліпу з json-вузла { "fps": X, "loop": Y }.
    // Відсутні поля беруться з defaults.
    ClipParams readClipParams(const JsonValue& node, float defaultFps, bool defaultLoop) {
        ClipParams p;
        p.fps = node.has("fps") ? node.getFloat("fps") : defaultFps;
        p.loop = node.has("loop") ? node.getBool("loop") : defaultLoop;
        return p;
    }

}

Player::Player() {
    // Animator реєструється в AnimatorRegistry у власному конструкторі.
}

void Player::loadClips(const std::string& baseDir) {
    // Параметри кліпів, якщо файл є
    const std::string jsonPath = baseDir + "/player.json";
    JsonValue json = JsonValue::parseFile(jsonPath); // порожній валідний JsonValue, якщо файлу немає

    auto getParams = [&](const std::string& name, float defFps, bool defLoop) -> ClipParams {
        if (json.has("clips") && json.at("clips").has(name))
            return readClipParams(json.at("clips").at(name), defFps, defLoop);
        return { defFps, defLoop };
        };

    auto [wOnFps, wOnLoop]     = getParams("walk_on", 8.f, false);
    auto [wOutFps, wOutLoop]   = getParams("walk_out", 8.f, false);
    auto [idleFps, idleLoop]   = getParams("idle", 4.f, true);
    auto [castFps, castLoop]   = getParams("cast_rod", 6.f, false);
    auto [waitFps, waitLoop]   = getParams("waiting_rod", 3.f, true);

    clipWalkOn_     = loadClipFromDir(baseDir, "walk_on", wOnFps, wOnLoop);
    clipWalkOut_    = loadClipFromDir(baseDir, "walk_out", wOutFps, wOutLoop);
    clipIdle_       = loadClipFromDir(baseDir, "idle", idleFps, idleLoop);
    clipCastRod_    = loadClipFromDir(baseDir, "cast_rod", castFps, castLoop);
    clipWaitingRod_ = loadClipFromDir(baseDir, "waiting_rod", waitFps, waitLoop);

    // Початкова анімація (за замовчуванням idle)
    setAnim(currentAnim_);
}

void Player::setAnim(Anim anim, bool autoPlay) {
    currentAnim_ = anim;
    const AnimationClip& clip = clipFor(anim);
    animator_.setClip(&clip, autoPlay);

    // Кінець non-loop кліпу зловить Animator і викличе колбек, заданий через
    // setOnAnimEnd()
}

void Player::setOnAnimEnd(std::function<void()> cb) {
    animator_.setOnLoopEnd(std::move(cb));
}

void Player::update(float dt_ms) {
    animator_.update(dt_ms);
}

void Player::render(Layout& layout, int x, int y, int clipMinX) const {
    if (!animator_.hasClip()) return;

    // addTransparentSpriteLines малює кадр рядок за рядком (y, y+1, y+2, ...),
    // пропускаючи прозорий символ '`'.
    // Замінюємо 'x' у спрайті на символ поточної наживки.
    if (baitChar_ == 'x') {
        layout.addTransparentSpriteLines(x, y, animator_.getCurrentLines(), '`', clipMinX);
    }
    else {
        std::vector<std::string> lines = animator_.getCurrentLines();
        for (std::string& ln : lines) std::replace(ln.begin(), ln.end(), 'x', baitChar_);
        layout.addTransparentSpriteLines(x, y, lines, '`', clipMinX);
    }
}


// Допоміжне

const AnimationClip& Player::clipFor(Anim anim) const {
    switch (anim) {
    case Anim::WalkOn:     return clipWalkOn_;
    case Anim::WalkOut:    return clipWalkOut_;
    case Anim::Idle:       return clipIdle_;
    case Anim::CastRod:    return clipCastRod_;
    case Anim::WaitingRod: return clipWaitingRod_;
    }
    return clipIdle_; // fallback
}
