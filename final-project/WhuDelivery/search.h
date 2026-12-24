#pragma once
#include <vector>

struct Point{
    int row, col;
    bool operator==(Point b) const{
        return row==b.row && col==b.col;
    }
};

using Grid = std::vector<std::vector<int>>;

struct Result{
    bool ready = false;
    std::vector<Point> visited;
    std::vector<Point> path;
};

Result bfs(const Grid &grid, Point start, Point goal);
Result astar(const Grid &grid, Point start, Point goal);
