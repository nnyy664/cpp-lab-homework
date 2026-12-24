#include "strategies.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <utility>
using namespace std;

namespace {
struct Node{
    int x, y;
    int steps = -1;
    Node* pre = nullptr;
};

struct Entry{
    int total;
    int steps;
    Node* node;
};

//同分比较
struct Compare{
    TieBreak rule;

    bool operator()(const Entry &a, const Entry &b) const{
        if(a.total!=b.total) return a.total>b.total;
        if(rule==TieBreak::FewerSteps) return a.steps>b.steps;
        if(rule==TieBreak::MoreSteps) return a.steps<b.steps;
        return false;
    }
};

const pair<int,int> dir[4] = {
    {1,0},
    {0,1},
    {-1,0},
    {0,-1}
};

//路径还原
void restorePath(Result &result, const Node &endNode){
    if(endNode.steps==-1) return;

    const Node* cur = &endNode;

    while (cur!=nullptr){
        result.path.push_back({cur->x,cur->y});
        cur = cur->pre;
    }

    reverse(result.path.begin(),result.path.end());
}
}

//BFS
Result bfs(const Grid &grid, Point start, Point goal){
    Result result;
    int n=grid.size(),m=grid[0].size();
    auto [sx,sy] = start;
    auto [ex,ey] = goal;

    vector<vector<Node>> nodes(n,vector<Node>(m));
    queue<Node*> q;

    nodes[sx][sy] = {sx,sy,0,nullptr};
    q.push(&nodes[sx][sy]);

    while (!q.empty()){
        Node* cur = q.front();
        q.pop();

        int x=cur->x;
        int y=cur->y;
        result.visited.push_back({x,y});

        if(x==ex && y==ey){
            break;
        }

        for(auto [dx,dy] : dir){
            int nx = x + dx;
            int ny = y + dy;

            if(nx>=0 && nx<n && ny>=0 && ny<m
               && grid[nx][ny]==0 && nodes[nx][ny].steps==-1){

                nodes[nx][ny] = {nx,ny,cur->steps + 1,cur};
                q.push(&nodes[nx][ny]);
            }
        }
    }

    restorePath(result,nodes[ex][ey]);
    result.ready = true;
    return result;
}

//Astar
Result astar(const Grid &grid, Point start, Point goal){
    return astarWithTieBreak(grid,start,goal,TieBreak::TotalOnly);
}

Result astarWithTieBreak(const Grid &grid, Point start, Point goal, TieBreak rule){
    Result result;
    int n=grid.size(),m=grid[0].size();
    auto [sx,sy] = start;
    auto [ex,ey] = goal;

    vector<vector<Node>> nodes(n,vector<Node>(m));
    priority_queue<Entry,vector<Entry>,Compare> q(Compare{rule});

    nodes[sx][sy] = {sx,sy,0,nullptr};

    int steps = 0;
    int remaining = abs(sx-ex) + abs(sy-ey);
    int total = steps + remaining;

    q.push({total,steps,&nodes[sx][sy]});

    while (!q.empty()){
        Entry entry = q.top();
        q.pop();

        Node* cur = entry.node;

        if(entry.steps!=cur->steps) continue;

        int x=cur->x;
        int y=cur->y;
        result.visited.push_back({x,y});

        if(x==ex && y==ey){
            break;
        }

        for(auto [dx,dy] : dir){
            int nx = x + dx;
            int ny = y + dy;

            if(nx>=0 && nx<n && ny>=0 && ny<m
               && grid[nx][ny]==0){

                int newSteps = cur->steps + 1;

                if(nodes[nx][ny].steps==-1 ||
                   newSteps<nodes[nx][ny].steps){

                    nodes[nx][ny] = {nx,ny,newSteps,cur};

                    int remaining = abs(nx-ex) + abs(ny-ey);
                    int total = newSteps + remaining;

                    q.push({total,newSteps,&nodes[nx][ny]});
                }
            }
        }
    }

    restorePath(result,nodes[ex][ey]);
    result.ready = true;
    return result;
}
