#include "view.h"
#include <filesystem>
#include <algorithm>
#include <windowsx.h>
using namespace std;

namespace {
Workspace ui;
View view;
constexpr UINT_PTR AnimationTimer = 1;

POINT pointerPosition(HWND window, LPARAM position){
    RECT client{};
    GetClientRect(window,&client);
    int width = max(1L,client.right);
    int height = max(1L,client.bottom);
    return {GET_X_LPARAM(position) * Width / width,
            GET_Y_LPARAM(position) * Height / height};
}

//窗口绘制
void draw(HWND window){
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window,&paint);
    RECT client{};
    GetClientRect(window,&client);
    if(client.right>0 && client.bottom>0){
        Gdiplus::Bitmap buffer(Width,Height);
        {
            Gdiplus::Graphics offscreen(&buffer);
            view.render(offscreen,ui);
        }
        Gdiplus::Graphics screen(dc);
        screen.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
        screen.DrawImage(&buffer,0,0,int(client.right),int(client.bottom));
    }
    EndPaint(window,&paint);
}

void dispatch(HWND window, Command action, int index=0){
    ui.command(action,index);
    InvalidateRect(window,nullptr,FALSE);
    UpdateWindow(window);
}

//鼠标操作
void press(HWND window,POINT at, bool right){
    if(!right){
        const auto* hit = view.hit(at.x,at.y);
        if(hit){
            dispatch(window,hit->command,hit->argument);
            return;
        }
    }
    Point p = View::cellAt(at.x,at.y);
    if(ui.page!=Page::Navigation || !maps::inside(p)) return;
    SetCapture(window);
    ui.beginStroke(p,right);
    InvalidateRect(window,nullptr,FALSE);
}

//快捷键
void shortcut(HWND window, WPARAM key){
    if(ui.dragging) return;
    if(key==VK_ESCAPE || key==VK_F1){
        dispatch(window,Command::PageNav);
        return;
    }
    if(key==VK_F2){
        dispatch(window,Command::PageLibrary);
        return;
    }
    if(key==VK_F3){
        dispatch(window,Command::PageArchive);
        return;
    }
    if(ui.page==Page::Archive){
        if(key==VK_LEFT) dispatch(window,Command::PrevPage);
        if(key==VK_RIGHT) dispatch(window,Command::NextPage);
        return;
    }
    if(ui.page!=Page::Navigation) return;
    if(GetKeyState(VK_CONTROL) & 0x8000){
        if(key=='Z') dispatch(window,Command::Undo);
        if(key=='Y') dispatch(window,Command::Redo);
        return;
    }
    if(key>='1' && key<='4'){
        dispatch(window,Command::ChooseMethod,int(key - '1'));
        return;
    }
    switch(key){
    case VK_RETURN: dispatch(window,Command::Plan); break;
    case 'C': dispatch(window,Command::Compare); break;
    case VK_SPACE: dispatch(window,Command::Pause); break;
    case VK_LEFT: dispatch(window,Command::PrevStep); break;
    case VK_RIGHT: dispatch(window,Command::NextStep); break;
    case VK_END: dispatch(window,Command::Finish); break;
    case 'V': dispatch(window,Command::Speed); break;
    }
}

//窗口消息
LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM w, LPARAM l){
    switch(message){
    case WM_PAINT:
        draw(window);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_TIMER:
        if(w==AnimationTimer && ui.page==Page::Navigation && ui.planner.playing()){
            ui.planner.tick();
            InvalidateRect(window,nullptr,FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if((l & (1L<<30)) && w!=VK_LEFT && w!=VK_RIGHT) return 0;
        shortcut(window,w);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        press(window,pointerPosition(window,l),message == WM_RBUTTONDOWN);
        return 0;
    case WM_MOUSEMOVE:
        if(ui.dragging){
            POINT at = pointerPosition(window,l);
            ui.extendStroke(View::cellAt(at.x,at.y));
            InvalidateRect(window,nullptr,FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        if(ui.dragging){
            POINT at = pointerPosition(window,l);
            ui.extendStroke(View::cellAt(at.x,at.y));
            ui.endStroke();
            InvalidateRect(window,nullptr,FALSE);
        }
        if(GetCapture()==window) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        ui.endStroke();
        return 0;
    case WM_DESTROY:
        KillTimer(window,AnimationTimer);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window,message,w,l);
}

int showWindow(HINSTANCE instance, int show){
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    wc.lpszClassName = L"WhuDeliveryWindow";
    if(!RegisterClassW(&wc)) return 1;

    RECT work{};
    if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0)) return 2;
    double scale = min({1.5, (work.right-work.left-40.)/Width,
                            (work.bottom-work.top-90.)/Height});
    RECT area{0,0,LONG(Width*scale),LONG(Height*scale)};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&area,style,FALSE);
    int width = area.right-area.left,height = area.bottom-area.top;
    int left = (work.left+work.right-width)/2;
    int top = (work.top+work.bottom-height)/2;
    HWND window = CreateWindowW(wc.lpszClassName,L"珞珈配送  |  校园配送机器人寻路系统",
        style,left,top,width,height,nullptr,nullptr,instance,nullptr);
    if(!window) return 3;
    ShowWindow(window,show);
    UpdateWindow(window);
    SetTimer(window,AnimationTimer,45,nullptr);
    MSG event{};
    while (GetMessageW(&event,nullptr,0,0)>0){
        TranslateMessage(&event);
        DispatchMessageW(&event);
    }
    return int(event.wParam);
}
}

//程序入口
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show){
    SetProcessDPIAware();
    wchar_t file[32768];
    DWORD length = GetModuleFileNameW(nullptr,file,32768);
    error_code error;
    if(length && length<32768)
        filesystem::current_path(filesystem::path(file).parent_path(),error);
    if(!length || length>=32768 || error){
        MessageBoxW(nullptr,L"无法定位程序目录，请解压到本地后运行。",L"珞珈配送",MB_ICONERROR);
        return 1;
    }
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 2;
    int result = showWindow(instance,show);
    Gdiplus::GdiplusShutdown(token);
    return result;
}
