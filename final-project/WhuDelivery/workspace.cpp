#include "workspace.h"
#include <algorithm>
#include <filesystem>
#include <utility>
using namespace std;

namespace {
const string logPath = "user/history.txt";

bool writableFolder(){
    error_code ec;
    filesystem::create_directories("user",ec);
    return !ec;
}

string mapPath(int slot){
    return "user/map" + to_string(slot+1) + ".txt";
}

bool existsFile(const string &name){
    error_code ec;
    return filesystem::exists(name,ec);
}

int cycle(int current, int count){
    return current + 1 == count ? -1 : current + 1;
}
}

//开始寻路
void Workspace::run(bool all){
    if(!planner.plan(all)){
        status = L"路线或步数校验失败，本次结果未写入历史。";
        return;
    }
    bool found = !planner.current().result.path.empty();
    if(all){
        status = found ? L"三种 A* 的步数均与 BFS 一致。点击结果行可以切换回放。"
                       : L"四种方法均无法到达终点。可检查起点或终点周围的路障。";
    }else{
        status = found ? L"规划完成。浅绿色圆点为已搜索格，深绿色线为最终路线。"
                       : L"没有找到路线。试着移除路障后重新寻路。";
    }
    if(!writableFolder() || !hist::append(logPath,planner.records())){
        status = L"结果可以查看，但历史记录写入失败。请检查目录权限或文件是否被占用。";
    }
}

//回放
void Workspace::playback(Command action, int value){
    if(action==Command::Speed){
        planner.speed = planner.speed == 8 ? 1 : planner.speed * 2;
        return;
    }
    if(action==Command::Clear){
        planner.clear();
        status = L"已清除本次路线，地图和历史记录保留。";
        return;
    }
    if(action==Command::ChooseMethod){
        planner.select(value);
        status = wstring(planner.current().result.ready ? L"回放 " : L"已选 ") + MethodNames[planner.selected];
        return;
    }
    if(!planner.current().result.ready){
        status = L"请先开始寻路或对比算法。";
        return;
    }
    if(action==Command::Finish){
        if(planner.frame==planner.lastFrame()) planner.rewind();
        else planner.finish();
    }else if(action==Command::Pause){
        if(planner.frame==planner.lastFrame()) planner.rewind();
        else planner.paused = !planner.paused;
    }else{
        planner.step(action == Command::NextStep ? 1 : -1);
    }
}

//切换页面
void Workspace::open(Page next){
    endStroke();
    replaceSlot = -1;
    page = next;
    if(next==Page::Library){
        refreshSlots();
        status = L"选场景或读档会替换当前地图，可在规划页撤销。保存前请核对槽位。";
    }else if(next==Page::Archive){
        archive = hist::load(logPath,damaged);
        updateFilter();
        status = L"按写入顺序倒排。每种算法单独记录，复看不会增加记录。";
        if(damaged>0) status = L"已跳过 " + to_wstring(damaged) + L" 条损坏记录。";
        if(damaged<0) status = L"历史文件读取异常，请检查 user/history.txt。";
    }else{
        status = L"左键使用当前工具，右键擦除。按空格暂停，方向键逐帧查看。";
    }
}

//撤销与重做
void Workspace::remember(){
    if(previous.size()>=Limit) previous.erase(previous.begin());
    previous.push_back({planner.map,title});
    future.clear();
}

void Workspace::applyMap(maps::Map map, const wstring &name){
    if(!maps::valid(map)){
        status = L"地图无效，保留当前地图。";
        return;
    }
    remember();
    planner.map = move(map);
    planner.clear();
    title = name;
    open(Page::Navigation);
    status = L"已加载 " + title + L"，请开始寻路或对比算法。";
}

bool Workspace::canUndo() const{
    return !previous.empty();
}

bool Workspace::canRedo() const{
    return !future.empty();
}

void Workspace::undo(bool forward){
    auto &source = forward ? future : previous;
    auto &destination = forward ? previous : future;
    if(source.empty()){
        status = forward ? L"没有可重做的操作。" : L"没有可撤销的操作。";
        return;
    }
    destination.push_back({planner.map,title});
    planner.map = move(source.back().map);
    title = move(source.back().title);
    source.pop_back();
    planner.clear();
    status = forward ? L"已重做，请重新规划。" : L"已撤销，请重新规划。";
}

//编辑格子
void Workspace::changeCell(Point p){
    if(!maps::edit(planner.map,p,strokeTool)){
        if(maps::fixed(planner.map.campus,p)) status = L"建筑、操场和湖面不能通行。";
        else if(strokeTool<2 && planner.map.grid[p.row][p.col]) status = L"请先移除这里的路障。";
        else if(strokeTool==2 && (p==planner.map.start || p==planner.map.goal))
            status = L"起点和终点不能放置路障。";
        return;
    }
    planner.clear();
    status = L"地图已改变。请重新规划，或按 Ctrl+Z 撤销。";
}

void Workspace::beginStroke(Point p, bool erase){
    if(page!=Page::Navigation || !maps::inside(p)) return;
    endStroke();
    before = Snapshot{planner.map,title};
    dragging = true;
    strokeTool = erase ? 3 : tool;
    last = p;
    changeCell(p);
}

void Workspace::extendStroke(Point p){
    if(!dragging || !maps::inside(p) || p==last) return;
    int x = last.col,y = last.row;
    int dx = abs(p.col - x),dy = -abs(p.row - y);
    int sx = (x < p.col ? 1 : -1);
    int sy = (y < p.row ? 1 : -1);
    int error = dx + dy;
    while (x!=p.col || y!=p.row){
        int twice = 2 * error;
        if(twice>=dy){
            error += dy;
            x += sx;
        }
        if(twice<=dx){
            error += dx;
            y += sy;
        }
        changeCell({y,x});
    }
    last = p;
}

void Workspace::endStroke(){
    dragging = false;
    if(!before) return;
    const auto &m = before->map;
    if(m.grid!=planner.map.grid || !(m.start==planner.map.start) || !(m.goal==planner.map.goal)){
        if(previous.size()>=Limit) previous.erase(previous.begin());
        previous.push_back(move(*before));
        future.clear();
    }
    before.reset();
}

//地图存档
void Workspace::refreshSlots(){
    for(int i=0;i<int(slots.size());i++){
        slots[i].exists = existsFile(mapPath(i));
        slots[i].readable = maps::load(mapPath(i),slots[i].map);
    }
}

void Workspace::saveSlot(int index){
    string path = mapPath(index);
    if(existsFile(path) && replaceSlot!=index){
        replaceSlot = index;
        status = L"此槽位已有地图。再次点击确认覆盖，点击其他操作取消。";
        return;
    }
    replaceSlot = -1;
    bool ok = writableFolder() && maps::save(path,planner.map);
    status = ok ? L"当前地图已保存至存档 " + to_wstring(index + 1) + L"。"
                : L"写入失败，请确认 user 目录可写。";
    refreshSlots();
}

void Workspace::loadSlot(int index){
    maps::Map loaded;
    if(!maps::load(mapPath(index),loaded)){
        status = L"此槽位为空或文件损坏，原地图保留。";
        refreshSlots();
        return;
    }
    applyMap(move(loaded),L"存档 " + to_wstring(index + 1));
}

//场景选择
void Workspace::scene(Command action, int index){
    if(action==Command::Example && (index<0 || index>=int(size(examples)))) return;
    if((action==Command::Load || action==Command::Save) &&
        (index < 0 || index >= int(slots.size()))) return;
    if(action==Command::Density && (index<10 || index>40 || index%10!=0)) return;
    switch(action){
    case Command::SetCampus:
        applyMap(maps::initial(true),L"珞珈山校区 · 示意图");
        break;
    case Command::SetEmpty:
        applyMap(maps::initial(false),L"空白地图");
        break;
    case Command::Example: {
        maps::Map loaded;
        if(maps::load(examples[index].file,loaded))
            applyMap(move(loaded),examples[index].name);
        else status = L"未找到预设或文件无效，请检查 data 目录。";
        break;
    }
    case Command::Save: saveSlot(index); break;
    case Command::Load: loadSlot(index); break;
    case Command::SeedDown: seed = seed == 1 ? 9999 : seed - 1; break;
    case Command::SeedUp: seed = seed == 9999 ? 1 : seed + 1; break;
    case Command::Density: density = index; break;
    case Command::Reachable: reachable = !reachable; break;
    case Command::Generate:
        applyMap(maps::randomMap(seed,density,reachable),
                 L"随机地图 · " + to_wstring(density) + L"% · 种子 " + to_wstring(seed));
        break;
    default: break;
    }
}

//历史记录
int Workspace::pages() const{
    return max(1, (int(matches.size()) + PageSize - 1) / PageSize);
}

void Workspace::updateFilter(){
    matches = hist::query(archive,filter);
    stats = hist::summarize(matches);
    pageNo = 0;
}

void Workspace::exportResults(){
    if(matches.empty()){
        status = L"当前条件下没有可导出的记录。";
        return;
    }
    if(!writableFolder()){
        status = L"请检查 user 目录写入权限。";
        return;
    }
    string name = hist::now();
    name.erase(remove_if(name.begin(),name.end(), [](char c){ return c<'0' || c>'9'; }),name.end());
    string file = "user/results-" + name + ".csv";
    for(int i=1;existsFile(file);i++)
        file = "user/results-" + name + "-" + to_string(i) + ".csv";
    status = hist::exportCsv(file,matches) ? L"已导出至 " + wstring(file.begin(),file.end())
                                           : L"导出失败，请检查目录和磁盘空间。";
}

void Workspace::review(size_t index){
    if(index>=matches.size()) return;
    const auto &r = matches[index];
    remember();
    bool restored = planner.restore(r);
    if(!restored){
        planner.map = {r.grid,r.campus,r.start,r.goal};
        planner.clear();
    }
    title = L"历史任务 · " + wstring(r.time.begin(),r.time.end());
    open(Page::Navigation);
    status = restored ? L"基于原地图重新计算并核对路线，耗时取自原记录。"
                      : L"重算结果与原记录不同，仅恢复地图，请重新规划。";
}

void Workspace::historyAction(Command action, int index){
    switch(action){
    case Command::FilterMap: filter.campus = cycle(filter.campus,2); break;
    case Command::FilterStatus: filter.reachable = cycle(filter.reachable,2); break;
    case Command::FilterMethod: filter.method = cycle(filter.method,MethodCount); break;
    case Command::ResetFilter: filter = {}; break;
    case Command::Export: exportResults(); return;
    case Command::Review: review(index); return;
    case Command::PrevPage: pageNo = max(0,pageNo - 1); return;
    case Command::NextPage: pageNo = min(pageNo + 1,pages() - 1); return;
    default: return;
    }
    updateFilter();
    status = L"已更新筛选。点击同一按钮可循环切换选项。";
}

//操作处理
void Workspace::command(Command action, int value){
    endStroke();
    if(action!=Command::Save) replaceSlot = -1;
    switch(action){
    case Command::PageNav: open(Page::Navigation); break;
    case Command::PageLibrary: open(Page::Library); break;
    case Command::PageArchive: open(Page::Archive); break;
    case Command::SetCampus:
    case Command::SetEmpty: scene(action,value); break;
    default:
        if(page==Page::Library) scene(action,value);
        else if(page==Page::Archive) historyAction(action,value);
        else if(action==Command::ChooseTool){
            tool = value;
            status = L"左键使用当前工具，右键擦除路障。建筑和湖面不可编辑。";
        }else if(action==Command::Plan || action==Command::Compare){
            run(action == Command::Compare);
        }else if(action==Command::Undo || action==Command::Redo){
            undo(action == Command::Redo);
        }else{
            playback(action,value);
        }
    }
}
