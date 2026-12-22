// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "NativeTerrainAbi.h"
#include "fixtures/TerrainNative0062.h"
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace NativeTerrainAbi;
static void Check(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
struct Code
{
    void* pointer;
    Code(const unsigned char* data,size_t size):pointer(VirtualAlloc(NULL,size,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE))
    { Check(pointer!=NULL,"code allocation failed");std::memcpy(pointer,data,size);FlushInstructionCache(GetCurrentProcess(),pointer,size); }
    ~Code() { VirtualFree(pointer,0,MEM_RELEASE); }
};
struct Core { void** table; };
struct Shape { unsigned char unused[0x30];Core* core; };
static bool good=true,translateExpected=false,rotateExpected=false;
static Core* expectedCore=NULL;
static unsigned int expectedIndex=0;
static const Bounds expectedBounds={{-20,-100000,-50},{80,100000,100}};
static bool ReportCore(const void* object,const Bounds& bounds,unsigned int flags,Report* report)
{
    good=good && object==expectedCore && std::memcmp(&bounds,&expectedBounds,sizeof(bounds))==0 && flags==WORLD_SPACE && report;
    if(!good) return false;
    unsigned int a[3]={17,23,31};return report->onEvent(3,a);
}
static unsigned int TriangleCore(const void* object,Triangle& output,Triangle* edges,unsigned int* flags,unsigned int index,bool translate,bool rotate)
{
    good=good && object==expectedCore && index==expectedIndex && translate==translateExpected && rotate==rotateExpected && edges==NULL && flags!=NULL;
    if(!good) return 0;std::memset(&output,0,sizeof(output));output.vertices[2].y=static_cast<float>(index);*flags=0x6;return 23;
}
static std::vector<unsigned char> RuntimeFile()
{
    HANDLE file=CreateFileW(L"E:\\steam\\steamapps\\common\\Kenshi\\PhysXCore64.dll",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    Check(file!=INVALID_HANDLE_VALUE,"runtime file unavailable");const DWORD size=GetFileSize(file,NULL);std::vector<unsigned char> data(size);DWORD read=0;
    const BOOL ok=ReadFile(file,&data[0],size,&read,NULL);CloseHandle(file);Check(ok && read==size,"runtime file short read");return data;
}
static size_t Offset(const std::vector<unsigned char>& data,unsigned int rva)
{
    const IMAGE_DOS_HEADER* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(&data[0]);
    Check(dos->e_magic==IMAGE_DOS_SIGNATURE && dos->e_lfanew>0 && static_cast<size_t>(dos->e_lfanew)+sizeof(IMAGE_NT_HEADERS64)<data.size(),"runtime PE header invalid");
    const IMAGE_NT_HEADERS64* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(&data[dos->e_lfanew]);
    const IMAGE_SECTION_HEADER* sections=IMAGE_FIRST_SECTION(nt);
    for(unsigned int i=0;i<nt->FileHeader.NumberOfSections;++i)
        if(rva>=sections[i].VirtualAddress && rva-sections[i].VirtualAddress<sections[i].SizeOfRawData)
        { const size_t at=sections[i].PointerToRawData+rva-sections[i].VirtualAddress;Check(at<data.size(),"runtime RVA beyond file");return at; }
    throw std::runtime_error("runtime RVA unmapped");
}
int main()
{
    try
    {
        const std::vector<unsigned char> file=RuntimeFile();
        for(unsigned int i=0;i<sizeof(contracts)/sizeof(contracts[0]);++i)
        {
            const Contract& c=contracts[i];const size_t at=Offset(file,c.rva);Check(at+c.length<=file.size(),"native contract truncated");
            unsigned int hash=2166136261U;for(unsigned int j=0;j<c.length;++j) hash=(hash^file[at+j])*16777619U;
            Check(hash==c.hash,"installed runtime contract changed");
            unsigned long long target=0;std::memcpy(&target,&file[Offset(file,ShapeVtable)+c.slot],8);
            Check(target==0x180000000ULL+c.rva,"actual primary table does not match expected method ordering");
            if(c.slot==TRIANGLE_SLOT) Check(c.length==sizeof(TerrainNativeFixture::Triangle) && std::memcmp(&file[at],TerrainNativeFixture::Triangle,c.length)==0,"triangle wrapper fixture differs");
            if(c.slot==REPORT_SLOT) Check(c.length==sizeof(TerrainNativeFixture::Report) && std::memcmp(&file[at],TerrainNativeFixture::Report,c.length)==0,"callback wrapper fixture differs");
        }
        Code queryCode(TerrainNativeFixture::Report,sizeof(TerrainNativeFixture::Report));
        Code triangleCode(TerrainNativeFixture::Triangle,sizeof(TerrainNativeFixture::Triangle));
        void* table[128]={0};table[0x300/8]=reinterpret_cast<void*>(&ReportCore);table[0x2F8/8]=reinterpret_cast<void*>(&TriangleCore);
        Core core={table};Shape shape;std::memset(&shape,0,sizeof(shape));shape.core=&core;expectedCore=&core;
        for(unsigned int i=0;i<10000;++i)
        {
            Indices<8> indices;
            Check(reinterpret_cast<Query>(queryCode.pointer)(&shape,expectedBounds,WORLD_SPACE,&indices) && good && indices.complete &&
                indices.count==3 && indices.values[0]==17 && indices.values[2]==31,"actual callback wrapper argument/result ABI failed");
            for(unsigned int flags=0;flags<4;++flags)
            {
                translateExpected=(flags&1)!=0;rotateExpected=(flags&2)!=0;expectedIndex=i;Triangle triangle;unsigned int edges=0;
                Check(reinterpret_cast<GetTriangle>(triangleCode.pointer)(&shape,triangle,NULL,&edges,i,translateExpected,rotateExpected)==23 &&
                    good && triangle.vertices[2].y==static_cast<float>(i) && edges==6,"actual getTriangle world-space stack arguments failed");
            }
        }
        Indices<2> overflow;unsigned int three[3]={0,1,2};Check(!overflow.onEvent(3,three) && !overflow.complete && overflow.count==0,"overflow silently truncates terrain coverage");
        Indices<8> malformed;Check(!malformed.onEvent(1,NULL) && !malformed.complete,"null callback source accepted");
        std::puts("PASS NativeTerrainAbi: actual installed 9 contracts and vtable, 10000 callback-wrapper and 40000 triangle-wrapper executions, correct stack flags/world bounds/output and bounded callback failure");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL NativeTerrainAbi: %s\n",e.what());return 1; }
}
