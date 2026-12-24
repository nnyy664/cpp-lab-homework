#pragma once
#include "maps.h"
#include "history.h"
#include <array>
#include <string>

inline constexpr int MethodCount = 4;
inline constexpr int ReferenceMethod = 3;
inline constexpr const wchar_t* MethodNames[] = {
    L"A*  仅比总数",L"A*  已走较少",L"A*  已走较多",L"BFS  基准"
};

struct Trial{
    Result result;
    double micros = 0.0;
    int length() const{
        return static_cast<int>(result.path.size()) - 1;
    }
};

Result solve(const maps::Map &map, int method);
bool checkRoute(const maps::Map &map, const Result &result);

class Planner{
public:
    maps::Map map = maps::initial(true);
    std::array<Trial,MethodCount> trials{};
    int selected = 0;
    int frame = 0;
    int speed = 1;
    bool paused = false;
    bool compared = false;

    const Trial &current() const;
    int lastFrame() const;
    bool playing() const;
    void clear();
    void select(int index);
    void rewind();
    void tick();
    void step(int amount);
    void finish();
    bool plan(bool all);
    bool restore(const hist::Record &record);
    std::vector<hist::Record> records() const;
};
