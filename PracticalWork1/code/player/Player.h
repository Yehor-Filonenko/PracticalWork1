#pragma once
#include <string>

#include "../animator/AnimationClip.h"
#include "../animator/Animator.h"

class Layout;

// Персонаж гравця: тримає набір анімаційних кліпів і відтворює їх через
// власний Animator, малює спрайт у Layout і підставляє символ поточної наживки.
//
// Кліпи вантажить loadClips("assets/player") один раз на старті гри.
// Структура файлів:
//   assets/player/player.json
//              ../walk_on/walk_on_0.txt
//              ../walk_out/walk_out_0.txt
//              ../idle/idle_0.txt
//              ../cast_rod/cast_rod_0.txt
//              ../waiting_rod/waiting_rod_0.txt


class Player {
public:
    // Набір анімацій персонажа; кожна має свій каталог кадрів у assets/player
    enum class Anim {
        WalkOn,     // прихід на місце лову
        WalkOut,    // уходить з місця лову
        Idle,       // нічого не робить
        CastRod,    // закидає вудку
        WaitingRod, // чекає улов із закинутою вудкою (loop)
    };

    Player();
    ~Player() = default;

    // Копіювання заборонено (всередині Animator, він non-copyable)
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    Player(Player&&) = default;
    Player& operator=(Player&&) = default;

    // Завантаження

    // Вантажить усі кліпи з baseDir (типово "assets/player").
    // Відсутні пропускаються.
    void loadClips(const std::string& baseDir = "assets/player");

    // Анімація

    // Ставить активну анімацію, одразу починає відтворення.
    void setAnim(Anim anim, bool autoPlay = true);

    Anim currentAnim() const { return currentAnim_; }

    // Колбек на кінець анімації (для non-loop кліпів).
    // Так FishGame дізнається, коли WalkOn дійшов кінця -> час ставати в Idle.
    void setOnAnimEnd(std::function<void()> cb);

    // Оновлює поточну анімацію.
    void update(float dt_ms);

    // Наживка

    // Символ, на який у спрайті замінюється 'x' (поточна наживка в руці гравця).
    void setBaitChar(char c) { baitChar_ = c; }

    // Рендер

    // Малює поточний кадр у Layout у позиції (x, y).
    // Прозорий символ '`'.
    // clipMinX - спрайт не малюється лівіше цього X (обрізка за меню).
    void render(Layout& layout, int x, int y, int clipMinX = 0) const;

private:
    // Кліпи
    AnimationClip clipWalkOn_;
    AnimationClip clipWalkOut_;
    AnimationClip clipIdle_;
    AnimationClip clipCastRod_;
    AnimationClip clipWaitingRod_;

    Animator animator_;
    Anim     currentAnim_ = Anim::Idle;

    // Наживка
    char baitChar_ = 'x'; // символ наживки, що підставляється замість 'x' у спрайті

    // Повертає кліп, що відповідає значенню Anim
    const AnimationClip& clipFor(Anim anim) const;

};
