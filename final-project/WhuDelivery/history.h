#pragma once
#include "search.h"
#include <string>
#include <vector>

namespace hist{

struct Record{
    std::string time;
    int method = 0;
    bool campus = false;
    Point start{},goal{};
    Grid grid;
    int steps = -1;
    int expanded = 0;
    double micros = 0;
    std::vector<Point> path;
};

struct Filter{
    int method = -1;
    int reachable = -1;
    int campus = -1;
};

struct Stats{
    int total = 0;
    int success = 0;
    double avgSteps = 0;
    double avgExpanded = 0;
    double avgMicros = 0;
};

std::string now();
bool append(const std::string &file, const std::vector<Record> &batch);
std::vector<Record> load(const std::string &file, int &skipped);
std::vector<Record> query(const std::vector<Record> &records, Filter filter);
Stats summarize(const std::vector<Record> &records);
bool exportCsv(const std::string &file, const std::vector<Record> &records);

}
