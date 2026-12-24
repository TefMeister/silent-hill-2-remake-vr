// objmesh_test.cpp -- the OBJ reader (src/objmesh.h; SH2-107 part 3). Run by tests/run.sh. No game.
// Two halves: small texts written here (what the reader must make of them), and the stand-in revolver's real part
// files (recon/2026-12-22g-new-weapons-part-3/revolver), which must read whole and face the right way.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/objmesh.h"

using namespace sh2vr::objmesh;

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

// a 2 cm cube around the middle, written the way the Blender script writes: y already turned over, so each face's
// corners run CLOCKWISE seen from outside; one normal per face
static const char* CUBE =
    "v -1 -1 -1\nv 1 -1 -1\nv 1 1 -1\nv -1 1 -1\nv -1 -1 1\nv 1 -1 1\nv 1 1 1\nv -1 1 1\n"
    "vn 0 0 -1\nvn 0 0 1\nvn 0 -1 0\nvn 0 1 0\nvn -1 0 0\nvn 1 0 0\n"
    "f 1//1 2//1 3//1 4//1\n"      // bottom, seen from below: clockwise
    "f 5//2 8//2 7//2 6//2\n"      // top
    "f 1//3 5//3 6//3 2//3\n"      // y = -1
    "f 4//4 3//4 7//4 8//4\n"      // y = +1
    "f 1//5 4//5 8//5 5//5\n"      // x = -1
    "f 2//6 6//6 7//6 3//6\n";     // x = +1

int main() {
    Mesh m; std::string err;
    // the cube: 6 faces of 4 corners -> 24 corner kinds, 12 triangles, all facing as their normals say
    check(parse(CUBE, m, err), "the cube reads");
    check(m.pos.size() == 24 && m.nrm.size() == 24 && m.tri.size() == 36 && m.uv.empty() && m.faces == 6, "24 corners, 12 triangles, no picture coordinates");
    { int f = 0, b = 0; facing(m, f, b); check(f == 12 && b == 0, "the cube's triangles all face out (clockwise = front)"); }
    check(near(m.lo.x, -1) && near(m.hi.z, 1), "the box around it");
    // flip turns every triangle over: now all face the other way than their normals
    check(parse(CUBE, m, err, 1.0, true), "the cube reads flipped");
    { int f = 0, b = 0; facing(m, f, b); check(f == 0 && b == 12, "flip turns every triangle over"); }
    // scale multiplies the places, not the normals
    check(parse(CUBE, m, err, 2.5) && near(m.hi.x, 2.5) && near(m.nrm[0].z, -1), "scale multiplies places only");
    // no normals in the file: each triangle gets its own flat one, facing its front
    check(parse("v 0 0 0\nv 0 1 0\nv 1 0 0\nf 1 2 3\n", m, err) && m.pos.size() == 3, "a bare triangle reads");
    check(near(m.nrm[0].z, 1.0) && near(m.nrm[2].z, 1.0), "a corner without a normal gets the triangle's front (clockwise seen from +z)");
    { int f = 0, b = 0; facing(m, f, b); check(f == 1 && b == 0, "and it faces that way"); }
    // picture coordinates: v is turned over; corners as v/vt and v/vt/vn; negative numbers count from the end; CRLF
    check(parse("v 0 0 0\r\nv 0 1 0\r\nv 1 0 0\r\nvt 0.25 0.75\r\nvt 1 1\r\nvt 0 0\r\nvn 0 0 1\r\nf -3/1/1 -2/2/1 -1/3/1\r\n", m, err), "v/vt/vn with negative numbers and CRLF reads");
    check(m.uv.size() == 3 && near(m.uv[0].x, 0.25) && near(m.uv[0].y, 0.25) && near(m.uv[1].y, 0.0), "the picture coordinate's v is turned over");
    // a shared corner (same place, same normal) is one entry; a five-corner face is a fan of three triangles
    check(parse("v 0 0 0\nv 0 1 0\nv 1 1 0\nv 2 0.5 0\nv 1 0 0\nvn 0 0 1\nf 1//1 2//1 3//1 4//1 5//1\n", m, err) && m.pos.size() == 5 && m.tri.size() == 9, "a five-corner face: 5 corners, 3 triangles");
    // what must be refused or skipped
    check(!parse("", m, err) && !err.empty(), "an empty text is refused");
    check(!parse("v 0 0 0\nv 1 0 0\n", m, err), "places without faces are refused");
    check(parse("v 0 0 0\nv 0 1 0\nv 1 0 0\nf 1 2 9\nf 1 2 3\n", m, err) && m.tri.size() == 3 && m.skipped == 1, "a face naming a corner that is not there is skipped, the rest reads");

    // the tangents (2026-12-24): a square seen from +z, clockwise. In the file v counts from the bottom; the picture's u runs along +x,
    // its (engine) v along -y or +y, so the second one is the mirrored layout
    {
        const char* SQUARE = "v 0 0 0\nv 0 1 0\nv 1 1 0\nv 1 0 0\nvn 0 0 1\n%s f 1/1/1 4/4/1 3/3/1 2/2/1\n";
        char text[400];
        std::snprintf(text, sizeof text, SQUARE, "vt 0 0\nvt 0 1\nvt 1 1\nvt 1 0\n");
        check(parse(text, m, err) && m.uv.size() == 4, "a square with a picture layout reads");
        auto t = tangents(m);
        check(t.size() == 4 && near(t[0].x.x, 1) && near(t[0].x.y, 0) && near(t[0].x.z, 0), "u runs along +x");
        check(t[0].flip && t[2].flip, "the engine's v runs along -y there: against cross(normal, u)");
        std::snprintf(text, sizeof text, SQUARE, "vt 0 1\nvt 0 0\nvt 1 0\nvt 1 1\n");
        check(parse(text, m, err), "the mirrored layout reads");
        t = tangents(m);
        check(near(t[1].x.x, 1) && !t[1].flip, "mirrored: v runs along +y, no flip");
        std::snprintf(text, sizeof text, SQUARE, "vt 0 0\nvt 0 0\nvt 0 0\nvt 0 0\n");
        check(parse(text, m, err), "a layout with no room reads");
        t = tangents(m);
        check(near(dot(t[0].x, m.nrm[0]), 0) && near(dot(t[0].x, t[0].x), 1), "no room in the picture: still a direction on the surface");
        check(parse(CUBE, m, err) && tangents(m).empty(), "no layout, no tangents");
    }

    // the real files: every part of the stand-in revolver reads, faces out, and sits inside a sane box around its pivot
    std::string here = __FILE__;
    here = here.substr(0, here.find_last_of("/\\"));
    const std::string dir = here + "/../../recon/2026-12-22g-new-weapons-part-3/revolver/sh2vr_newgun/";
    const char* names[] = {"frame", "grip", "barrel", "crane", "drum", "hammer", "trigger"};
    int read = 0, tris = 0;
    for (const char* n : names) {
        std::ifstream f(dir + n + ".obj", std::ios::binary);
        if (!f) continue;
        const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const bool ok = parse(text, m, err);
        int fr = 0, bk = 0;
        if (ok) facing(m, fr, bk);
        const double reach = ok ? std::fmax(std::fmax(m.hi.x - m.lo.x, m.hi.y - m.lo.y), m.hi.z - m.lo.z) : 0;
        std::printf("   %-8s %5zu corners %4zu triangles, %d out / %d in, biggest side %.1f cm\n", n, m.pos.size(), m.tri.size() / 3, fr, bk, reach);
        check(ok && m.skipped == 0, "a real part reads whole");
        check(ok && bk == 0 && fr > 0, "a real part's triangles all face out");
        check(ok && reach > 0.3 && reach < 15.0, "a real part is gun-sized (cm)");
        ++read; tris += fr;
    }
    if (read == 0) std::printf("   (the revolver's part files were not found beside the test: that half skipped)\n");
    else check(read == 7, "all seven parts are there");

    std::printf("objmesh: %d passed, %d failed (%d real part(s), %d triangles)\n", g_pass, g_fail, read, tris);
    return g_fail == 0 ? 0 : 1;
}
