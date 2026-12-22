// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeReference.h"
#include <cstdio>
#include <stdexcept>
static void Check(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
struct Mesh
{
    unsigned int header;
    bool alive,race;
    int faces,deletions,attempts;
    explicit Mesh(unsigned int references=1) : header(0x01700000U|references),alive(true),race(false),faces(14),deletions(0),attempts(0) {}
    unsigned int load() const { return header; }
    unsigned int compareExchange(unsigned int next,unsigned int expected)
    {
        ++attempts;
        if(race) { ++header; race=false; } // Another native owner retains before CAS.
        const unsigned int before=header;
        if(header==expected) header=next;
        return before;
    }
    void deleteReferenced()
    {
        Check((header&0xFFFFU)==0,"deleted with live references");
        Check(alive && !deletions,"double deletion");
        alive=false; faces=0; ++deletions;
    }
    void oldForcedDestructor() { alive=false; faces=0; ++deletions; }
    int query() const { Check(alive && faces,"query after mesh arrays destroyed"); return faces; }
};
struct TaskReference
{
    Mesh& mesh;
    explicit TaskReference(Mesh& m) : mesh(m) {}
    ~TaskReference() { NativeReference::Release(mesh); }
};
int main()
{
    try
    {
        // Exact 0.0.25 lifetime: task, retained native instance and mediator
        // own three refs. Forced virtual destruction emptied the arrays even
        // while that header still reported three live owners.
        Mesh broken(3); broken.oldForcedDestructor();
        Check((broken.header&0xFFFFU)==3 && !broken.alive && !broken.faces,"old crash not reproduced");
        Mesh published(3);
        { TaskReference producer(published); Check(published.query()==14,"worker query failed"); }
        Check((published.header&0xFFFFU)==2 && published.query()==14,"worker cleanup destroyed retained mesh");
        Check(NativeReference::Release(published).status==NativeReference::RELEASED,"instance release destroyed mediator mesh");
        Check(published.query()==14,"mediator lost arrays before its release");
        Check(NativeReference::Release(published).status==NativeReference::DELETED,"last owner did not delete mesh");
        Check(published.deletions==1 && !published.alive,"mesh leaked or double freed");
        // One-shot probe and exception/cancellation paths must also free once,
        // after their consumers, rather than keeping meshes forever.
        for(int failure=0;failure<3;++failure)
        {
            Mesh mesh;
            try
            {
                TaskReference task(mesh);
                for(int i=0;i<failure;++i) ++mesh.header;
                for(int i=0;i<failure;++i) NativeReference::Release(mesh);
                if(failure) throw std::runtime_error("cancelled before publication");
            }
            catch(const std::runtime_error&) {}
            Check(!mesh.alive && mesh.deletions==1,"cancelled/one-shot task leaked or double freed");
        }
        Mesh raced(3); raced.race=true;
        NativeReference::Result r=NativeReference::Release(raced);
        Check(r.status==NativeReference::RELEASED && raced.attempts==2 && raced.header==0x01700003U,
            "CAS retry lost a concurrent native retain or allocation flags");
        Mesh uncounted(0); uncounted.header=0;
        Check(NativeReference::Release(uncounted).status==NativeReference::UNCOUNTED && !uncounted.deletions,"uncounted borrowed object freed");
        Mesh zero(0);
        Check(NativeReference::Release(zero).status==NativeReference::INVALID_COUNT && !zero.attempts,"zero count underflowed");
        std::puts("PASS: retained mesh survives worker cleanup and later query; final deletion once; cancellation/one-shot cleanup; atomic retain race; flags and zero/borrowed references");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
