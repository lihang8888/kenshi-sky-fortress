// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Windows.h>
#include <string>
#include <sstream>

// Copy a named save *out* of the native save tree. No write access to the
// source, no links, no overwrites, no publication of a partial directory.
namespace DeckRecoveryCopy
{
    inline bool Directory(const std::wstring& path)
    {
        DWORD a=GetFileAttributesW(path.c_str());
        return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY) && !(a&FILE_ATTRIBUTE_REPARSE_POINT);
    }
    inline bool EndsWith(const std::wstring& name,const wchar_t* suffix)
    {
        const size_t n=wcslen(suffix);
        return name.size()>n && !_wcsicmp(name.c_str()+name.size()-n,suffix);
    }
    struct Search
    {
        HANDLE handle;
        Search():handle(INVALID_HANDLE_VALUE) {}
        ~Search() { if(handle!=INVALID_HANDLE_VALUE) FindClose(handle); }
    };
    inline bool CopyLevel(const std::wstring& from,const std::wstring& to,const wchar_t* suffix,size_t& count)
    {
        if(!Directory(from) || !CreateDirectoryW(to.c_str(),NULL)) return false;
        WIN32_FIND_DATAW entry;
        Search search;
        search.handle=FindFirstFileW((from+L"\\*").c_str(),&entry);
        if(search.handle==INVALID_HANDLE_VALUE) return false;
        bool mainFile=false,state=false;
        do
        {
            const std::wstring name=entry.cFileName;
            if(name==L"." || name==L"..") continue;
            if(entry.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) return false;
            const std::wstring src=from+L"\\"+name,dst=to+L"\\"+name;
            if(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)
            {
                if(suffix) return false;
                const wchar_t* ext=name==L"zone"?L".zone":(name==L"platoon"?L".platoon":NULL);
                if(!ext || !CopyLevel(src,dst,ext,count)) return false;
                continue;
            }
            if(suffix) { if(!EndsWith(name,suffix)) return false; }
            else if(name==L"quick.save") mainFile=true;
            else if(name==L"floating-base-movement-lab.state") state=true;
            else if(name!=L"portraits_texture.png") return false;
            if(!CopyFileW(src.c_str(),dst.c_str(),TRUE)) return false;
            WIN32_FILE_ATTRIBUTE_DATA copy;
            if(!GetFileAttributesExW(dst.c_str(),GetFileExInfoStandard,&copy) ||
               copy.nFileSizeHigh!=entry.nFileSizeHigh || copy.nFileSizeLow!=entry.nFileSizeLow) return false;
            ++count;
        } while(FindNextFileW(search.handle,&entry));
        return GetLastError()==ERROR_NO_MORE_FILES && (suffix || (mainFile && state));
    }
    inline bool Save(const std::wstring& source,const std::wstring& root,std::wstring& id,size_t& count)
    {
        count=0;
        if(source.empty() || root.empty() || !Directory(source) ||
           !Directory(source+L"\\zone") || !Directory(source+L"\\platoon")) return false;
        if(!CreateDirectoryW(root.c_str(),NULL) && !Directory(root)) return false;
        SYSTEMTIME t; GetLocalTime(&t);
        wchar_t stamp[64];
        if(swprintf_s(stamp,64,L"Deck-%04u%02u%02u-%02u%02u%02u-%03u",
            t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds)<0) return false;
        id=stamp;
        const std::wstring dest=root+L"\\"+id,stage=dest+L".partial";
        if(!CopyLevel(source,stage,NULL,count)) return false;
        return MoveFileW(stage.c_str(),dest.c_str())!=FALSE;
    }
}
