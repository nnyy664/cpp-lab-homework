#include "view.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
using namespace std;
namespace g = Gdiplus;

namespace {
constexpr int X = 40,Y = 150,D = 40;
constexpr int ink = 0x173e37,green = 0x12755c,white = 0xffffff;
constexpr int gray = 0x516f67,light = 0xe5f2ec,orange = 0xd96132;
constexpr int paper = 0xf2f5f1,edge = 0xdae7df;
g::Graphics* canvas = nullptr;

//绘图工具
g::Color col(int rgb){
    return g::Color(0xff000000u | rgb);
}

void rect(float x, float y, float width, float height, int color, float radius=0){
    g::SolidBrush brush(col(color));
    if(radius<=0){
        canvas->FillRectangle(&brush,x,y,width,height);
        return;
    }
    g::GraphicsPath path;
    float d = radius * 2;
    path.AddArc(x,y,d,d,180,90);
    path.AddArc(x+width-d,y,d,d,270,90);
    path.AddArc(x+width-d,y+height-d,d,d,0,90);
    path.AddArc(x,y+height-d,d,d,90,90);
    path.CloseFigure();
    canvas->FillPath(&brush,&path);
}

void dot(int x, int y, int radius, int color){
    g::SolidBrush brush(col(color));
    canvas->FillEllipse(&brush,x-radius,y-radius,2*radius,2*radius);
}

void line(int x, int y, int u, int v, int color, float width=1){
    g::Pen pen(col(color),width);
    canvas->DrawLine(&pen,x,y,u,v);
}

void label(const wstring &text, int x, int y, int w, int h, int size,
           int color=ink, bool bold=false, bool center=true){
    g::Font font(L"Microsoft YaHei",float(size),bold?g::FontStyleBold:g::FontStyleRegular,g::UnitPixel);
    g::SolidBrush brush(col(color));
    g::StringFormat style;
    style.SetAlignment(center ? g::StringAlignmentCenter : g::StringAlignmentNear);
    style.SetLineAlignment(g::StringAlignmentCenter);
    style.SetFormatFlags(g::StringFormatFlagsNoWrap);
    style.SetTrimming(g::StringTrimmingEllipsisCharacter);
    canvas->DrawString(text.c_str(),-1,&font,g::RectF(x,y,w,h),&style,&brush);
}

wstring coordinate(Point p){
    return L"(" + to_wstring(p.row) + L", " + to_wstring(p.col) + L")";
}

wstring endpoints(Point start, Point goal){
    return coordinate(start) + L"  →  " + coordinate(goal);
}

wstring decimal(double value){
    wostringstream stream;
    stream << fixed << setprecision(2) << value;
    return stream.str();
}

wstring displaySteps(int count){
    return count < 0 ? L"不可达" : to_wstring(count);
}

int px(Point p){
    return X + D*p.col + D/2;
}

int py(Point p){
    return Y + D*p.row + D/2;
}

void pin(Point p, int color, const wstring &name){
    int x = px(p),y = py(p);
    dot(x,y,19,white);
    dot(x,y,17,color);
    label(name,x-20,y-20,40,40,16,white,true);
}

//校园建筑与树木
void tree(int x, int y, bool pink){
    dot(x+2,y+3,9,0xb2cbb0);
    dot(x,y,9,pink?0xe992a1:0x55976b);
    dot(x-2,y-3,7,pink?0xffc3ce:0x88bc79);
    dot(x+3,y-4,3,pink?0xffe8ea:0xadd592);
}

void building(maps::Block b){
    int x=X+b.x*D,y=Y+b.y*D,w=b.w*D,h=b.h*D;
    rect(x,y,w,h,0xbfdbb7);
    for(int i=12;i<w-5;i+=24) tree(x+i,y+h-11,b.y==6);
    if(b.x==7 && b.y==10){
        rect(x+8,y+5,w-16,h-16,0xc98365,32);
        rect(x+15,y+12,w-30,h-30,0xf0b49a,25);
        rect(x+20,y+17,w-40,h-40,0x73ae74,20);
    }else{
        int a=y+(h-54)/2;
        rect(x+12,a+8,w-20,48,0x94b39d,4);
        rect(x+12,a+4,w-24,46,0xffedcc,3);
        for(int i=20;i<w-18;i+=15) rect(x+i,a+32,7,12,0x799993);
        rect(x+5,a,w-10,32,0x25584d,4);
        rect(x+9,a+1,w-18,14,0x548e73,3);
        for(int i=12;i<w-9;i+=7) line(x+i,a+16,x+i-3,a+29,0x3a725f,2);
        line(x+4,a+14,x+w-4,a+14,0x86ab89,3);
        if(b.h==3){
            rect(x+w/2-33,a-19,66,20,0xf4dfbe);
            rect(x+w/2-41,a-22,82,10,0x366854,4);
            rect(x+w/2-31,a-26,62,6,0x548e73,3);
        }
    }
    label(b.name,x+1,y+1,w,h,16,ink,true);
    label(b.name,x,y-1,w,h,16,white,true);
}

//地图
void drawMap(const maps::Map &m){
    for(int row=0;row<maps::Rows;row++){
        for(int c=0;c<maps::Cols;c++){
            int x = X+D*c,y = Y+D*row;
            bool water = m.campus && maps::lake(row,c);
            rect(x,y,D,D,water ? 0x99d5dd : 0xfdfbf1);
            if(water){
                if((row+c)%2==0) rect(x+7,y+8,23,3,0xc6e9e9,1);
                continue;
            }
            line(x,y,x+40,y,0xdedfd2);
            line(x,y,x,y+40,0xdedfd2);
            if(m.grid[row][c] && !maps::fixed(m.campus,{row,c})){
                rect(x+3,y+3,34,34,0x4c605d,6);
                for(int i=0;i<3;i++)
                    line(x+7+i*9,y+24,x+13+i*9,y+15,0xf9d28b,4);
            }
        }
    }
    if(!m.campus) return;
    for(auto b : maps::blocks) building(b);
    label(L"东  湖",660,Y+42,135,53,23,0x31798a,true);
    for(int c=0;c<20;c+=3)
        if(!m.grid[8][c]) tree(X+20+c*D,Y+354,true);
    for(int c=0;c<14;c++)
        if(!m.grid[0][c]) tree(X+19+c*D,Y+10,false);
}

//搜索过程和路径
void drawTrace(const Planner &planner){
    const Result &result = planner.current().result;
    int visited = int(result.visited.size());
    for(int i=0;i<min(planner.frame,visited);i++){
        Point p = result.visited[i];
        dot(px(p),py(p),6,0x77b9ac);
    }
    int n = planner.frame - visited;
    for(int i=1;i<n;i++){
        Point a = result.path[i-1];
        Point b = result.path[i];
        line(px(a),py(a),px(b),py(b),green,7);
        dot(px(b),py(b),4,green);
    }
    Point start = planner.map.start;
    Point goal = planner.map.goal;
    if(start==goal) pin(start,ink,L"同");
    else {
        pin(start,green,L"起");
        pin(goal,orange,L"终");
    }
    if(n>1 && n<int(result.path.size())) pin(result.path[n-1],ink,L"车");
}

void legend(){
    const wchar_t* keys[] = {L"起点",L"终点",L"路障",L"已搜索",L"路线"};
    int colors[] = {green,orange,0x4c605d,0x77b9ac,green};
    for(int i=0;i<5;i++){
        int x=50+i*92;
        if(i==4) line(x-8,738,x+10,738,green,5);
        else dot(x,738,7,colors[i]);
        label(keys[i],x+15,718,73,40,15,gray,false,false);
    }
}

void thumbnail(const maps::Map &map, int left, int top, int side){
    rect(left,top,maps::Cols*side,maps::Rows*side,0xe3f2e9);
    for(int row=0;row<maps::Rows;row++){
        for(int col=0;col<maps::Cols;col++){
            if(!map.grid[row][col]) continue;
            int color = map.campus && maps::lake(row,col) ? 0x78bcc9 : 0x678b79;
            rect(left+col*side,top+row*side,side,side,color);
        }
    }
    auto mark = [=](Point p, int color){
        dot(left+p.col*side+side/2,top+p.row*side+side/2,side,color);
    };
    mark(map.start,green);
    mark(map.goal,orange);
}
}

bool HitArea::contains(int px, int py) const{
    return px>=x && px<x+width && py>=y && py<y+height;
}

const HitArea* View::hit(int x, int y) const{
    for(const auto &button : buttons)
        if(button.contains(x,y)) return &button;
    return nullptr;
}

Point View::cellAt(int x, int y){
    if(x<X || y<Y || x>=X+maps::Cols*D || y>=Y+maps::Rows*D) return {-1,-1};
    return {(y-Y)/D,(x-X)/D};
}

//按钮
void View::button(int x, int y, int width, int height, Command cmd,
                  const wstring &text, bool on, int arg, int size){
    buttons.push_back({x,y,width,height,cmd,arg});
    rect(x,y,width,height,on ? green : light,8);
    label(text,x,y,width,height,size,on ? white : ink,true);
}

void View::header(Page page){
    rect(0,0,Width,84,white);
    rect(40,19,46,46,green,12);
    for(int i=0;i<3;i++) rect(50+10*i,39,6,15,white,2);
    line(48,36,63,28,white,3);
    line(63,28,78,36,white,3);
    label(L"珞珈配送",100,15,140,51,29,ink,true,false);
    label(L"武汉大学  /  机器人路径规划",248,18,332,46,17,gray,false,false);
    const wchar_t* titles[] = {L"路径规划",L"场景与存档",L"历史记录"};
    const Command actions[] = {Command::PageNav,Command::PageLibrary,Command::PageArchive};
    for(int i=0;i<3;i++){
        int x = 790+i*150;
        bool selected = i==int(page);
        buttons.push_back({x,10,143,70,actions[i],0});
        label(titles[i],x,16,143,48,19,selected?green:gray,selected);
        if(selected) rect(x+30,79,83,4,green,2);
    }
}

//寻路界面
void View::mapPanel(const Workspace &ui){
    const Planner &plan=ui.planner;
    const maps::Map &map=plan.map;
    label(ui.title,40,91,427,51,21,ink,true,false);
    button(492,100,98,36,Command::SetCampus,L"校园重置");
    button(600,100,83,36,Command::SetEmpty,L"空白图");
    button(693,100,68,36,Command::Undo,L"撤销");
    button(771,100,68,36,Command::Redo,L"重做");
    drawMap(map);
    drawTrace(plan);
    legend();
    label(L"20 × 14    /    四向移动    /    每步代价 1",490,718,350,40,16,gray);

    rect(864,102,376,649,white,15);
    label(L"地图编辑",885,115,131,34,20,ink,true,false);
    label(endpoints(map.start,map.goal),1013,115,210,34,16,gray);
    const wchar_t* tools[] = {L"起点",L"终点",L"路障",L"擦除"};
    for(int i=0;i<4;i++)
        button(884+i*86,163,78,41,Command::ChooseTool,tools[i],ui.tool==i,i);
    label(map.campus ? L"建筑、湖面和操场不可通行" : L"坐标从 0 开始，先行后列",882,213,360,30,15,gray,false,false);
    line(884,255,1220,255,edge);
    label(L"策略对比",884,265,150,38,20,ink,true,false);
    label(plan.compared ? L"点行回放" : L"点行选择",1116,265,112,38,15,green,true);
    label(L"同分时的选择",893,309,130,28,14,gray,false,false);
    label(L"步数",1010,309,60,28,14,gray,true);
    label(L"搜索格",1068,309,63,28,14,gray,true);
    label(L"耗时 / μs",1132,309,90,28,14,gray,true);
    size_t maximum=1;
    for(const Trial &run : plan.trials)
        maximum=max(maximum,run.result.visited.size());
    for(int i=0;i<MethodCount;i++){
        int y = 340+47*i;
        bool active=plan.selected==i;
        const Trial &t=plan.trials[i];
        bool show=t.result.ready;
        int text=active ? white : ink;
        buttons.push_back({883,y,338,42,Command::ChooseMethod,i});
        rect(883,y,338,42,active ? green : 0xf2f6f3,7);
        int dy=show && plan.compared ? 0 : 3;
        label(MethodNames[i],893,y+dy,128,35,16,text,true,false);
        label(show ? displaySteps(t.length()) : L"—",1010,y+dy,60,35,15,text,true);
        label(show ? to_wstring(t.result.visited.size()) : L"—",1068,y+dy,63,35,16,text,true);
        label(show ? decimal(t.micros) : L"—",1132,y+dy,90,35,15,text);
        if(plan.compared){
            rect(894,y+35,315,3,active?0x318873:edge);
            rect(894,y+35,315.f*t.result.visited.size()/maximum,3,active?0xffdea1:0x61a495);
        }
    }
    button(884,539,163,45,Command::Plan,L"开始寻路");
    button(1058,539,163,45,Command::Compare,L"对比算法",true);
    bool end=plan.frame==plan.lastFrame() && plan.frame>0;
    button(884,603,100,38,Command::Pause,end?L"重播":plan.paused?L"继续":L"暂停");
    button(994,603,109,38,Command::Speed,L"速度 ×"+to_wstring(plan.speed));
    button(1113,603,108,38,Command::Finish,end?L"重新播放":L"跳到结果");
    button(884,650,100,38,Command::PrevStep,L"上一步");
    button(994,650,109,38,Command::NextStep,L"下一步");
    button(1113,650,108,38,Command::Clear,L"清除路径");
    int count=int(plan.current().result.visited.size());
    wstring phase=L"就绪";
    if(count>0){
        phase = end ? L"回放完成" : plan.frame<count ? L"搜索中" : L"绘制路径";
        if(plan.paused) phase=L"已暂停";
        phase += L"    "+to_wstring(plan.frame)+L" / "+to_wstring(plan.lastFrame());
    }
    label(phase,884,698,337,33,15,gray);
    rect(884,733,337,3,edge);
    if(plan.lastFrame()) rect(884,733,337.f*plan.frame/plan.lastFrame(),3,green);
}

//场景与存档
void View::library(const Workspace &ui){
    label(L"场景与存档",40,97,380,48,25,ink,true,false);
    rect(40,160,550,576,white,16);
    label(L"验收场景",65,175,290,40,20,ink,true,false);
    label(L"从 data 文件夹读取",346,175,220,40,15,gray);
    for(int i=0;i<int(size(examples));i++){
        int y=227+i*97;
        rect(62,y,506,84,0xf4f7f4,10);
        label(L"0"+to_wstring(i+1),66,y,70,84,23,green,true);
        label(examples[i].name,145,y+9,270,33,18,ink,true,false);
        label(examples[i].hint,145,y+42,270,34,15,gray,false,false);
        button(452,y+21,95,42,Command::Example,L"打开",false,i);
    }

    rect(612,160,628,236,white,16);
    label(L"随机地图",637,174,175,37,20,ink,true,false);
    label(L"相同设置可重现同一张地图",960,174,264,37,15,gray);
    label(L"障碍占比",637,221,98,41,16,ink,true,false);
    for(int i=1;i<=4;i++)
        button(740+(i-1)*121,221,111,41,Command::Density,to_wstring(i*10)+L"%",ui.density==10*i,10*i);
    label(L"随机种子",637,273,100,39,16,ink,true,false);
    button(740,273,47,39,Command::SeedDown,L"−");
    label(to_wstring(ui.seed),791,273,92,39,18,ink,true);
    button(887,273,47,39,Command::SeedUp,L"+");
    button(982,273,231,39,Command::Reachable,ui.reachable?L"保证可达  ·  开":L"保证可达  ·  关",ui.reachable);
    label(L"起点 (0, 0)    终点 (13, 19)",637,331,344,42,16,gray,false,false);
    button(982,326,231,47,Command::Generate,L"生成并打开",true);

    rect(612,412,628,324,white,16);
    label(L"我的地图",637,425,175,38,20,ink,true,false);
    label(L"保存规划页的地图和起终点",950,425,277,38,15,gray);
    for(int i=0;i<int(ui.slots.size());i++){
        const Slot &slot=ui.slots[i];
        int y=471+i*85;
        line(636,y,1215,y,edge);
        if(slot.readable) thumbnail(slot.map,641,y+13,4);
        else label(L"0"+to_wstring(i+1),641,y,80,79,23,green,true);
        wstring detail = slot.exists ? L"无法读取" : L"空槽位";
        if(slot.readable) detail=endpoints(slot.map.start,slot.map.goal);
        wstring slotTitle=L"存档 "+to_wstring(i+1);
        if(slot.readable) slotTitle+=slot.map.campus ? L"  ·  校园" : L"  ·  网格";
        label(slotTitle,744,y+11,190,29,17,ink,true,false);
        label(detail,744,y+40,210,28,15,gray,false,false);
        bool confirm=ui.replaceSlot==i;
        button(980,y+20,121,41,Command::Save,confirm?L"确认覆盖":L"存入当前图",confirm,i);
        button(1111,y+20,102,41,Command::Load,L"载入",false,i);
    }
}

//历史记录
void View::archive(const Workspace &ui){
    label(L"历史记录",40,98,212,45,25,ink,true,false);
    auto &f=ui.filter;
    button(270,104,205,41,Command::FilterMethod,
           f.method<0?L"全部策略":MethodNames[f.method],f.method>=0);
    button(486,104,147,41,Command::FilterStatus,
           f.reachable<0?L"全部结果":f.reachable?L"可达":L"不可达",f.reachable>=0);
    button(644,104,146,41,Command::FilterMap,
           f.campus<0?L"全部地图":f.campus?L"校园地图":L"非校园地图",f.campus>=0);
    button(801,104,135,41,Command::ResetFilter,L"重置筛选");
    button(1048,104,191,41,Command::Export,L"导出筛选结果 CSV",true);
    const auto &stats=ui.stats;
    auto tile=[](int i, const wstring &name, const wstring &value){
        int x=40+i*243;
        rect(x,168,228,99,white,11);
        label(name,x+20,178,194,33,15,gray,false,false);
        label(value,x+20,208,194,49,25,green,true,false);
    };
    tile(0,L"当前记录数",to_wstring(stats.total));
    tile(1,L"可达次数",to_wstring(stats.success));
    tile(2,L"可达平均步数",stats.success?decimal(stats.avgSteps):L"—");
    tile(3,L"平均搜索格数",stats.total?decimal(stats.avgExpanded):L"—");
    tile(4,L"平均耗时 / μs",stats.total?decimal(stats.avgMicros):L"—");

    rect(40,287,1200,454,white,14);
    const int columns[]={53,256,413,515,762,878,998,1121,1230};
    const wchar_t* names[]={L"运行时间",L"策略",L"地图",L"起点与终点",L"步数",L"搜索格数",L"耗时 / μs",L"操作"};
    auto cell=[&](int col, int y, const wstring &text, int color=ink, bool bold=false){
        label(text,columns[col],y,columns[col+1]-columns[col],47,15,color,bold);
    };
    for(int i=0;i<8;i++) cell(i,290,names[i],gray,true);
    if(ui.matches.empty()){
        label(L"暂时没有符合条件的记录",90,445,1100,47,22,ink,true);
        label(L"可重置筛选，或到规划页运行一次算法。",90,493,1100,38,17,gray);
    }
    for(int row=0;row<Workspace::PageSize;row++){
        int index=ui.pageNo*Workspace::PageSize+row;
        if(index>=int(ui.matches.size())) break;
        const auto &r=ui.matches[index];
        int y=337+row*48;
        if(row%2==0) rect(52,y,1176,47,0xf5f8f5,5);
        cell(0,y,wstring(r.time.begin(),r.time.end()));
        cell(1,y,MethodNames[r.method],green,true);
        cell(2,y,r.campus?L"校园":L"网格");
        cell(3,y,endpoints(r.start,r.goal));
        cell(4,y,displaySteps(r.steps),r.steps<0?orange:ink,true);
        cell(5,y,to_wstring(r.expanded));
        cell(6,y,decimal(r.micros));
        button(1136,y+7,80,33,Command::Review,L"复看",false,index,15);
    }
    line(57,680,1220,680,edge);
    label(L"耗时为一次搜索的估算值，不含绘图和文件读写。",69,684,615,51,15,gray,false,false);
    button(887,691,91,36,Command::PrevPage,L"上一页");
    label(to_wstring(ui.pageNo+1)+L" / "+to_wstring(ui.pages()),983,689,132,40,16,gray,true);
    button(1121,691,96,36,Command::NextPage,L"下一页");
}

void View::render(g::Graphics &graphics, const Workspace &ui){
    canvas=&graphics;
    buttons.clear();
    canvas->SetSmoothingMode(g::SmoothingModeAntiAlias);
    canvas->SetTextRenderingHint(g::TextRenderingHintAntiAliasGridFit);
    canvas->Clear(col(paper));
    header(ui.page);
    switch(ui.page){
    case Page::Navigation: mapPanel(ui); break;
    case Page::Library: library(ui); break;
    case Page::Archive: archive(ui); break;
    }
    rect(0,760,Width,40,0xe3ede6);
    dot(47,780,4,green);
    label(ui.status,62,760,1168,40,16,ink,false,false);
    canvas=nullptr;
}
