#pragma once

class Layout;
class QteMinigame;

// Лише читає стан QTE і пише символи в Layout;
class QteRenderer {
public:
    // Малює смугу підсічки та таймер для заданої мінігри.
    static void render(Layout& layout, const QteMinigame& qte, float shakeTimer);
};
