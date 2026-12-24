#include "maps.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <utility>
using namespace std;

namespace maps{

bool inside(Point p){
    return p.row >= 0 && p.row < Rows && p.col >= 0 && p.col < Cols;
}

//固定地形
bool lake(int row, int col){
    return inside({row,col}) && row < 5 && col >= 14 + row * row / 6;
}

bool fixed(bool campus, Point p){
    if(!campus || !inside(p)) return false;
    if(lake(p.row,p.col)) return true;

    for(const Block &b : blocks){
        if(p.row>=b.y && p.row<b.y + b.h &&
            p.col >= b.x && p.col < b.x + b.w){
            return true;
        }
    }
    return false;
}

//地图初始化
Grid terrain(bool campus){
    Grid base(Rows,vector<int>(Cols));
    if(campus){
        for(int r=0;r<Rows;r++){
            for(int c=0;c<Cols;c++){
                base[r][c] = fixed(true,{r,c});
            }
        }
    }
    return base;
}

Map initial(bool campus){
    Map m;
    m.grid = terrain(campus);
    m.campus = campus;
    if(campus){
        m.start = {3,2};
        m.goal = {12,16};
    }
    return m;
}

//地图检查
bool valid(const Map &map){
    if(map.grid.size()!=Rows || !inside(map.start) || !inside(map.goal)){
        return false;
    }
    for(int r=0;r<Rows;r++){
        if(map.grid[r].size()!=Cols) return false;
        for(int c=0;c<Cols;c++){
            int value = map.grid[r][c];
            if(value!=0 && value!=1) return false;
            if(!value && fixed(map.campus,{r,c})) return false;
        }
    }
    return map.grid[map.start.row][map.start.col] == 0 &&
           map.grid[map.goal.row][map.goal.col] == 0;
}

int obstacleCount(const Map &map){
    int count = 0;
    for(const auto &row : map.grid){
        count += std::count(row.begin(),row.end(),1);
    }
    return count;
}

//编辑地图
bool edit(Map &map, Point p, int tool){
    if(!inside(p) || fixed(map.campus,p)) return false;
    if(map.grid.size()!=Rows || map.grid[p.row].size()!=Cols) return false;

    int &value = map.grid[p.row][p.col];
    if(tool==0 || tool==1){
        Point &endpoint = (tool == 0) ? map.start : map.goal;
        if(value!=0 || p==endpoint) return false;
        endpoint = p;
        return true;
    }

    if(tool!=2 && tool!=3) return false;
    if(p==map.start || p==map.goal) return false;
    int nextValue = (tool == 2) ? 1 : 0;
    if(value==nextValue) return false;
    value = nextValue;
    return true;
}

namespace {

//随机障碍
unsigned randomIndex(mt19937 &engine, unsigned count){
    const auto limit = mt19937::max() - mt19937::max() % count;
    auto value = engine();
    while (value>=limit) value = engine();
    return value % count;
}

void protectRoute(Grid &reserved, mt19937 &engine){
    int r = 0,c = 0;
    reserved[r][c] = 1;
    while (r<Rows - 1 || c<Cols - 1){
        int down = Rows - 1 - r;
        int right = Cols - 1 - c;
        if(randomIndex(engine,down + right)<unsigned(down)) r++;
        else c++;
        reserved[r][c] = 1;
    }
}

Map placeObstacles(mt19937 &engine, int count, bool keepRoute){
    Map m = initial(false);
    Grid reserved = m.grid;
    reserved[m.start.row][m.start.col] = 1;
    reserved[m.goal.row][m.goal.col] = 1;
    if(keepRoute) protectRoute(reserved,engine);

    vector<Point> candidates;
    for(int r=0;r<Rows;r++){
        for(int c=0;c<Cols;c++){
            if(!reserved[r][c]) candidates.push_back({r,c});
        }
    }

    for(int i=0;i<count;i++){
        unsigned index = randomIndex(engine,unsigned(candidates.size()));
        Point p = candidates[index];
        m.grid[p.row][p.col] = 1;
        candidates[index] = candidates.back();
        candidates.pop_back();
    }
    return m;
}

//地图读写
bool readMap(istream &input, Map &m){
    string line;
    if(!getline(input,line)) return false;
    if(line.compare(0,3,"\xef\xbb\xbf")==0) line.erase(0,3);

    istringstream header(line);
    int theme;
    if(!(header >> theme >> m.start.row >> m.start.col >> m.goal.row >> m.goal.col)){
        return false;
    }
    if(theme!=0 && theme!=1) return false;
    if(!(header >> ws).eof()) return false;
    m.campus = (theme == 1);

    m.grid.assign(Rows,vector<int>(Cols));
    for(auto &row : m.grid){
        if(!getline(input,line)) return false;
        istringstream cells(line);
        for(int &value : row){
            if(!(cells >> value)) return false;
        }
        if(!(cells >> ws).eof()) return false;
    }
    input >> ws;
    return !input.bad() && input.eof() && valid(m);
}

void writeMap(ostream &out, const Map &m){
    out<<m.campus<<' '<<m.start.row<<' '<<m.start.col<<' '
        <<m.goal.row<<' '<<m.goal.col<<'\n';
    for(const auto &row : m.grid){
        for(int c=0;c<Cols;c++){
            if(c!=0) out << ' ';
            out<<row[c];
        }
        out<<'\n';
    }
}

}

//生成随机地图
Map randomMap(unsigned seed, int density, bool ensureReachable){
    mt19937 engine(seed);
    int percent = clamp(density,0,40);
    int count = (Rows * Cols * percent + 50) / 100;

    for(int attempt=0;attempt<64;attempt++){
        Map candidate = placeObstacles(engine,count,false);
        if(!ensureReachable || !bfs(candidate.grid,candidate.start,candidate.goal).path.empty()){
            return candidate;
        }
    }
    return placeObstacles(engine,count,true);
}

//读档与存档
bool load(const string &file, Map &dest){
    error_code ec;
    auto size = filesystem::file_size(file,ec);
    if(ec || size>8192) return false;

    ifstream input(file,ios::binary);
    Map loaded;
    if(!input || !readMap(input,loaded)) return false;
    dest = std::move(loaded);
    return true;
}

bool save(const string &file, const Map &map){
    if(file.empty() || !valid(map)) return false;
    namespace fs = filesystem;
    const fs::path target(file);
    const auto tick = chrono::steady_clock::now().time_since_epoch().count();
    const fs::path staging = target.parent_path() / ("map-save-" + to_string(tick));
    error_code ec;
    if(!fs::create_directory(staging,ec)) return false;

    const fs::path temp = staging / "new.txt";
    ofstream out(temp);
    writeMap(out,map);
    out.close();
    if(out) fs::rename(temp,target,ec);
    bool ok = out && !ec;
    if(!ok) fs::remove(temp,ec);
    fs::remove(staging,ec);
    return ok;
}

}
