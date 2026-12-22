// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <ois/OISKeyboard.h>
#include <ois/OISMouse.h>
#include <cstring>
#include <cstddef>
namespace NativeInputEventAbi
{
    // MSVC2010's offsetof macro dereferences a reference member through its
    // null dummy object. Never use offsetof(MouseEvent,state): state is a C++
    // reference, not a pointer field in the source language. Inspect the
    // representation of a LIVE event instead; its referent has a real lifetime.
    inline bool Valid()
    {
        OIS::MouseState state;OIS::MouseEvent mouse(NULL,state);
        OIS::KeyEvent keyEvent(NULL,OIS::KC_W,0);
        if(sizeof(mouse)!=0x18 || sizeof(keyEvent)!=0x18) return false;
        const OIS::MouseState* stored=NULL;
        std::memcpy(&stored,reinterpret_cast<const unsigned char*>(&mouse)+0x10,sizeof(stored));
        return stored==&state && &mouse.state==&state &&
            reinterpret_cast<size_t>(&keyEvent.key)-reinterpret_cast<size_t>(&keyEvent)==0x10 &&
            reinterpret_cast<size_t>(&state.X.rel)-reinterpret_cast<size_t>(&state)==0x10 &&
            reinterpret_cast<size_t>(&state.Y.rel)-reinterpret_cast<size_t>(&state)==0x20 &&
            reinterpret_cast<size_t>(&state.Z.rel)-reinterpret_cast<size_t>(&state)==0x30;
    }
}
