#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winver.h>
#include "draw.hpp"
#include "keyboard.hpp"

extern "C" {
    void scriptRegister(HMODULE,void (*)());
    void scriptUnregister(HMODULE);
    void scriptWait(DWORD);
}

namespace {
bool compatible() {
    wchar_t name[MAX_PATH]{};
    const auto len=GetModuleFileNameW(nullptr,name,MAX_PATH);
    if(len<9 || len>=MAX_PATH || lstrcmpiW(name+len-9,L"\\RDR2.exe")!=0)return false;
    DWORD ignored=0;
    const DWORD bytes=GetFileVersionInfoSizeW(name,&ignored);
    if(!bytes || bytes>1024*1024)return false;
    void* data=HeapAlloc(GetProcessHeap(),0,bytes);
    if(!data)return false;
    VS_FIXEDFILEINFO* ver=nullptr;
    UINT size=0;
    const bool ok=GetFileVersionInfoW(name,0,bytes,data) &&
        VerQueryValueW(data,L"\\",reinterpret_cast<void**>(&ver),&size) &&
        size>=sizeof(VS_FIXEDFILEINFO) && ver && ver->dwSignature==0xFEEF04BD &&
        ver->dwFileVersionMS==MAKELONG(0,1) && ver->dwFileVersionLS==MAKELONG(50,1491);
    HeapFree(GetProcessHeap(),0,data);
    return ok;
}
bool foreground() {
    const auto win=GetForegroundWindow();
    DWORD pid=0;
    return win && GetWindowThreadProcessId(win,&pid) && pid==GetCurrentProcessId() && !IsIconic(win);
}
bool down(int v) {return (GetAsyncKeyState(v)&0x8000)!=0;}
void run() {
    if(!compatible()){for(;;)scriptWait(1000);}
    frontier::Menu menu{};
    frontier::Keyboard keyboard{};
    for(;;){
        const bool focused=foreground() && !down(VK_MENU) && !down(VK_CONTROL);
        const auto now=GetTickCount64();
        menu.advance(keyboard.poll(focused,down),now,focused);
        if(focused)frontier::ui::draw(menu,now);
        scriptWait(menu.open() || menu.toast.msg ? 0 : 15);
    }
}
}
extern "C" BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)scriptRegister(module,run);
    else if(reason==DLL_PROCESS_DETACH)scriptUnregister(module);
    return TRUE;
}
