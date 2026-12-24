import sys
import math
from pathlib import Path
from xml.etree import ElementTree

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
import build_sky_hull_mesh as hull
import sky_gun_decks as guns
import build_flat_deck_model as flat


def collision_meshes():
    for filename in ("SkyFortress_1000x1200_COL.xml", "FBSkyLowerGallery_COL.xml"):
        tree = ElementTree.parse(hull.SKY_DIR / filename)
        for mesh in tree.iter("NxTriangleMeshDesc"):
            data = mesh.find("NxSimpleTriangleMesh")
            values = iter(map(float, data.findtext("points").split()))
            points = [(x, z, -y) for x, y, z in zip(values, values, values)]
            idx = iter(map(int, data.findtext("triangles").split()))
            yield mesh.get("id"), [tuple(points[i] for i in face) for face in zip(idx, idx, idx)]


def clear(tri, x, y, z, slope, depth=8):
    # Bound the entire triangle against a solid cone. Subdivide ambiguous
    # bounds, treating any unresolved overlap as obstruction.
    xs, ys, zs = zip(*tri)
    drop = y - min(ys)
    if drop < 0:
        return True
    dx = max(min(xs)-x, x-max(xs), 0)
    dz = max(min(zs)-z, z-max(zs), 0)
    if dx*dx + dz*dz > (drop*slope)**2:
        return True
    if not depth:
        return False
    a, b, c = tri
    ab, bc, ca = [tuple((u+v)/2 for u, v in zip(p, q)) for p, q in ((a,b),(b,c),(c,a))]
    return all(clear(t, x, y, z, slope, depth-1) for t in
               ((a,ab,ca), (b,bc,ab), (c,ca,bc), (ab,bc,ca)))


def intersects(face, start, end):
    # Two-sided segment vs triangle, including the face edges.
    a,b,c = face
    e,f = flat.sub(b,a),flat.sub(c,a)
    v,t = flat.sub(end,start),flat.sub(start,a)
    k,m = flat.cross(v,f),flat.cross(t,e)
    den = flat.dot(k,e)
    if abs(den)<1e-9:
        return False
    u,w = flat.dot(t,k)/den,flat.dot(m,v)/den
    return u>=-1e-7 and w>=-1e-7 and u+w<=1.0000001 and 0<flat.dot(m,f)/den<1


def check_brackets():
    # Generate only the decorative parts. Keep them behind the axis and
    # inside the slab's vertical envelope apart from the small rivet heads.
    assert len(guns.SOCKETS)==8
    for name, x, root, y, d in guns.SOCKETS:
        hull.parts.clear()
        hull.gun_mount_brackets(x,root,y,d)
        assert set(hull.parts) == {"LowerGallery", "LowerAccent", "LowerCopper"}
        z = root+d*guns.MOUNT
        for group, faces in hull.parts.items():
            for face in faces:
                tri = face[:3]
                assert all(y-guns.THICKNESS <= b <= y+.21 and (z-c)*d>=1.3
                           for a,b,c in tri), (name,group,tri)
                assert min(a for a,b,c in tri)>x+1.45 or max(a for a,b,c in tri)<x-1.45
                assert clear(tri,x,y+1.1,z,math.tan(math.radians(30))), (name,group,tri)
        for side in (-1,1):
            web = [(a,b,c) for f in hull.parts["LowerGallery"] for a,b,c in f[:3]
                   if (a-x)*side>0 and b<y-.5]
            assert min((z-c)*d for a,b,c in web) < 2 and max((z-c)*d for a,b,c in web) > 7
    print("PASS eight visual brackets: open slot, arm reach, depth and cone clearance")


def check_rails():
    for name, x, root, y, d in guns.DECKS:
        if d<0:
            continue
        hull.parts.clear()
        hull.bow_gun_rails(x,root,y)
        side = math.copysign(1,x)
        for group, faces in hull.parts.items():
            for face in faces:
                # Keep each entire triangle outside both 16-unit approach lanes.
                us = [(a-x)*side for a,b,c in face[:3]]
                assert min(us)>guns.SPACING+8.26 or max(us)<-8.26, (name,group,face)
                assert all(c<root+guns.MOUNT and b>=y for a,b,c in face[:3])
        for group, height in (("LowerAccent",14), ("LowerCopper",7)):
            for edge in (-1,1):
                rail = [(b,c) for f in hull.parts[group] for a,b,c in f[:3]
                        if (a-x)*side*edge>0 and abs(b-y-height)<1]
                assert min(c for b,c in rail)<=guns.BOW_LANDING and max(c for b,c in rail)>=root+45
    print("PASS both bow railings, open twin approach lanes and stair connections")


def run():
    check_brackets()
    check_rails()
    geometry = hull.generate()
    meshes = dict(collision_meshes())
    for name in (hull.H, hull.I, hull.R, hull.SC, hull.SH, hull.PA, hull.C,
                 "LowerGallery", "LowerCopper", "LowerAccent"):
        meshes[name] = [t[:3] for t in geometry[name]]
    meshes["Deck"] = [t[:3] for t in flat.build_sky_fortress_visual_deck_geometry()]
    for name, x, root, y, d in guns.DECKS:
        tris = hull.gun_deck_tris(x, root, y, d)
        assert meshes[name] == [t[:3] for t in tris], name
        assert all(t in geometry["LowerGallery"] for t in tris), name
        # A full, level approach strip on the wing, and a shared seam
        # with the corresponding floor in the shipped collision file.
        parent = "LowerGallery_Deck" if d < 0 else name+"_stair"
        if d>0:
            stairs = hull.bow_stair_tris(x, root, y)
            assert all(t[:3] in meshes[parent] for t in stairs)
            for deck in ("SkyFortress_Hull", "Deck", parent):
                assert any({(x+u,guns.ENTRY_Y,guns.BOW_ENTRY) for u in (-guns.STAIR_HALF,guns.STAIR_HALF)}
                           <= set(face) for face in meshes[deck]), (name, deck, "entry")
            # No upper deck or armor can bridge the new cut, even invisibly.
            for deck in ("SkyFortress_Hull", "Deck", hull.H, hull.I, hull.R, hull.SH):
                for face in meshes[deck]:
                    xs, ys, zs = zip(*face)
                    assert (max(xs)<=x-guns.STAIR_HALF or min(xs)>=x+guns.STAIR_HALF or
                            max(zs)<=guns.BOW_ENTRY or min(zs)>=root+12 or
                            max(ys)<=y-5 or min(ys)>60), (name,deck,face)
        for deck, inward in ((parent, -1), (name, 1)):
            for offset in (-7, 0, 7):
                def joins(face):
                    edge = [p[0] for p in face if p[1] == y and p[2] == root]
                    return (len(edge) == 2 and min(edge) <= x+offset <= max(edge) and
                            all(p[1] >= y for p in face) and
                            any((p[2]-root)*d*inward > 0 for p in face))
                assert any(joins(face) for face in meshes[deck]), (name, deck, offset)
        assert all((x+u, y, root+d*guns.CENTER) in {p for t in meshes[name] for p in t}
                   for u in ((-guns.NOTCH, guns.NOTCH) if d<0 else
                             (math.copysign(guns.NOTCH,x), -math.copysign(guns.CUT_START,x))))
        vertices = {p for t in meshes[name] for p in t}
        assert all((x+math.copysign(guns.SPACING+u,x), y, root+d*guns.CENTER+(guns.BOW_STAGGER if d>0 else 0)) in vertices
                   for u in (-guns.NOTCH, guns.NOTCH))
    for name, x, root, y, d in guns.SOCKETS:
        # The reference MkII's station and its full-width approach must
        # clear both side edges and the shallowest part of the cutout.
        gunner = guns.OPERATOR_DEPTH
        assert math.isclose(guns.MOUNT_LIFT + guns.OPERATOR[1]*math.cos(guns.PITCH)
                            - guns.OPERATOR[2]*math.sin(guns.PITCH), 0, abs_tol=1e-5)
        # The offsets are shared by the tested MkII and multi-barrel models.
        pivot = (x, y+guns.MOUNT_LIFT+13.683*math.cos(guns.PITCH)-.296*math.sin(guns.PITCH),
                 root+d*(guns.MOUNT+13.683*math.sin(guns.PITCH)+.296*math.cos(guns.PITCH)))
        assert gunner > 8 and gunner + 8 <= guns.CENTER
        assert guns.HALF_WIDTH >= abs(abs(x)-guns.OFFSET) + 0.256218 + 8
        assert guns.MOUNT > guns.TIP
        for group, faces in meshes.items():
            for tri in faces:
                assert clear(tri, x, y+guns.MOUNT_LIFT, root+d*guns.MOUNT, math.tan(math.radians(30))), (name, group, tri)
                if min(p[1] for p in tri) <= pivot[1] and max(d*p[2] for p in tri) >= d*root:
                    for target in ((x,-360,root+d*gunner), (x,pivot[1],pivot[2]+d*600)):
                        assert not intersects(tri,pivot,target), (name,group,target,tri)
                if d>0 and min(p[1] for p in tri)<=y+13.1 and max(p[2] for p in tri)>=453:
                    # Sample two muzzle heights and several points below the opposite bow.
                    for start in ((x,y+guns.MOUNT_LIFT,root+guns.MOUNT),pivot):
                        for other in (guns.OFFSET,guns.OFFSET+guns.SPACING):
                            for retreat in (0,120,240):
                                end = (math.copysign(other,-x),-360,start[2]-retreat)
                                assert not intersects(tri,start,end), (name,group,start,end,tri)
        print("PASS", name, "seam, visual/collision agreement, 30-degree half-angle below socket",
              "and sampled crossfire" if d>0 else "")


if __name__ == "__main__":
    run()
