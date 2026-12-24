#include "history.h"
#include "maps.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <utility>
using namespace std;

namespace hist{
namespace {

constexpr int cells = maps::Rows * maps::Cols;
constexpr int methodCount = 4;
const char* methodNames[methodCount] = {
    "A* 仅看总步数","A* 已走少优先","A* 已走多优先","BFS"
};

//记录校验
bool validTime(const string &text){
    if(text.size()!=19) return false;
    const string pattern = "0000-00-00 00:00:00";
    for(size_t i=0;i<pattern.size();i++){
        if(pattern[i]=='0'){
            if(text[i]<'0' || text[i]>'9') return false;
        }else if(text[i]!=pattern[i]){
            return false;
        }
    }
    int year = stoi(text.substr(0,4));
    int month = stoi(text.substr(5,2));
    int day = stoi(text.substr(8,2));
    if(year==0 || month<1 || month>12) return false;
    const int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    if(day<1 || day>days[month] + (month==2 && leap)) return false;
    return stoi(text.substr(11,2)) < 24 &&
           stoi(text.substr(14,2)) < 60 &&
           stoi(text.substr(17,2)) < 60;
}

bool validRecord(const Record &r){
    if(!validTime(r.time) || r.method<0 || r.method>=methodCount) return false;
    if(!std::isfinite(r.micros) || r.micros<0) return false;
    if(r.steps<-1 || r.steps>=cells || r.expanded<1 || r.expanded>cells) return false;
    if(int(r.path.size())!=r.steps + 1 || r.expanded<r.steps + 1) return false;
    const maps::Map map{r.grid,r.campus,r.start,r.goal};
    if(!maps::valid(map)) return false;
    if(r.expanded>cells - maps::obstacleCount(map)) return false;

    if(!r.path.empty()){
        if(!(r.path.front()==r.start) || !(r.path.back()==r.goal)) return false;
        Grid occupied = r.grid;
        Point last = r.start;
        for(Point p : r.path){
            if(!maps::inside(p) || occupied[p.row][p.col]) return false;
            if(!(p==r.start) && abs(p.row-last.row) + abs(p.col-last.col)!=1)
                return false;
            occupied[p.row][p.col] = 1;
            last = p;
        }
    }

    const Result reference = bfs(r.grid,r.start,r.goal);
    if(reference.path.size()!=r.path.size()) return false;
    if(r.steps<=0 || r.method==3)
        return r.expanded == int(reference.visited.size());
    return true;
}

//记录读写
void writeRecord(ostream &out, const Record &r){
    out<<"WHU1 "<<r.time<<' '<<r.method<<' '<<r.campus<<' '
        <<r.start.row<<' '<<r.start.col<<' '
        <<r.goal.row<<' '<<r.goal.col<<' '
        <<r.steps<<' '<<r.expanded<<' '<<r.micros<<' ';
    for(const auto &row : r.grid)
        for(int v : row) out << v;
    for(Point p : r.path) out << ' ' << p.row * maps::Cols + p.col;
    out<<'\n';
}

bool parseRecord(const string &line, Record &r){
    istringstream in(line);
    in.imbue(locale::classic());
    string version,date,clock,grid;
    int campus = 0;
    if(!(in >> version >> date >> clock >> r.method >> campus
          >>r.start.row>>r.start.col>>r.goal.row>>r.goal.col
          >>r.steps>>r.expanded>>r.micros>>grid)) return false;
    if(version!="WHU1" || (campus!=0 && campus!=1)) return false;
    if(grid.size()!=cells || r.steps<-1 || r.steps>=cells) return false;
    r.time = date + ' ' + clock;
    r.campus = campus == 1;
    r.grid.assign(maps::Rows,vector<int>(maps::Cols));
    for(int i=0;i<cells;i++){
        if(grid[i]!='0' && grid[i]!='1') return false;
        r.grid[i / maps::Cols][i % maps::Cols] = grid[i] - '0';
    }
    for(int i=0;i<=r.steps;i++){
        int pos = 0;
        if(!(in >> pos) || pos<0 || pos>=cells) return false;
        r.path.push_back({pos / maps::Cols,pos % maps::Cols});
    }
    in>>ws;
    return in.eof() && validRecord(r);
}

bool checkTail(const string &file,bool& needsNewline){
    needsNewline = false;
    error_code error;
    if(!filesystem::exists(file,error)) return !error;
    ifstream in(file,ios::binary | ios::ate);
    if(!in) return false;
    if(in.tellg()==0) return true;
    in.seekg(-1,ios::end);
    char last = 0;
    if(!in.get(last)) return false;
    needsNewline = last != '\n';
    return true;
}

}

string now(){
    time_t current = time(nullptr);
    const tm* local = localtime(&current);
    char text[20]{};
    if(!local || !strftime(text,sizeof(text),"%Y-%m-%d %H:%M:%S",local))
        return {};
    return text;
}

//保存历史
bool append(const string &file, const vector<Record> &batch){
    if(batch.empty()) return true;
    if(!all_of(batch.begin(),batch.end(),validRecord)) return false;
    bool needsNewline = false;
    if(!checkTail(file,needsNewline)) return false;
    ofstream out(file,ios::binary | ios::app);
    if(!out) return false;
    out.imbue(locale::classic());
    out<<setprecision(numeric_limits<double>::max_digits10);
    if(needsNewline) out << '\n';
    for(const auto &r : batch) writeRecord(out,r);
    out.close();
    return bool(out);
}

//读取历史
vector<Record> load(const string &file, int &skipped){
    skipped = 0;
    vector<Record> records;
    ifstream in(file,ios::binary);
    if(!in){
        error_code error;
        if(filesystem::exists(file,error) || error) skipped = -1;
        return {};
    }
    char line[2048];
    while (in.getline(line,sizeof(line)) || !in.eof()){
        if(in.bad()) break;
        if(in.fail()){
            skipped++;
            in.clear();
            in.ignore((numeric_limits<streamsize>::max)(),'\n');
            continue;
        }
        const auto bytes = in.gcount() - (in.eof() ? 0 : 1);
        Record r;
        if(parseRecord(string(line,size_t(bytes)),r)){
            records.push_back(std::move(r));
        }else{
            skipped++;
        }
    }
    if(in.bad()) skipped = -1;
    reverse(records.begin(),records.end());
    return records;
}

//筛选与统计
vector<Record> query(const vector<Record> &records, Filter filter){
    vector<Record> matches;
    for(const auto &r : records){
        if(filter.method!=-1 && filter.method!=r.method) continue;
        if(filter.reachable!=-1 && filter.reachable!=int(r.steps>=0)) continue;
        if(filter.campus!=-1 && filter.campus!=int(r.campus)) continue;
        matches.push_back(r);
    }
    return matches;
}

Stats summarize(const vector<Record> &records){
    Stats stats;
    for(const auto &r : records){
        stats.total++;
        if(r.steps>=0){
            stats.success++;
            stats.avgSteps += r.steps;
        }
        stats.avgExpanded += r.expanded;
        stats.avgMicros += (r.micros - stats.avgMicros) / stats.total;
    }
    if(stats.success) stats.avgSteps /= stats.success;
    if(stats.total) stats.avgExpanded /= stats.total;
    return stats;
}

//导出CSV
bool exportCsv(const string &file, const vector<Record> &records){
    if(!all_of(records.begin(),records.end(),validRecord)) return false;
    ofstream out(file,ios::binary);
    if(!out) return false;
    out.imbue(locale::classic());
    out<<"\xEF\xBB\xBF";
    out<<"时间,策略,地图,起点行,起点列,终点行,终点列,结果,步数,搜索格数,耗时（微秒）,路径\r\n";
    out<<fixed<<setprecision(3);
    for(const auto &r : records){
        out<<r.time<<','<<methodNames[r.method]<<','<<(r.campus ? "校园" : "非校园")
            <<','<<r.start.row<<','<<r.start.col<<','<<r.goal.row<<','<<r.goal.col
            <<','<<(r.steps >= 0 ? "可达" : "不可达")<<',';
        if(r.steps>=0) out << r.steps;
        out<<','<<r.expanded<<','<<r.micros<<",\"";
        for(size_t i=0;i<r.path.size();i++){
            if(i) out << " -> ";
            out<<'('<<r.path[i].row<<','<<r.path[i].col<<')';
        }
        out<<"\"\r\n";
    }
    out.close();
    return bool(out);
}

}
