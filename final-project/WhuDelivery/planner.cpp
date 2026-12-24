#include "planner.h"
#include "strategies.h"
#include <cmath>
#include <algorithm>
#include <chrono>
#include <utility>
using namespace std;

//选择算法
Result solve(const maps::Map &m, int method){
    switch(method){
    case 0:
        return astar(m.grid,m.start,m.goal);
    case 1:
        return astarWithTieBreak(m.grid,m.start,m.goal,TieBreak::FewerSteps);
    case 2:
        return astarWithTieBreak(m.grid,m.start,m.goal,TieBreak::MoreSteps);
    case ReferenceMethod:
        return bfs(m.grid,m.start,m.goal);
    default:
        return {};
    }
}

namespace {
bool open(const maps::Map &m, Point p){
    return maps::inside(p) && m.grid[p.row][p.col] == 0;
}

//计时
Trial measure(const maps::Map &m, int method){
    using Clock = chrono::steady_clock;
    constexpr int repeats = 20;
    array<double,7> samples;
    Trial run;
    run.result = solve(m,method);
    for(double &sample : samples){
        auto begin = Clock::now();
        for(int i=0;i<repeats;i++){
            auto computed = solve(m,method);
            if(!computed.ready) return {};
        }
        auto elapsed = Clock::now() - begin;
        sample = chrono::duration<double,micro>(elapsed).count() / repeats;
    }
    sort(samples.begin(),samples.end());
    run.micros = samples[samples.size() / 2];
    return run;
}
}

//路径检查
bool checkRoute(const maps::Map &m, const Result &result){
    if(!maps::valid(m) || !result.ready || result.visited.empty()) return false;
    if(!(result.visited.front()==m.start)) return false;
    bool seen[maps::Rows][maps::Cols] = {};
    for(Point p : result.visited){
        if(!open(m,p) || seen[p.row][p.col]) return false;
        seen[p.row][p.col] = true;
    }
    if(result.path.empty()) return !seen[m.goal.row][m.goal.col];
    if(!(result.path.front()==m.start) || !(result.path.back()==m.goal)) return false;
    if(!(result.visited.back()==m.goal)) return false;
    Point prev = m.start;
    for(size_t i=0;i<result.path.size();i++){
        Point p = result.path[i];
        if(!open(m,p) || !seen[p.row][p.col]) return false;
        seen[p.row][p.col] = false;
        int gap = abs(p.row - prev.row) + abs(p.col - prev.col);
        if(i>0 && gap!=1) return false;
        prev = p;
    }
    return true;
}

//回放控制
const Trial &Planner::current() const{
    return trials[selected];
}

int Planner::lastFrame() const{
    const Result &r = current().result;
    return static_cast<int>(r.visited.size() + r.path.size());
}

bool Planner::playing() const{
    return !paused && frame < lastFrame();
}

void Planner::clear(){
    trials = {};
    compared = false;
    rewind();
}

void Planner::select(int index){
    if(index<0 || index>=MethodCount) return;
    if(!compared && selected!=index) clear();
    selected = index;
    rewind();
}

void Planner::rewind(){
    paused = false;
    frame = 0;
}

void Planner::tick(){
    if(playing()) frame = min(lastFrame(),frame + speed);
}

void Planner::step(int amount){
    frame = clamp(frame + amount,0,lastFrame());
    paused = frame < lastFrame();
}

void Planner::finish(){
    frame = lastFrame();
    paused = false;
}

//寻路与对比
bool Planner::plan(bool all){
    clear();
    if(!maps::valid(map)) return false;
    array<Trial,MethodCount> pending;
    for(int i=0;i<MethodCount;i++){
        if(!all && i!=selected) continue;
        pending[i] = measure(map,i);
        if(!checkRoute(map,pending[i].result)) return false;
    }
    if(all){
        int reference = pending[ReferenceMethod].length();
        for(const Trial &run : pending){
            if(run.length()!=reference) return false;
        }
    }
    trials = std::move(pending);
    compared = all;
    return true;
}

//生成记录
vector<hist::Record> Planner::records() const{
    vector<hist::Record> batch;
    string when = hist::now();
    for(int i=0;i<MethodCount;i++){
        const auto &run = trials[i];
        if(!run.result.ready) continue;
        hist::Record row;
        row.time = when;
        row.method = i;
        row.campus = map.campus;
        row.start = map.start;
        row.goal = map.goal;
        row.grid = map.grid;
        row.steps = run.length();
        row.expanded = static_cast<int>(run.result.visited.size());
        row.micros = run.micros;
        row.path = run.result.path;
        batch.push_back(std::move(row));
    }
    return batch;
}

//恢复记录
bool Planner::restore(const hist::Record &row){
    if(row.method<0 || row.method>=MethodCount) return false;
    maps::Map saved{row.grid,row.campus,row.start,row.goal};
    if(!maps::valid(saved)) return false;
    Result replay = solve(saved,row.method);
    if(!checkRoute(saved,replay)) return false;
    if(replay.path!=row.path || int(replay.visited.size())!=row.expanded) return false;
    clear();
    map = std::move(saved);
    selected = row.method;
    trials[selected] = {std::move(replay),row.micros};
    return true;
}
