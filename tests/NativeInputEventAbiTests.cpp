// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeInputEventAbi.h"
#include <cstdio>
#include <stdexcept>
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
static __declspec(noinline) bool ValidateAcrossFrame(unsigned int padding)
{
    volatile unsigned char scratch[257];scratch[padding%257]=static_cast<unsigned char>(padding);
    return NativeInputEventAbi::Valid() && scratch[padding%257]==static_cast<unsigned char>(padding);
}
int main()
{
    try
    {
        for(unsigned int i=0;i<1000;++i) Check(ValidateAcrossFrame(i),"startup OIS event ABI gate rejected or crashed");
        OIS::MouseState state;state.X.rel=17;state.Y.rel=-13;state.Z.rel=120;
        OIS::MouseEvent event(NULL,state);const OIS::MouseState* raw=NULL;
        std::memcpy(&raw,reinterpret_cast<const unsigned char*>(&event)+0x10,sizeof(raw));
        Check(raw==&event.state && raw->X.rel==17 && raw->Y.rel==-13 && raw->Z.rel==120,"native event reference representation mismatch");
        state.X.rel=23;Check(event.state.X.rel==23,"event reference lost live state alias");
        std::puts("PASS NativeInputEventAbi: executed startup gate1000 times, live reference storage and relative axes; no null-object offsetof");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL NativeInputEventAbi: %s\n",e.what());return 1; }
}
