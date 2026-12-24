#pragma once

#include "search.h"
#include <string>

namespace maps{

inline constexpr int Rows = 14;
inline constexpr int Cols = 20;

struct Map{
    Grid grid;
    bool campus = false;
    Point start{0,0};
    Point goal{Rows - 1,Cols - 1};
};

struct Block{
    int x, y, w, h;
    const wchar_t* name;
};

inline constexpr Block blocks[] = {
    {1,1,4,2,L"桂园食堂"},
    {7,1,5,3,L"图书馆"},
    {2,6,4,2,L"教五楼"},
    {9,6,3,2,L"老斋舍"},
    {14,6,4,2,L"樱顶"},
    {1,10,4,3,L"信息学部"},
    {7,10,5,2,L"梅园操场"},
    {15,10,4,2,L"枫园宿舍"}
};

bool inside(Point p);
bool lake(int row, int col);
bool fixed(bool campus, Point p);
Grid terrain(bool campus);
Map initial(bool campus);
bool valid(const Map &map);
int obstacleCount(const Map &map);

bool edit(Map &map, Point p, int tool);

Map randomMap(unsigned seed, int density, bool ensureReachable);

bool load(const std::string &file, Map &dest);
bool save(const std::string &file, const Map &map);

}
