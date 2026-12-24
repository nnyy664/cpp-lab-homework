#include "workspace.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace std;

namespace fs = filesystem;
using C = Command;

void check(bool passed, const char* detail){
    if(!passed) throw runtime_error(detail);
}

void compare(Workspace &w, int length){
    w.command(C::Compare);
    check(w.planner.compared,"comparison failed");
    for(const auto &trial : w.planner.trials){
        check(trial.length() == length,"unexpected distance");
        check(checkRoute(w.planner.map,trial.result),"illegal path or expansion");
    }
}

//寻路测试
void planning(Workspace &w){
    auto &p = w.planner;
    w.command(C::Finish);
    check(!p.playing() && !p.current().result.ready,"empty playback");
    compare(w,23);
    const int speeds[] = {2,4,8,1};
    for(int method=0;method<MethodCount;method++){
        w.command(C::ChooseMethod,method);
        check(p.selected == method && p.playing() && p.frame == 0,"select replay");
        w.command(C::Pause);
        p.tick();
        check(p.paused && p.frame == 0,"paused tick");
        w.command(C::NextStep);
        check(p.frame == 1 && p.paused,"single step");
        w.command(C::PrevStep);
        w.command(C::PrevStep);
        check(p.frame == 0,"first frame boundary");
        w.command(C::Pause);
        w.command(C::Speed);
        p.tick();
        check(p.frame == speeds[method],"2x, 4x, 8x, 1x");
        w.command(C::Finish);
        check(p.frame == p.lastFrame() && !p.playing(),"last frame");
        w.command(C::Finish);
        check(p.frame == 0 && p.playing(),"restart replay");
    }
    w.beginStroke({1,1},true);
    w.endStroke();
    check(!w.canUndo() && p.compared,"fixed building");
    w.beginStroke({12,14},false);
    w.endStroke();
    check(w.canUndo() && !p.current().result.ready,"invalidate results");
    compare(w,25);
    w.command(C::Undo);
    check(!p.map.grid[12][14] && w.canRedo(),"undo roadblock");
    w.command(C::Redo);
    check(p.map.grid[12][14] && !p.compared,"redo roadblock");
    cout<<"PASS comparison, playback, editing and replanning\n";
}

//历史记录测试
void archive(Workspace &w){
    w.command(C::PageLibrary);
    w.command(C::Example,3);
    w.command(C::ChooseMethod,ReferenceMethod);
    w.command(C::Plan);
    check(w.planner.current().result.ready && w.planner.current().length() == -1,
          "unreachable plan");
    ofstream("user/history.txt",ios::app) << "broken\n";
    w.command(C::PageArchive);
    check(w.damaged == 1 && w.stats.total == 9 && w.stats.success == 8,"archive totals");
    check(w.stats.avgSteps == 24 && w.pages() == 2,"archive average and pages");
    w.command(C::NextPage);
    w.command(C::NextPage);
    check(w.pageNo == 1,"last page boundary");
    w.command(C::FilterMethod);
    check(w.matches.size() == 2 && w.pageNo == 0,"method filter");
    w.command(C::FilterStatus);
    check(w.matches.empty(),"filter intersection");
    w.command(C::ResetFilter);
    w.command(C::FilterMap);
    check(w.matches.size() == 1 && w.stats.success == 0,"map filter");
    w.command(C::Export);
    w.command(C::Export);
    int exports = 0;
    for(const auto &item : fs::directory_iterator("user")){
        if(item.path().extension()!=".csv") continue;
        ifstream in(item.path());
        string text;
        int lines = 0;
        while (getline(in,text)) lines++;
        check(lines == 2,"CSV should only contain the filtered record");
        exports++;
    }
    check(exports == 2,"CSV export collision");
    w.command(C::ResetFilter);
    const auto saved = w.matches[1];
    w.command(C::Review,1);
    check(w.page == Page::Navigation && w.planner.map.grid == saved.grid,"restore map");
    check(w.planner.current().result.path == saved.path && w.planner.selected == saved.method,
          "restore route");
    check(w.planner.current().micros == saved.micros,"restore timing");
    Workspace reopened;
    reopened.command(C::PageArchive);
    check(reopened.matches.size() == 9,"review must not duplicate records");
    cout<<"PASS history, paging, filters, CSV and replay\n";
}

//场景测试
void library(){
    Workspace w;
    w.command(C::PageLibrary);
    for(int i=0;i<int(w.slots.size());i++){
        w.command(C::Save,i);
        check(w.slots[i].readable && w.slots[i].map.campus,"save each slot");
    }
    w.command(C::SetEmpty);
    w.command(C::PageLibrary);
    w.command(C::Save,0);
    check(w.replaceSlot == 0 && w.slots[0].map.campus,"confirm overwrite");
    w.command(C::SeedUp);
    check(w.replaceSlot == -1,"cancel overwrite");
    w.command(C::Save,0);
    w.command(C::Save,0);
    check(!w.slots[0].map.campus && w.slots[1].map.campus,"slot isolation");
    ofstream("user/map3.txt") << "invalid\n";
    w.command(C::Load,2);
    check(!w.slots[2].readable && !w.planner.map.campus,"corrupt slot");
    w.command(C::Load,1);
    check(w.page == Page::Navigation && w.planner.map.campus,"load slot");
    const int lengths[] = {32,15,44,-1,0};
    for(int i=0;i<5;i++){
        w.command(C::PageLibrary);
        w.command(C::Example,i);
        check(w.page == Page::Navigation,"load preset");
        compare(w,lengths[i]);
    }
    w.command(C::PageLibrary);
    w.command(C::Density,30);
    w.command(C::Generate);
    auto previous = w.planner.map;
    check(!solve(previous,ReferenceMethod).path.empty(),"random map reachability");
    w.command(C::PageLibrary);
    w.command(C::Generate);
    check(previous.grid == w.planner.map.grid,"fixed seed");
    w.command(C::PageLibrary);
    w.command(C::Save,3);
    check(!fs::exists("user/map4.txt"),"out-of-range slot");
    w.command(C::Example,5);
    check(w.page == Page::Library && previous.grid == w.planner.map.grid,"out-of-range preset");
    cout<<"PASS slots, presets, seed and input boundaries\n";
}

int main(){
    const auto origin = fs::current_path();
    const auto id = chrono::steady_clock::now().time_since_epoch().count();
    const auto scratch = fs::temp_directory_path() / ("whu-workspace-" + to_string(id));
    if(!fs::create_directory(scratch)) return 1;
    int code = 0;
    try{
        fs::current_path(scratch);
        fs::create_directory("data");
        for(const auto &item : examples) fs::copy_file(origin / item.file,item.file);
        Workspace w;
        planning(w);
        archive(w);
        library();
    }catch(const exception &e){
        cerr<<"FAIL "<<e.what()<<'\n';
        code = 1;
    }
    fs::current_path(origin);
    fs::remove_all(scratch);
    return code;
}
