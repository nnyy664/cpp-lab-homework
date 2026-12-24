#include "history.h"
#include "maps.h"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>

using namespace std;
namespace fs = filesystem;

//测试数据
static hist::Record example(const maps::Map &map, int method, double micros){
    Result r = method == 3 ? bfs(map.grid,map.start,map.goal)
                           : astar(map.grid,map.start,map.goal);
    return {hist::now(),method,map.campus,map.start,map.goal,map.grid,
            int(r.path.size()) - 1,int(r.visited.size()),micros,r.path};
}

//历史记录测试
int main(){
    const auto id = chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("whu-hist-" + to_string(id));
    if(!fs::create_directory(dir)) return 1;
    const string file = (dir / "history.txt").string();
    const string csv = (dir / "tasks.csv").string();
    int bad = 42;
    assert(hist::load(file,bad).empty() && bad == 0);
    auto empty = hist::summarize({});
    assert(!empty.total && !empty.success && empty.avgSteps == 0 && empty.avgMicros == 0);
    assert(hist::append(file,{}));
    assert(!hist::append((dir / "missing" / "history.txt").string(),
                         {example(maps::initial(false),0,1)}));
    cout<<"PASS empty and missing files\n";

    auto normal = example(maps::initial(true),0,2.5);
    auto map = maps::initial(false);
    map.grid[0][1] = map.grid[1][0] = 1;
    auto blocked = example(map,3,4.25);
    map.goal = map.start;
    auto same = example(map,3,8.25);
    same.time = "2024-02-29 23:59:59";
    assert(hist::append(file,{normal,blocked}));
    assert(hist::append(file,{same}));
    auto rows = hist::load(file,bad);
    assert(rows.size() == 3 && bad == 0);
    assert(rows[0].time == same.time && rows[0].steps == 0 && rows[0].path.size() == 1);
    assert(rows[1].steps == -1 && rows[1].path.empty() && rows[1].micros == 4.25);
    assert(rows[2].grid == normal.grid && rows[2].path == normal.path && rows[2].steps == 23);
    cout<<"PASS full records and newest write first\n";

    auto stats = hist::summarize(rows);
    assert(stats.total == 3 && stats.success == 2 && stats.avgSteps == 11.5);
    assert(stats.avgMicros == 5.0 && stats.avgExpanded == (normal.expanded + 2) / 3.0);
    assert(hist::query(rows,{}).size() == 3);
    assert(hist::query(rows,{3,-1,0}).size() == 2);
    assert(hist::query(rows,{3,1,1}).empty());
    auto filtered = hist::query(rows,{3,0,0});
    assert(filtered.size() == 1 && filtered[0].steps == -1);
    assert(hist::summarize(filtered).avgSteps == 0);
    cout<<"PASS filters and denominators\n";

    auto originalSize = fs::file_size(file);
    auto reject = [&](hist::Record r){
        assert(!hist::append(file,{normal,r}));
        assert(fs::file_size(file) == originalSize);
    };
    auto invalid = same;
    invalid.time = "2025-02-29 23:59:59";
    reject(invalid);
    invalid = normal;
    invalid.method = 4;
    reject(invalid);
    invalid = normal;
    invalid.micros = numeric_limits<double>::infinity();
    reject(invalid);
    invalid = normal;
    invalid.grid[7].pop_back();
    reject(invalid);
    invalid = normal;
    invalid.grid[1][1] = 0;
    reject(invalid);
    invalid = normal;
    invalid.path[1] = {14,0};
    reject(invalid);
    invalid = normal;
    invalid.path[2] = normal.start;
    reject(invalid);
    invalid = blocked;
    invalid.grid[0][1] = 0;
    reject(invalid);
    cout<<"PASS invalid batches do not change existing data\n";

    {
        ofstream out(file,ios::binary | ios::app);
        out<<"WHU1 corrupt\n"<<string(9000,'x')<<"\nWHU1 unfinished";
    }
    assert(hist::append(file,{normal}));
    rows = hist::load(file,bad);
    assert(bad == 3 && rows.size() == 4 && rows.front().path == normal.path);
    fs::resize_file(file,fs::file_size(file) - 1);
    rows = hist::load(file,bad);
    assert(bad == 3 && rows.size() == 4);
    cout<<"PASS corrupt lines and recovery after interrupted write\n";

    assert(hist::exportCsv(csv,rows));
    ifstream in(csv,ios::binary);
    string bytes((istreambuf_iterator<char>(in)),{});
    in.close();
    assert(bytes.find("\xEF\xBB\xBF") == 0);
    assert(bytes.find("不可达,,1,4.250,\"\"") != string::npos);
    assert(bytes.find("\"(3,2) -> ") != string::npos);
    assert(!hist::exportCsv(csv,{invalid}));
    assert(fs::file_size(csv) == bytes.size());
    cout<<"PASS CSV export\n";
    fs::remove(csv);
    fs::remove(file);
    fs::remove(dir);
}
