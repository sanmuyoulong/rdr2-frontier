// Two targets in one file. A local ScriptHook test double and an ordinary Windows
// console host. No game executables, SDK DLLs, profile files or input are needed.
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0602
#include <windows.h>
#include <cstdio>
#include <cstdint>

using Entry = void (*)();
#ifdef TEST_HOOK
namespace {
    HMODULE registered=nullptr;
    Entry script=nullptr;
    unsigned registrations=0,unregistrations=0,natives=0;
    DWORD lastWait=0;
    void* host=nullptr;
    void WINAPI runScript(void*) {
        script();
        std::abort();
    }
}
extern "C" {
void mockRegister(HMODULE h,Entry e) { registered=h;script=e;++registrations; }
void mockUnregister(HMODULE h) {
    if(h==registered){++unregistrations; registered=nullptr; script=nullptr;}
}
void mockWait(DWORD ms) {lastWait=ms; SwitchToFiber(host);}
void mockInit(std::uint64_t){++natives;}
void mockPush(std::uint64_t){++natives;}
std::uint64_t* mockCall(){++natives; return nullptr;}
__declspec(dllexport) int registeredOnce(HMODULE h) {
    if(!script || registered!=h || registrations!=1 || unregistrations!=0)return 0;
    host=ConvertThreadToFiber(nullptr);
    if(!host)return 0;
    void* test=CreateFiber(0,runScript,nullptr);
    if(!test)return 0;
    SwitchToFiber(test);
    DeleteFiber(test);
    ConvertFiberToThread();
    return lastWait==1000 && natives==0;
}
__declspec(dllexport) int detachedOnce() {
    return !registered && !script && registrations==1 && unregistrations==1 && natives==0;
}
}
#else
int main(){
    if(!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_APPLICATION_DIR))return 2;
    auto hook=LoadLibraryW(L"ScriptHookRDR2.dll");
    if(!hook){std::fprintf(stderr,"Test double: %lu\n",GetLastError());return 3;}
    auto entry=reinterpret_cast<int (*)(HMODULE)>(GetProcAddress(hook,"registeredOnce"));
    auto detach=reinterpret_cast<int (*)()>(GetProcAddress(hook,"detachedOnce"));
    if(!entry || !detach)return 4;
    auto plugin=LoadLibraryW(L"Frontier.asi");
    if(!plugin){std::fprintf(stderr,"ASI: %lu\n",GetLastError());return 5;}
    if(!entry(plugin))return 6;
    if(!FreeLibrary(plugin) || !detach() || GetModuleHandleW(L"Frontier.asi"))return 7;
    if(!FreeLibrary(hook))return 8;
    std::puts("PASS: packaged ASI loaded, registered once, blocked non-game host with no native calls, unregistered and unloaded");
    return 0;
}
#endif
