#include "planner.h"

#include <array>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
using namespace std;

namespace {
const char* const methods[MethodCount] = {"A*-total","A*-fewer","A*-more","BFS"};

//实验数据
void csvRow(ostream &out, const string &scenario, const maps::Map &map,
            int method,const Result &result, double micros = -1, int density = -1, int seed = -1){
    out<<scenario<<',';
    if(density>=0) out << density;
    out<<',';
    if(seed>=0) out << seed;
    out<<','<<map.start.row<<','<<map.start.col
        <<','<<map.goal.row<<','<<map.goal.col<<','<<methods[method]
        <<','<<int(result.path.size()) - 1<<','<<result.visited.size()<<',';
    if(micros>=0) out << fixed << setprecision(3) << micros;
    out<<'\n';
}

void measure(ostream &out, const string &scenario, const maps::Map &map, int expected){
    Planner planner;
    planner.map = map;
    if(!planner.plan(true) || planner.trials[ReferenceMethod].length()!=expected){
        throw runtime_error(scenario + " failed route or distance check");
    }
    cout<<scenario<<" steps="<<expected;
    for(int i=0;i<MethodCount;i++){
        const Trial &trial = planner.trials[i];
        csvRow(out,scenario,map,i,trial.result,trial.micros);
        cout<<' '<<methods[i]<<'='<<trial.result.visited.size()
                  <<'/'<<fixed<<setprecision(3)<<trial.micros<<"us";
    }
    cout<<'\n';
}

//距离更新测试
maps::Map relaxationCase(){
    const char* const layout[] = {"00000","00011","01000","10010","11000"};
    maps::Map map{Grid(maps::Rows,vector<int>(maps::Cols,1)),false,{4,3},{0,4}};
    for(int r=0;r<5;r++){
        for(int c=0;c<5;c++) map.grid[r][c] = layout[r][c] - '0';
    }
    return map;
}

//固定地图
void presets(ostream &out){
    auto campus = maps::initial(true);
    measure(out,"campus",campus,23);
    if(!maps::edit(campus,{12,14},2)) throw runtime_error("Cannot add campus obstacle");
    measure(out,"campus-wall",campus,25);

    struct Preset{ const char* name; int steps; };
    const Preset tests[] = {
        {"empty",32},{"detour",15},{"corridor",44},{"blocked",-1},{"same",0}
    };
    for(auto test : tests){
        maps::Map map;
        string file = string("data/") + test.name + ".txt";
        if(!maps::load(file,map)) throw runtime_error("Cannot load " + file);
        measure(out,test.name,map,test.steps);
    }
    measure(out,"relaxation",relaxationCase(),7);
}

//随机地图
void randomCases(ostream &out){
    int reachable = 0;
    array<int,MethodCount> totals{};
    for(int density : {10,20,30,40}){
        int count = 0;
        for(int seed=0;seed<25;seed++){
            auto map = maps::randomMap(seed,density,false);
            array<Result,MethodCount> results;
            for(int i=0;i<MethodCount;i++) results[i] = solve(map,i);
            const auto &reference = results[ReferenceMethod];
            if(!reference.path.empty()) count++;
            for(int i=0;i<MethodCount;i++){
                const auto &result = results[i];
                if(!checkRoute(map,result) || result.path.size()!=reference.path.size()){
                    throw runtime_error(string(methods[i]) + " mismatch at density="
                        + to_string(density) + " seed=" + to_string(seed));
                }
                csvRow(out,"random",map,i,result,-1,density,seed);
                if(!reference.path.empty()) totals[i] += int(result.visited.size());
            }
        }
        reachable += count;
        cout<<"Density "<<density<<"% reachable="<<count<<"/25\n";
    }
    cout<<"Random maps passed=100 reachable="<<reachable<<" unreachable="<<100 - reachable;
    cout<<"\nExpanded cells on reachable random maps";
    for(int i=0;i<MethodCount;i++) cout << ' ' << methods[i] << '=' << totals[i];
    cout<<'\n';
}
}

int main(int argc, char* argv[]){
    if(argc!=2){
        cerr<<"Usage: experiment.exe NEW_FILE.csv (run from project root)\n";
        return 2;
    }
    try{
        ostringstream csv;
        csv<<"scenario,density_percent,seed,start_row,start_col,goal_row,goal_col,"
            <<"method,steps,expanded,median_us\n";
        presets(csv);
        randomCases(csv);
        const string data = csv.str();
        FILE* file = fopen(argv[1],"wbx");
        if(!file) throw runtime_error("Choose a new file in an existing writable directory");
        bool complete = fwrite(data.data(),1,data.size(),file) == data.size();
        if(fclose(file)!=0 || !complete) throw runtime_error("Incomplete CSV write");
    }catch(const exception &error){
        cerr<<error.what()<<'\n';
        return 1;
    }
}
