// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstring>
#include <vector>

// Ephemeral identity lookup for a bounded native snapshot. No allocation,
// pointer dereference, deletion or lifetime ownership. Clear between captures.
template<size_t Capacity> class PointerIndex
{
    static_assert(Capacity>=4 && !(Capacity&(Capacity-1)),"pointer table capacity must be a power of two");
    struct Entry { const void* key;size_t value; } entries_[Capacity];size_t count_;
    static size_t hash(const void* p)
    {
        size_t value=reinterpret_cast<size_t>(p)>>4;value^=value>>11;
        value*=2654435761U;value^=value>>13;return value&(Capacity-1);
    }
public:
    enum Result { INSERTED,PRESENT,FULL,INVALID };
    PointerIndex() { clear(); }
    void clear() { std::memset(entries_,0,sizeof(entries_));count_=0; }
    size_t size() const { return count_; }
    bool find(const void* p,size_t* value=NULL) const
    {
        if(!p) return false;size_t at=hash(p);
        for(size_t n=0;n<Capacity;++n,at=(at+1)&(Capacity-1))
        {
            if(!entries_[at].key) return false;
            if(entries_[at].key==p) { if(value) *value=entries_[at].value;return true; }
        }
        return false;
    }
    Result insert(const void* p,size_t value)
    {
        if(!p) return INVALID;size_t at=hash(p);
        for(size_t n=0;n<Capacity;++n,at=(at+1)&(Capacity-1))
        {
            if(entries_[at].key==p) return PRESENT;
            if(!entries_[at].key)
            {
                if(count_>=Capacity/2) return FULL;
                entries_[at].key=p;entries_[at].value=value;++count_;return INSERTED;
            }
        }
        return FULL;
    }
};

// Growable open-addressed identity lookup for arbitrary town sizes.
// Retains allocated storage across clear() for zero-allocation steady steps.
class DynamicPointerIndex
{
    struct Entry { const void* key; size_t value; };
    std::vector<Entry> entries_;
    size_t count_;

    static size_t hash(const void* p, size_t mask)
    {
        size_t value = reinterpret_cast<size_t>(p) >> 4;
        value ^= value >> 11;
        value *= 2654435761U;
        value ^= value >> 13;
        return value & mask;
    }

    void rehash(size_t newCapacity)
    {
        size_t cap = 64;
        while(cap < newCapacity) cap <<= 1;
        std::vector<Entry> next(cap);
        std::memset(&next[0], 0, next.size() * sizeof(Entry));
        const size_t mask = cap - 1;
        for(size_t i = 0; i < entries_.size(); ++i)
        {
            const void* k = entries_[i].key;
            if(!k) continue;
            size_t at = hash(k, mask);
            while(next[at].key) at = (at + 1) & mask;
            next[at].key = k;
            next[at].value = entries_[i].value;
        }
        entries_.swap(next);
    }

public:
    enum Result { INSERTED, PRESENT, FULL, INVALID };
    DynamicPointerIndex() : count_(0) { rehash(64); }

    void clear()
    {
        if(!entries_.empty()) std::memset(&entries_[0], 0, entries_.size() * sizeof(Entry));
        count_ = 0;
    }

    void reserve(size_t expected)
    {
        size_t needed = 64;
        while(needed < expected * 2) needed <<= 1;
        if(needed > entries_.size()) rehash(needed);
    }

    size_t size() const { return count_; }
    size_t capacity() const { return entries_.size(); }

    bool find(const void* p, size_t* value = NULL) const
    {
        if(!p || entries_.empty()) return false;
        const size_t cap = entries_.size();
        const size_t mask = cap - 1;
        size_t at = hash(p, mask);
        for(size_t n = 0; n < cap; ++n, at = (at + 1) & mask)
        {
            if(!entries_[at].key) return false;
            if(entries_[at].key == p)
            {
                if(value) *value = entries_[at].value;
                return true;
            }
        }
        return false;
    }

    Result insert(const void* p, size_t value, bool replaceExisting=false)
    {
        if(!p) return INVALID;
        if(entries_.empty()) rehash(64);
        if((count_ + 1) * 2 > entries_.size()) rehash(entries_.size() * 2);
        const size_t cap = entries_.size();
        const size_t mask = cap - 1;
        size_t at = hash(p, mask);
        for(size_t n = 0; n < cap; ++n, at = (at + 1) & mask)
        {
            if(entries_[at].key == p)
            {
                if(replaceExisting) entries_[at].value=value;
                return PRESENT;
            }
            if(!entries_[at].key)
            {
                entries_[at].key = p;
                entries_[at].value = value;
                ++count_;
                return INSERTED;
            }
        }
        return FULL;
    }
};
