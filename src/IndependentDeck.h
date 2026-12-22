// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckGeometryDiagnostics.h"
#include <vector>
#include <set>
#include <queue>
#include <sstream>
#include <iomanip>
#include <algorithm>

// A value-only copy of an unregistered, building-only native generation result.
// Connectivity here is an offline prerequisite, not a live Havok path request.
namespace IndependentDeck
{
    using MovementControls::Vector;
    struct PruneMetrics
    {
        size_t candidates, pruned;
        PruneMetrics() : candidates(0), pruned(0) {}
    };
    struct PruneCandidate
    {
        double maxDy;
        int edge, oppEdge, faceA, faceB;
    };
    struct PruneCandidateOrder
    {
        bool operator()(const PruneCandidate& a, const PruneCandidate& b) const
        {
            if(a.maxDy != b.maxDy) return a.maxDy > b.maxDy;
            return a.edge < b.edge;
        }
    };
    inline bool FacesConnectedWithout(const DeckGeometryDiagnostics::Mesh& native, int startFace, int targetFace, int skipEdgeA, int skipEdgeB)
    {
        using namespace DeckGeometryDiagnostics;
        if(startFace == targetFace) return true;
        std::vector<unsigned char> visited(native.faces.count, 0);
        std::queue<int> visit;
        visited[startFace] = 1;
        visit.push(startFace);
        while(!visit.empty())
        {
            const int f = visit.front();
            visit.pop();
            const Face& face = native.faces.data[f];
            for(int j = 0; j < face.edgeCount; ++j)
            {
                const int ei = face.startEdge + j;
                if(ei == skipEdgeA || ei == skipEdgeB) continue;
                const Edge& e = native.edges.data[ei];
                const int nf = e.oppositeFace;
                if(nf < 0 || e.oppositeEdge < 0) continue;
                if(nf == targetFace) return true;
                if(!visited[nf])
                {
                    visited[nf] = 1;
                    visit.push(nf);
                }
            }
        }
        return false;
    }
    inline PruneMetrics PruneSteepSidePortals(DeckGeometryDiagnostics::Mesh& native,
        double minVerticalGapWorld = 8.0, double minSlopedFaceSpanWorld = 10.0)
    {
        using namespace DeckGeometryDiagnostics;
        PruneMetrics metrics;
        if(!Valid(native.vertices) || !Valid(native.faces) || !Valid(native.edges) ||
            native.vertices.count > 131072 || native.faces.count <= 0 || native.faces.count > 65536 ||
            native.edges.count <= 0 || native.edges.count > 524288)
            return metrics;
        std::vector<double> faceSpanY(native.faces.count, 0.0);
        std::vector<int> edgeToFace(native.edges.count, -1);
        for(int i = 0; i < native.faces.count; ++i)
        {
            const Face& f = native.faces.data[i];
            if(f.edgeCount < 3 || f.edgeCount > 64 || f.startEdge < 0 || f.startEdge > native.edges.count - f.edgeCount)
                return metrics;
            double minY = DBL_MAX, maxY = -DBL_MAX;
            for(int j = 0; j < f.edgeCount; ++j)
            {
                const int ei = f.startEdge + j;
                const Edge& edge = native.edges.data[ei];
                if(!Index(edge.a, native.vertices.count) || !Index(edge.b, native.vertices.count))
                    return metrics;
                edgeToFace[ei] = i;
                const double y = Position(native.vertices.data[edge.a]).y * 10.0;
                if(y < minY) minY = y;
                if(y > maxY) maxY = y;
            }
            if(minY <= maxY) faceSpanY[i] = maxY - minY;
        }
        std::vector<PruneCandidate> candidates;
        for(int ei = 0; ei < native.edges.count; ++ei)
        {
            const Edge& edge = native.edges.data[ei];
            if(edge.oppositeFace < 0 || edge.oppositeEdge < 0 || ei >= edge.oppositeEdge) continue;
            const int f1 = edgeToFace[ei];
            const int f2 = edge.oppositeFace;
            if(f1 < 0 || !Index(f2, native.faces.count) || !Index(edge.oppositeEdge, native.edges.count)) continue;
            if(edgeToFace[edge.oppositeEdge] != f2) continue;
            const Edge& opp = native.edges.data[edge.oppositeEdge];
            if(opp.oppositeFace != f1 || opp.oppositeEdge != ei) continue;
            if(!Index(edge.a, native.vertices.count) || !Index(edge.b, native.vertices.count) ||
                !Index(opp.a, native.vertices.count) || !Index(opp.b, native.vertices.count)) continue;
            const double dy1 = fabs(Position(native.vertices.data[edge.a]).y - Position(native.vertices.data[opp.b]).y) * 10.0;
            const double dy2 = fabs(Position(native.vertices.data[edge.b]).y - Position(native.vertices.data[opp.a]).y) * 10.0;
            const double maxDy = (std::max)(dy1, dy2);
            const double maxSpan = (std::max)(faceSpanY[f1], faceSpanY[f2]);
            if(maxDy >= minVerticalGapWorld && maxSpan >= minSlopedFaceSpanWorld)
            {
                PruneCandidate c;
                c.maxDy = maxDy;
                c.edge = ei;
                c.oppEdge = edge.oppositeEdge;
                c.faceA = f1;
                c.faceB = f2;
                candidates.push_back(c);
            }
        }
        std::sort(candidates.begin(), candidates.end(), PruneCandidateOrder());
        metrics.candidates = candidates.size();
        Edge* mutableEdges = const_cast<Edge*>(native.edges.data);
        for(size_t i = 0; i < candidates.size(); ++i)
        {
            const PruneCandidate& c = candidates[i];
            if(FacesConnectedWithout(native, c.faceA, c.faceB, c.edge, c.oppEdge))
            {
                mutableEdges[c.edge].oppositeEdge = -1;
                mutableEdges[c.edge].oppositeFace = -1;
                mutableEdges[c.oppEdge].oppositeEdge = -1;
                mutableEdges[c.oppEdge].oppositeFace = -1;
                ++metrics.pruned;
            }
        }
        return metrics;
    }
    struct Polygon
    {
        std::vector<Vector> vertices;
        std::vector<int> neighbours;
    };
    struct Mesh { std::vector<Polygon> polygons; };
    struct LinkMetrics
    {
        size_t directedLinks, splitVertexLinks;
        double maxHorizontalGap, maxVerticalGap; // world units; diagnostics only
        LinkMetrics() : directedLinks(0),splitVertexLinks(0),maxHorizontalGap(0),maxVerticalGap(0) {}
    };
    struct Result
    {
        bool valid, topologyVerified;
        size_t covered, components;
        std::vector<int> faces, groups;
        Result() : valid(false), topologyVerified(false), covered(0), components(0) {}
        bool complete() const { return valid && topologyVerified && !faces.empty() && covered==faces.size() && components==1; }
    };
    inline bool Reject(std::string* error,const char* reason,int face=-1,int edge=-1,
        const DeckGeometryDiagnostics::Edge* data=NULL)
    {
        if(error)
        {
            std::ostringstream text; text<<reason<<" face="<<face<<" edge="<<edge;
            if(data) text<<" a="<<data->a<<" b="<<data->b<<" oppositeEdge="<<data->oppositeEdge
                <<" oppositeFace="<<data->oppositeFace<<" flags="<<data->flags<<" userCost="<<data->userCost;
            *error=text.str();
        }
        return false;
    }
    // Surface coverage can be measured even when adjacency is not understood.
    // This copy never invents neighbours or certifies a path.
    inline bool CopyGeometry(const DeckGeometryDiagnostics::Mesh& native,const Vector& origin,Mesh& out,std::string* error=NULL)
    {
        using namespace DeckGeometryDiagnostics;
        out.polygons.clear();
        if(error) error->clear();
        if(!origin.finite() || !Valid(native.vertices) || !Valid(native.faces) || !Valid(native.edges) ||
            native.vertices.count>131072 || native.faces.count>65536 || native.edges.count>524288)
            return Reject(error,"array-or-origin");
        Mesh candidate;
        candidate.polygons.resize(native.faces.count);
        for(int i=0;i<native.faces.count;++i)
        {
            const Face& f=native.faces.data[i];
            if(f.edgeCount<3 || f.edgeCount>64 || f.startEdge<0 || f.startEdge>native.edges.count-f.edgeCount)
                return Reject(error,"face-edge-range",i);
            Polygon& p=candidate.polygons[i];
            for(int j=0;j<f.edgeCount;++j)
            {
                const Edge& edge=native.edges.data[f.startEdge+j];
                if(!Index(edge.a,native.vertices.count) || !Index(edge.b,native.vertices.count))
                    return Reject(error,"vertex-index",i,f.startEdge+j,&edge);
                const Vector v=Position(native.vertices.data[edge.a])*10.0+origin;
                if(!v.finite()) return Reject(error,"nonfinite-vertex",i,f.startEdge+j,&edge);
                // Reject a broken loop instead of inventing a triangle across it.
                if(edge.b!=native.edges.data[f.startEdge+(j+1)%f.edgeCount].a)
                    return Reject(error,"polygon-loop",i,f.startEdge+j,&edge);
                p.vertices.push_back(v);
            }
        }
        out.polygons.swap(candidate.polygons); return true;
    }
    inline bool Copy(const DeckGeometryDiagnostics::Mesh& native,const Vector& origin,Mesh& out,std::string* error=NULL,LinkMetrics* metrics=NULL)
    {
        using namespace DeckGeometryDiagnostics;
        out.polygons.clear();
        if(metrics) *metrics=LinkMetrics();
        Mesh candidate;
        LinkMetrics links;
        if(!CopyGeometry(native,origin,candidate,error)) return false;
        for(int i=0;i<native.faces.count;++i)
        {
            const Face& f=native.faces.data[i];
            Polygon& p=candidate.polygons[i];
            for(int j=0;j<f.edgeCount;++j)
            {
                const Edge& edge=native.edges.data[f.startEdge+j];
                if(edge.oppositeFace==-1 && edge.oppositeEdge==-1) continue;
                // No stitching or external mesh keys are expected in this copy.
                if(!Index(edge.oppositeFace,native.faces.count) || !Index(edge.oppositeEdge,native.edges.count))
                    return Reject(error,"opposite-index-or-external-key",i,f.startEdge+j,&edge);
                const Face& other=native.faces.data[edge.oppositeFace];
                if(other.edgeCount<3 || other.edgeCount>64 || other.startEdge<0 ||
                    other.startEdge>native.edges.count-other.edgeCount || edge.oppositeEdge<other.startEdge ||
                    edge.oppositeEdge>=other.startEdge+other.edgeCount)
                    return Reject(error,"opposite-face-range",i,f.startEdge+j,&edge);
                const Edge& reverse=native.edges.data[edge.oppositeEdge];
                if(reverse.oppositeFace!=i || reverse.oppositeEdge!=f.startEdge+j)
                    return Reject(error,"nonreciprocal-link",i,f.startEdge+j,&edge);
                // Native opposite-edge references define the portal. Generated
                // step/seam portals can have separate endpoint vertices, with
                // slightly different positions/heights. Vertex identity is not
                // a prerequisite for an explicitly reciprocal native link.
                ++links.directedLinks;
                if(reverse.a!=edge.b || reverse.b!=edge.a)
                {
                    ++links.splitVertexLinks;
                    const Vector deltaA=(Position(native.vertices.data[edge.a])-Position(native.vertices.data[reverse.b]))*10.0;
                    const Vector deltaB=(Position(native.vertices.data[edge.b])-Position(native.vertices.data[reverse.a]))*10.0;
                    links.maxHorizontalGap=(std::max)(links.maxHorizontalGap,(std::max)(
                        sqrt(deltaA.x*deltaA.x+deltaA.z*deltaA.z),sqrt(deltaB.x*deltaB.x+deltaB.z*deltaB.z)));
                    links.maxVerticalGap=(std::max)(links.maxVerticalGap,(std::max)(fabs(deltaA.y),fabs(deltaB.y)));
                }
                p.neighbours.push_back(edge.oppositeFace);
            }
        }
        out.polygons.swap(candidate.polygons); if(metrics) *metrics=links; return true;
    }
    // Called only after readable-span checks at the native boundary. Keep this
    // bounded, and preserve every field even when the strict parser rejects it.
    inline bool Snapshot(const DeckGeometryDiagnostics::Mesh& native,const Vector& origin,std::ostream& out)
    {
        using namespace DeckGeometryDiagnostics;
        if(!Valid(native.vertices) || !Valid(native.faces) || !Valid(native.edges)) return false;
        const int nv=(std::min)(native.vertices.count,4096),nf=(std::min)(native.faces.count,2048),ne=(std::min)(native.edges.count,16384);
        const bool full=nv==native.vertices.count && nf==native.faces.count && ne==native.edges.count;
        out<<std::setprecision(9)<<"# raw_snapshot full="<<full<<" vertices="<<native.vertices.count
            <<" faces="<<native.faces.count<<" edges="<<native.edges.count<<" strides=16,16,20\n"
            <<"# raw_origin "<<origin.x<<' '<<origin.y<<' '<<origin.z<<"\n";
        for(int i=0;i<nv;++i)
        {
            const Point4& p=native.vertices.data[i];
            out<<"# raw_vertex "<<i; for(int k=0;k<4;++k) out<<' '<<p.values[k]; out<<"\n";
        }
        for(int i=0;i<nf;++i)
        {
            const Face& f=native.faces.data[i];
            out<<"# raw_face "<<i<<' '<<f.startEdge<<' '<<f.startUserEdge<<' '<<f.edgeCount<<' '<<f.userEdgeCount<<' '<<f.cluster<<"\n";
        }
        for(int i=0;i<ne;++i)
        {
            const Edge& e=native.edges.data[i];
            out<<"# raw_edge "<<i<<' '<<e.a<<' '<<e.b<<' '<<e.oppositeEdge<<' '<<e.oppositeFace<<' '<<e.flags<<' '<<e.userCost<<"\n";
        }
        return full;
    }
    inline int Locate(const Mesh& mesh,const Vector& p)
    {
        if(!p.finite()) return -1;
        double best=2.000001; int found=-1;
        for(size_t i=0;i<mesh.polygons.size();++i)
        {
            const Polygon& f=mesh.polygons[i];
            DeckGeometryDiagnostics::Sample sample;
            for(size_t j=1;j+1<f.vertices.size();++j)
                DeckGeometryDiagnostics::Accumulate(f.vertices[0],f.vertices[j],f.vertices[j+1],p,0,sample);
            if(sample.intersections && sample.gap<best) { best=sample.gap; found=static_cast<int>(i); }
        }
        return found;
    }
    // Fixed deck probes may be inside a building cutout. Only replace a
    // missing probe near a completed structure, on the same level and within
    // a bounded radius. Always re-run full topology and path tests.
    struct Footprint
    {
        Vector center,half;
        Footprint(const Vector& c,const Vector& h):center(c),half(h) {}
        bool contains(const Vector& p) const
        {
            return fabs(p.x-center.x)<=half.x+3 && fabs(p.z-center.z)<=half.z+3 &&
                p.y>=center.y-half.y-6 && p.y<=center.y+half.y+3;
        }
    };
    inline bool OpenDeckPoint(const Mesh& mesh,const Vector& p,double clearance)
    {
        if(Locate(mesh,p)<0) return false;
        const Vector x(clearance,0,0),z(0,0,clearance);
        return Locate(mesh,p+x)>=0 && Locate(mesh,p-x)>=0 && Locate(mesh,p+z)>=0 && Locate(mesh,p-z)>=0;
    }
    inline size_t ResampleOccupied(const Mesh& mesh,const std::vector<Footprint>& buildings,
        std::vector<Vector>& points,const Result& initial,bool sky=false)
    {
        if(!initial.valid || !initial.topologyVerified || initial.components!=1 || initial.complete() ||
            initial.faces.size()!=points.size() || buildings.empty() || initial.covered<2 ||
            mesh.polygons.size()>65536) return 0;
        size_t changed=0, budget=1024;
        const std::vector<Vector> original=points;
        for(size_t i=0;i<points.size() && budget;++i)
        {
            if(initial.faces[i]>=0) continue;
            const Vector p=original[i];
            bool occupied=false;
            for(size_t j=0;j<buildings.size();++j)
                if(buildings[j].contains(p)) { occupied=true;break; }
            if(!occupied) continue;
            double radius=sky?184.0:128.0;
            for(size_t j=0;j<original.size();++j) if(i!=j)
            {
                const Vector d=original[j]-p;
                radius=(std::min)(radius,(sky?0.80:0.46)*sqrt(d.x*d.x+d.z*d.z));
            }
            const double step=(std::max)(2.0,radius/16);
            bool found=false;
            for(int ring=1;ring<=16 && !found && ring*step<=radius+0.001;++ring)
            {
                for(int dir=0;dir<16 && budget;++dir)
                {
                    --budget;
                    const double angle=dir*0.392699081698724;
                    const Vector q=p+Vector(cos(angle)*ring*step,0,sin(angle)*ring*step);
                    if(sky)
                    {
                        bool duplicate=false;
                        for(size_t j=0;j<points.size();++j) if(j!=i && (q-points[j]).dot(q-points[j])<36.0*36.0)
                        { duplicate=true;break; }
                        if(duplicate) continue;
                    }
                    if(!OpenDeckPoint(mesh,q,(std::min)(4.0,step))) continue;
                    points[i]=q; ++changed;found=true;break;
                }
            }
        }
        return changed;
    }
    inline Result Analyse(const Mesh& mesh,const std::vector<Vector>& samples,bool topologyVerified=true)
    {
        Result out;
        if(mesh.polygons.empty() || mesh.polygons.size()>65536 || samples.size()>32) return out;
        std::vector<int> groups(mesh.polygons.size(),-1);
        int group=0;
        for(size_t i=0;topologyVerified && i<groups.size();++i)
        {
            if(groups[i]>=0) continue;
            std::queue<int> visit; visit.push(static_cast<int>(i)); groups[i]=group;
            while(!visit.empty())
            {
                const int f=visit.front(); visit.pop();
                const std::vector<int>& next=mesh.polygons[f].neighbours;
                for(size_t j=0;j<next.size();++j)
                {
                    const int n=next[j];
                    if(n<0 || static_cast<size_t>(n)>=groups.size()) return out;
                    if(groups[n]<0) { groups[n]=group; visit.push(n); }
                }
            }
            ++group;
        }
        std::set<int> used;
        for(size_t i=0;i<samples.size();++i)
        {
            const int f=Locate(mesh,samples[i]); out.faces.push_back(f);
            const int g=f<0?-1:groups[f]; out.groups.push_back(g);
            if(f>=0) { ++out.covered; if(g>=0) used.insert(g); }
        }
        out.components=used.size(); out.topologyVerified=topologyVerified; out.valid=true; return out;
    }
    inline bool ComputeFaceComponents(const Mesh& mesh,std::vector<int>& outComponents)
    {
        outComponents.clear();
        if(mesh.polygons.empty() || mesh.polygons.size()>65536) return false;
        std::vector<int> groups(mesh.polygons.size(),-1);
        int group=0;
        for(size_t i=0;i<groups.size();++i)
        {
            if(groups[i]>=0) continue;
            std::queue<int> visit; visit.push(static_cast<int>(i)); groups[i]=group;
            while(!visit.empty())
            {
                const int f=visit.front(); visit.pop();
                const std::vector<int>& next=mesh.polygons[f].neighbours;
                for(size_t j=0;j<next.size();++j)
                {
                    const int n=next[j];
                    if(n<0 || static_cast<size_t>(n)>=groups.size()) return false;
                    if(groups[n]<0) { groups[n]=group; visit.push(n); }
                }
            }
            ++group;
        }
        outComponents.swap(groups);
        return true;
    }
    inline size_t PruneBuildingPartitionedProbes(
        const Mesh& mesh,
        const std::vector<Footprint>& buildings,
        std::vector<Vector>& points,
        std::vector<int>* cells,
        const Result& initial,
        size_t* outPrimaryFaces=NULL,
        int* outPrimaryGroup=NULL)
    {
        if(!initial.valid || !initial.topologyVerified || initial.complete() || buildings.empty() ||
            initial.faces.size()!=points.size() || initial.groups.size()!=points.size() ||
            (cells && cells->size()!=points.size()) || mesh.polygons.empty() || mesh.polygons.size()>65536)
            return 0;
        std::vector<int> groups(mesh.polygons.size(),-1);
        std::vector<size_t> compPolyCount;
        int group=0;
        for(size_t i=0;i<groups.size();++i)
        {
            if(groups[i]>=0) continue;
            size_t faceCount=0;
            std::queue<int> visit; visit.push(static_cast<int>(i)); groups[i]=group;
            while(!visit.empty())
            {
                const int f=visit.front(); visit.pop();
                ++faceCount;
                const std::vector<int>& next=mesh.polygons[f].neighbours;
                for(size_t j=0;j<next.size();++j)
                {
                    const int n=next[j];
                    if(n<0 || static_cast<size_t>(n)>=groups.size()) return 0;
                    if(groups[n]<0) { groups[n]=group; visit.push(n); }
                }
            }
            compPolyCount.push_back(faceCount);
            ++group;
        }
        if(compPolyCount.empty()) return 0;
        std::vector<size_t> compSampleCount(compPolyCount.size(),0);
        for(size_t i=0;i<points.size();++i)
        {
            const int f=initial.faces[i];
            if(f<0 || static_cast<size_t>(f)>=groups.size()) continue;
            const int g=groups[f];
            if(g>=0 && static_cast<size_t>(g)<compSampleCount.size()) ++compSampleCount[g];
        }
        int primaryGroup=-1;
        for(size_t g=0;g<compPolyCount.size();++g)
        {
            if(!compSampleCount[g]) continue;
            if(primaryGroup<0 || compSampleCount[g]>compSampleCount[primaryGroup] ||
                (compSampleCount[g]==compSampleCount[primaryGroup] && compPolyCount[g]>compPolyCount[primaryGroup]))
                primaryGroup=static_cast<int>(g);
        }
        if(primaryGroup<0) return 0;
        const size_t primarySamples=compSampleCount[primaryGroup];
        const size_t primaryFaces=compPolyCount[primaryGroup];
        if(primarySamples<4 || primaryFaces*2<mesh.polygons.size()) return 0;
        for(size_t i=0;i<points.size();++i)
        {
            const int f=initial.faces[i];
            if(f<0 || static_cast<size_t>(f)>=groups.size()) continue;
            const int g=groups[f];
            if(g!=primaryGroup && g>=0 && static_cast<size_t>(g)<compPolyCount.size() &&
                compPolyCount[g]*3>primaryFaces)
                return 0;
        }
        std::vector<Vector> keptPoints;
        std::vector<int> keptCells;
        for(size_t i=0;i<points.size();++i)
        {
            const int f=initial.faces[i];
            if(f>=0 && static_cast<size_t>(f)<groups.size() && groups[f]==primaryGroup)
            {
                keptPoints.push_back(points[i]);
                if(cells) keptCells.push_back((*cells)[i]);
            }
        }
        if(keptPoints.size()<=points.size() && keptPoints.size()==points.size()) return 0;
        const size_t dropped=points.size()-keptPoints.size();
        points.swap(keptPoints);
        if(cells) cells->swap(keptCells);
        if(outPrimaryFaces) *outPrimaryFaces=primaryFaces;
        if(outPrimaryGroup) *outPrimaryGroup=primaryGroup;
        return dropped;
    }
}
