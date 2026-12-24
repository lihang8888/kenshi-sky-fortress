// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckCombat.h"
#include <limits>
#include <cstdio>
#define CHECK(x) if(!(x)) return __LINE__
struct Reject {
    bool operator()(int* p) { return *p<0; }
};
int main()
{
    using namespace DeckCombat;
    const float bad=std::numeric_limits<float>::quiet_NaN();
    CHECK(falseBoarding(true,1060.75f,1346.93f,1346.93f));
    CHECK(falseBoarding(true,1052.5f,1383.31f,1383.31f));
    CHECK(!falseBoarding(false,1060.75f,1346.93f,1346.93f));
    CHECK(!falseBoarding(true,1060.75f,1346.93f,1104.82f));
    CHECK(!falseBoarding(true,1340,1346.93f,1346.93f));
    CHECK(!falseBoarding(true,bad,1346.93f,1346.93f));
    CHECK(!apart(true,false,bad,0));
    CHECK(!apart(false,true,0,100001));
    CHECK(!apart(true,true,1224.89f,678.22f));
    CHECK(!apart(false,false,1224.89f,678.22f));
    CHECK(apart(true,false,1224.89f,678.22f));
    CHECK(apart(false,true,678.22f,1224.89f));
    CHECK(!apart(false,true,0,96));
    CHECK(!outside(100,40,10,8,10));
    CHECK(!outside(1000,bad,10,8,10));
    CHECK(!outside(1000,2,10,-1,10));
    CHECK(!outside(1000,2,10,8,bad));
    CHECK(!outside(1000,2,980,8,10));
    CHECK(outside(1224.89f,688,12,25,15));
    CHECK(outside(678.22f,1230,12,25,15));
    CHECK(lineOfSightFallback(true,true,1200.04f,1200.04f,0)==0);
    CHECK(lineOfSightFallback(true,true,1200.04f,1081.13f,1)==1);
    CHECK(lineOfSightFallback(true,false,1200.04f,1200.11f,0)==0);
    CHECK(lineOfSightFallback(true,false,1200.04f,718.21f,0)==1);
    CHECK(lineOfSightFallback(true,false,1200.04f,1200.11f,-1)==-1);
    CHECK(lineOfSightFallback(false,false,1200.04f,1200.11f,0)==1);
    int a[6]={1,2,3,4,5,6}; Reject test;
    for(int mask=0;mask<64;++mask)
    {
        int* p[6];unsigned int n=0;
        for(int i=0;i<6;++i) { a[i]=(mask&(1<<i))?-1:1;p[i]=a+i; }
        unsigned int kept=filter(p,6,test);
        for(int i=0;i<6;++i) if(a[i]>0) { CHECK(n<kept && p[n++]==a+i); }
        CHECK(n==kept);
    }
    std::puts("PASS: deck combat separation, uncertain data, large boxes and 64 stable candidate lists");
    return 0;
}
