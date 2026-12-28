#pragma once
#include <windows.h>
#include <cstdint>
#include <cwchar>
#include "catalog.hpp"
#include "trails.hpp"

namespace frontier {
inline constexpr int perSection=6;
static_assert(countOf(trails)==countOf(sections)*perSection && countOf(trails)<=32);
// A local checklist shared between playthroughs. No profile, slot or game paths.
struct Journal {
    wchar_t folder[MAX_PATH]{},file[MAX_PATH]{};
    std::uint32_t bits=0;
    bool ready=false,exists=false;
    struct Record {std::uint32_t magic,bits,inverse;};
    static constexpr std::uint32_t magic=0x314A5246; // FRJ1
    bool visited(int i)const {
        return i>=0 && i<countOf(trails) && (bits & (1u<<i));
    }
    int count(int first=0,int len=countOf(trails))const {
        int total=0;
        for(int i=first;i<first+len;++i)total+=visited(i);
        return total;
    }
    bool directory(bool create)const {
        auto attrs=GetFileAttributesW(folder);
        if(attrs==INVALID_FILE_ATTRIBUTES){
            if(GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
            if(!create)return true;
            if(!CreateDirectoryW(folder,nullptr))return false;
            attrs=GetFileAttributesW(folder);
        }
        return attrs!=INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) &&
               !(attrs & FILE_ATTRIBUTE_REPARSE_POINT);
    }
    bool read(std::uint32_t& value,bool& found)const {
        if(!directory(false))return false;
        HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                             FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h==INVALID_HANDLE_VALUE){
            const DWORD err=GetLastError();
            value=0;found=false;
            return err==ERROR_FILE_NOT_FOUND || err==ERROR_PATH_NOT_FOUND;
        }
        BY_HANDLE_FILE_INFORMATION info{};
        DWORD bytes=0;
        Record r{};
        const bool ok=GetFileInformationByHandle(h,&info) && info.nNumberOfLinks==1 &&
            !(info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) &&
            info.nFileSizeHigh==0 && info.nFileSizeLow==sizeof r &&
            ReadFile(h,&r,sizeof r,&bytes,nullptr) && bytes==sizeof r &&
            r.magic==magic && r.bits==~r.inverse && (std::uint64_t(r.bits)>>countOf(trails))==0;
        CloseHandle(h);
        if(ok){value=r.bits;found=true;}
        return ok;
    }
    void open(const wchar_t* root) {
        *this={};
        if(!root || !*root || root[1]!=L':' || root[2]!=L'\\' || std::wcslen(root)>MAX_PATH-64)return;
        std::swprintf(folder,MAX_PATH,L"%ls\\FrontierRDR2",root);
        std::swprintf(file,MAX_PATH,L"%ls\\journal-v1.dat",folder);
        ready=read(bits,exists);
    }
    void openLocal(){
        wchar_t root[MAX_PATH]{};
        const DWORD len=GetEnvironmentVariableW(L"LOCALAPPDATA",root,MAX_PATH);
        if(len && len<MAX_PATH)open(root);
    }
    bool toggle(int index) {
        if(!ready || index<0 || index>=countOf(trails) || !directory(true))return false;
        std::uint32_t current=0;
        bool found=false;
        if(!read(current,found) || found!=exists || bits!=current)return false;
        wchar_t tmp[MAX_PATH]{};
        std::swprintf(tmp,MAX_PATH,L"%ls.%lu.tmp",file,GetCurrentProcessId());
        HANDLE h=CreateFileW(tmp,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        const auto next=bits^(1u<<index);
        const Record r{magic,next,~next};
        DWORD bytes=0;
        const bool ok=WriteFile(h,&r,sizeof r,&bytes,nullptr) && bytes==sizeof r && FlushFileBuffers(h);
        CloseHandle(h);
        if(!ok || !MoveFileExW(tmp,file,MOVEFILE_WRITE_THROUGH | (exists?MOVEFILE_REPLACE_EXISTING:0))){
            DeleteFileW(tmp);
            return false;
        }
        bits=next;exists=true;
        return true;
    }
};
} // namespace frontier
