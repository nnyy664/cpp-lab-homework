#include "maps.h"
#include "strategies.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
using namespace std;

namespace fs = filesystem;
using maps::Map;

void require(bool ok, const string &message){
    if(!ok) throw runtime_error(message);
}

bool same(const Map &a, const Map &b){
    return a.campus == b.campus && a.start == b.start &&
           a.goal == b.goal && a.grid == b.grid;
}

void checkRoutes(const Map &m, const string &name, int steps){
    require(maps::valid(m),name + " invalid");
    auto reference = bfs(m.grid,m.start,m.goal);
    require(reference.ready && int(reference.path.size()) - 1 == steps,name + " BFS");
    for(auto rule : {TieBreak::TotalOnly,TieBreak::FewerSteps,TieBreak::MoreSteps}){
        auto result = astarWithTieBreak(m.grid,m.start,m.goal,rule);
        require(result.ready && result.path.size() == reference.path.size(),name + " A*");
    }
    cout<<"PASS "<<name<<", steps="<<steps<<'\n';
}

//预设地图
void checkExamples(){
    struct Case{ const char* name; int steps; };
    const Case examples[] = {
        {"empty",32},{"detour",15},{"corridor",44},{"blocked",-1},{"same",0}
    };
    for(auto example : examples){
        Map loaded;
        string file = string("data/") + example.name + ".txt";
        require(maps::load(file,loaded),file + " not loaded");
        checkRoutes(loaded,example.name,example.steps);
    }
}

//地图编辑
void checkEdit(){
    Map m = maps::initial(true);
    checkRoutes(m,"campus",23);
    require(!maps::edit(m,{-1,0},2),"edge");
    require(!maps::edit(m,{14,20},0),"edge");
    require(!maps::edit(m,{1,1},3),"building");
    require(!maps::edit(m,{0,14},3),"lake");
    require(!maps::edit(m,m.start,2),"start");
    require(!maps::edit(m,m.goal,2),"goal");
    require(maps::edit(m,{12,14},2),"set wall");
    require(!maps::edit(m,{12,14},2),"duplicate");
    require(!maps::edit(m,{12,14},1),"place goal on wall");
    checkRoutes(m,"campus with obstacle",25);
    require(maps::edit(m,{12,14},3),"remove wall");
    require(same(m,maps::initial(true)),"restore terrain");
    require(maps::edit(m,m.goal,0),"same endpoints");
    checkRoutes(m,"same endpoints campus",0);
    m.grid[0][14] = 0;
    require(!maps::valid(m),"deleted lake cell");
    m.grid.pop_back();
    require(!maps::valid(m),"truncated map");
    cout<<"PASS editing\n";
}

//随机地图
void checkRandom(){
    int unreachable = 0;
    for(int density : {10,20,30,40}){
        for(unsigned seed=0;seed<100;seed++){
            for(bool ensure : {false,true}){
                Map m = maps::randomMap(seed,density,ensure);
                require(maps::valid(m),"invalid random map");
                require(maps::obstacleCount(m) == 280 * density / 100,"density");
                require(same(m,maps::randomMap(seed,density,ensure)),"seed");
                bool reachable = !bfs(m.grid,m.start,m.goal).path.empty();
                if(ensure) require(reachable,"reachability");
                else if(!reachable) unreachable++;
            }
        }
    }
    require(unreachable > 0,"unrestricted generator must allow unreachable maps");
    cout<<"PASS 800 random cases, unrestricted unreachable="<<unreachable<<"/400\n";
}

//存档测试
void checkFiles(const fs::path &dir){
    string file = (dir / "map.txt").string();
    string bad = (dir / "bad.txt").string();
    Map m = maps::initial(true);
    Map saved = maps::randomMap(17,20,true);
    Map loaded = saved;
    require(!maps::load(file,loaded) && same(loaded,saved),"missing file");
    require(maps::save(file,m) && maps::load(file,loaded) && same(m,loaded),"round trip");
    require(maps::save(file,saved),"replace old file");
    Map invalid = saved;
    invalid.grid[0][0] = 1;
    require(!maps::save(file,invalid),"bad map saved");
    require(maps::load(file,loaded) && same(loaded,saved),"old save lost");
    require(!maps::save(dir.string(),saved),"directory replaced");

    ifstream input(file);
    string text((istreambuf_iterator<char>(input)),{});
    auto header = text.find('\n');
    string body = text.substr(header);
    for(const auto &contents : {string(),text + "1",text.substr(0,header + 20),
            "2 0 0 13 19" + body,"0 0 0 -1 0" + body,"0 14 0 13 19" + body,
            "0 0 0 13 19 0" + body,"0 0 0 13 19\n2" + body.substr(2),
            "1 0 0 13 19" + body,string(9000,' ')}){
        ofstream(bad) << contents;
        require(!maps::load(bad,loaded) && same(loaded,saved),"corrupt input accepted");
    }
    ofstream(bad) << "\xef\xbb\xbf" << text;
    require(maps::load(bad,loaded) && same(loaded,saved),"UTF-8 BOM");
    input.close();
    fs::remove(file);
    fs::remove(bad);
    cout<<"PASS save, load and invalid input\n";
}

int main(){
    try{
        checkExamples();
        checkEdit();
        checkRandom();
        auto stamp = chrono::steady_clock::now().time_since_epoch().count();
        auto dir = fs::temp_directory_path() / ("whu-map-test-" + to_string(stamp));
        require(fs::create_directory(dir),"temporary directory");
        checkFiles(dir);
        require(fs::remove(dir),"temporary files left over");
    }catch(const exception &ex){
        cerr<<"FAIL "<<ex.what()<<'\n';
        return 1;
    }
}
