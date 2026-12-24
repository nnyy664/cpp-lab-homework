#pragma once
#include "planner.h"
#include <string>
#include <optional>

enum class Page{ Navigation, Library, Archive };
enum class Command{
    PageNav,PageLibrary,PageArchive,ChooseTool,ChooseMethod,Plan,Compare,
    Pause,Speed,Finish,Clear,Undo,Redo,PrevStep,NextStep,SetCampus,
    SetEmpty,Example,Save,Load,SeedDown,SeedUp,Density,Reachable,
    Generate,FilterMethod,FilterStatus,FilterMap,ResetFilter,Export,
    PrevPage,NextPage,Review
};

struct Example{
    const char* file;
    const wchar_t* name;
    const wchar_t* hint;
};

inline constexpr Example examples[] = {
    {"data/empty.txt",L"空白地图",L"从左上角到右下角"},
    {"data/detour.txt",L"障碍绕行",L"绕过隔墙到达目标"},
    {"data/corridor.txt",L"狭长通道",L"沿单格通道转弯"},
    {"data/blocked.txt",L"终点不可达",L"观察队列耗尽后的结果"},
    {"data/same.txt",L"起终点重合",L"检查零步路径"}
};

struct Slot{
    bool exists = false;
    bool readable = false;
    maps::Map map;
};

struct Snapshot{
    maps::Map map;
    std::wstring title;
};

class Workspace{
public:
    static constexpr int PageSize = 7;
    Planner planner;
    Page page = Page::Navigation;
    int tool = 2;
    int density = 20;
    unsigned seed = 2026;
    bool reachable = true;
    bool dragging = false;
    int replaceSlot = -1;
    int pageNo = 0;
    int damaged = 0;
    std::wstring title = L"珞珈山校区 · 示意图";
    std::wstring status = L"点击地图编辑，右键擦除路障。选择「对比算法」同时运行四种方法。";
    std::array<Slot,3> slots{};
    hist::Filter filter;
    hist::Stats stats;
    std::vector<hist::Record> matches;

    void command(Command action, int value = 0);
    void beginStroke(Point p, bool erase);
    void extendStroke(Point p);
    void endStroke();
    void open(Page next);
    bool canUndo() const;
    bool canRedo() const;
    int pages() const;

private:
    static constexpr int Limit = 40;
    std::vector<Snapshot> previous,future;
    std::vector<hist::Record> archive;
    std::optional<Snapshot> before;
    int strokeTool = 2;
    Point last{-1,-1};

    void run(bool all);
    void playback(Command action, int value);
    void applyMap(maps::Map map, const std::wstring &name);
    void undo(bool forward);
    void remember();
    void changeCell(Point p);
    void refreshSlots();
    void saveSlot(int index);
    void loadSlot(int index);
    void scene(Command action, int index);
    void updateFilter();
    void historyAction(Command action, int index);
    void exportResults();
    void review(std::size_t index);
};
