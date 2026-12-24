#pragma once
#include "workspace.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gdiplus.h>

inline constexpr int Width = 1280;
inline constexpr int Height = 800;

struct HitArea{
    int x, y, width, height;
    Command command;
    int argument;
    bool contains(int px, int py) const;
};

class View{
public:
    void render(Gdiplus::Graphics &graphics, const Workspace &workspace);
    const HitArea* hit(int x, int y) const;
    static Point cellAt(int x, int y);

private:
    std::vector<HitArea> buttons;
    void button(int x, int y, int width, int height, Command cmd,
                const std::wstring &text, bool on = false, int arg = 0, int size = 16);
    void header(Page page);
    void mapPanel(const Workspace &ui);
    void library(const Workspace &ui);
    void archive(const Workspace &ui);
};
