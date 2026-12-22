// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>
#include <cctype>

namespace VehicleHotkeys
{
    struct Binding
    {
        unsigned int keyCode;
        unsigned int vkCode;
        bool ctrl, shift, alt;
        std::wstring label;
        Binding() : keyCode(0), vkCode(0), ctrl(false), shift(false), alt(false) {}
        Binding(unsigned int kc, bool c, bool s, bool a, const std::wstring& lbl, unsigned int vk = 0)
            : keyCode(kc), vkCode(vk), ctrl(c), shift(s), alt(a), label(lbl) {}
    };

    inline std::wstring TrimUpper(const std::wstring& in)
    {
        size_t a = 0, b = in.size();
        while(a < b && (in[a] == L' ' || in[a] == L'\t' || in[a] == L'\r' || in[a] == L'\n')) ++a;
        while(b > a && (in[b - 1] == L' ' || in[b - 1] == L'\t' || in[b - 1] == L'\r' || in[b - 1] == L'\n')) --b;
        std::wstring out;
        out.reserve(b - a);
        for(size_t i = a; i < b; ++i)
        {
            wchar_t ch = in[i];
            if(ch >= L'a' && ch <= L'z') ch = static_cast<wchar_t>(ch - L'a' + L'A');
            out.push_back(ch);
        }
        return out;
    }

    inline bool LookupKeyCode(const std::wstring& token, unsigned int& code, std::wstring& canonical, unsigned int* vkOut = NULL)
    {
        struct Entry { const wchar_t* name; unsigned int code; unsigned int vk; const wchar_t* label; };
        // Numeric scan codes match OIS::KeyCode; vk matches Win32 Virtual-Key codes.
        static const Entry table[] = {
            { L"A", 0x1E, 0x41, L"A" }, { L"B", 0x30, 0x42, L"B" }, { L"C", 0x2E, 0x43, L"C" }, { L"D", 0x20, 0x44, L"D" },
            { L"E", 0x12, 0x45, L"E" }, { L"F", 0x21, 0x46, L"F" }, { L"G", 0x22, 0x47, L"G" }, { L"H", 0x23, 0x48, L"H" },
            { L"I", 0x17, 0x49, L"I" }, { L"J", 0x24, 0x4A, L"J" }, { L"K", 0x25, 0x4B, L"K" }, { L"L", 0x26, 0x4C, L"L" },
            { L"M", 0x32, 0x4D, L"M" }, { L"N", 0x31, 0x4E, L"N" }, { L"O", 0x18, 0x4F, L"O" }, { L"P", 0x19, 0x50, L"P" },
            { L"Q", 0x10, 0x51, L"Q" }, { L"R", 0x13, 0x52, L"R" }, { L"S", 0x1F, 0x53, L"S" }, { L"T", 0x14, 0x54, L"T" },
            { L"U", 0x16, 0x55, L"U" }, { L"V", 0x2F, 0x56, L"V" }, { L"W", 0x11, 0x57, L"W" }, { L"X", 0x2D, 0x58, L"X" },
            { L"Y", 0x15, 0x59, L"Y" }, { L"Z", 0x2C, 0x5A, L"Z" },
            { L"1", 0x02, 0x31, L"1" }, { L"2", 0x03, 0x32, L"2" }, { L"3", 0x04, 0x33, L"3" }, { L"4", 0x05, 0x34, L"4" },
            { L"5", 0x06, 0x35, L"5" }, { L"6", 0x07, 0x36, L"6" }, { L"7", 0x08, 0x37, L"7" }, { L"8", 0x09, 0x38, L"8" },
            { L"9", 0x0A, 0x39, L"9" }, { L"0", 0x0B, 0x30, L"0" },
            { L"F1", 0x3B, 0x70, L"F1" }, { L"F2", 0x3C, 0x71, L"F2" }, { L"F3", 0x3D, 0x72, L"F3" }, { L"F4", 0x3E, 0x73, L"F4" },
            { L"F5", 0x3F, 0x74, L"F5" }, { L"F6", 0x40, 0x75, L"F6" }, { L"F7", 0x41, 0x76, L"F7" }, { L"F8", 0x42, 0x77, L"F8" },
            { L"F9", 0x43, 0x78, L"F9" }, { L"F10", 0x44, 0x79, L"F10" }, { L"F11", 0x57, 0x7A, L"F11" }, { L"F12", 0x58, 0x7B, L"F12" },
            { L"HOME", 0xC7, 0x24, L"Home" }, { L"END", 0xCF, 0x23, L"End" }, { L"TAB", 0x0F, 0x09, L"Tab" },
            { L"INSERT", 0xD2, 0x2D, L"Insert" }, { L"BACKSLASH", 0x2B, 0xDC, L"\\" }, { L"\\", 0x2B, 0xDC, L"\\" },
            { L"[", 0x1A, 0xDB, L"[" }, { L"LBRACKET", 0x1A, 0xDB, L"[" },
            { L"]", 0x1B, 0xDD, L"]" }, { L"RBRACKET", 0x1B, 0xDD, L"]" }
        };
        const size_t count = sizeof(table) / sizeof(table[0]);
        for(size_t i = 0; i < count; ++i)
        {
            if(token == table[i].name)
            {
                code = table[i].code;
                canonical = table[i].label;
                if(vkOut) *vkOut = table[i].vk;
                return true;
            }
        }
        return false;
    }

    inline bool Parse(const std::wstring& spec, Binding& out)
    {
        const std::wstring text = TrimUpper(spec);
        if(text.empty()) return false;
        bool ctrl = false, shift = false, alt = false;
        size_t pos = 0;
        std::wstring keyToken;
        for(;;)
        {
            const size_t plus = text.find(L'+', pos);
            if(plus == std::wstring::npos)
            {
                keyToken = TrimUpper(text.substr(pos));
                break;
            }
            const std::wstring mod = TrimUpper(text.substr(pos, plus - pos));
            if(mod == L"CTRL" || mod == L"CONTROL") ctrl = true;
            else if(mod == L"SHIFT") shift = true;
            else if(mod == L"ALT") alt = true;
            else return false;
            pos = plus + 1;
        }
        unsigned int code = 0, vk = 0;
        std::wstring canonical;
        if(!LookupKeyCode(keyToken, code, canonical, &vk)) return false;
        std::wstring label;
        if(ctrl) label += L"Ctrl+";
        if(shift) label += L"Shift+";
        if(alt) label += L"Alt+";
        label += canonical;
        out = Binding(code, ctrl, shift, alt, label, vk);
        return true;
    }

    inline Binding DefaultToggleDrive() { return Binding(0x22, false, false, false, L"G", 0x47); }
    inline Binding DefaultFocusShip() { return Binding(0x22, true, false, false, L"Ctrl+G", 0x47); }

    inline bool Matches(const Binding& b, bool keyDown, bool ctrlDown, bool shiftDown, bool altDown)
    {
        return b.keyCode != 0 && keyDown &&
            b.ctrl == ctrlDown && b.shift == shiftDown && b.alt == altDown;
    }

    inline bool ShouldTrigger(const Binding& b, bool held, bool tapped, bool prevHeld, bool ctrlDown, bool shiftDown, bool altDown)
    {
        const bool edge = (!prevHeld) && (held || tapped);
        return edge && Matches(b, true, ctrlDown, shiftDown, altDown);
    }
}
