// objmesh.h -- a small reader for Wavefront OBJ text (2026-12-22, SH2-107 part 3: a gun's parts from mesh files).
// Pure text in, plain lists out: no game, no engine, so tests/objmesh_test.cpp runs it alone.
//
// What it reads: v, vn, vt and f lines (corners as v, v/vt, v//vn or v/vt/vn; negative numbers count from the end;
// a face of more than three corners is cut into a fan). Everything else (o, g, s, usemtl, mtllib, comments) is skipped.
//
// What comes out is ready for the engine's ProceduralMeshComponent.CreateMeshSection: one entry per different corner
// (place + normal + picture coordinate), and three numbers per triangle.
//
// THE FILE'S CONVENTION (what dev-archive/tools/blender/revolver_standin.py writes, and what a bought model is brought
// to before it is used): the numbers are already in the GUN'S OWN FRAME of the game, in centimetres: x forward (to the
// muzzle), y to the RIGHT, z up (Unreal's left-handed frame), each part around its own pivot. A model made in Blender
// (right-handed) has its y turned over on the way out, which also turns every triangle's order over; so in the file a
// triangle's corners run CLOCKWISE seen from its front, which is what the engine draws as the front. `flip` turns the
// order over for a file that was written the other way (a face that shows from the inside only).
// A corner without a normal gets its triangle's own flat one. The picture coordinate's v is turned over (OBJ counts
// from the bottom, the engine from the top).
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace sh2vr::objmesh {

struct V3 { double x = 0, y = 0, z = 0; };
struct V2 { double x = 0, y = 0; };

struct Mesh {
    std::vector<V3> pos, nrm;      // one per corner kind, the same length
    std::vector<V2> uv;            // the same length, or empty when the file has no vt at all
    std::vector<int32_t> tri;      // three per triangle
    V3 lo, hi;                     // the box around every place
    int faces = 0, skipped = 0;    // f lines read; lines that could not be used
};

constexpr int MAX_CORNERS = 200000;   // a part bigger than this is refused (a typing slip, or the wrong file)

inline V3 sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 unit(V3 a) { const double l = std::sqrt(dot(a, a)); return l > 1e-12 ? V3{a.x / l, a.y / l, a.z / l} : V3{0, 0, 1}; }
// the front of a triangle as the engine sees it: clockwise corners, so the other way round than the right-hand rule
inline V3 front_normal(V3 a, V3 b, V3 c) { return unit(cross(sub(c, a), sub(b, a))); }

// false with `err` set when nothing usable was read. `scale` multiplies every place; `flip` turns each triangle over.
inline bool parse(const std::string& text, Mesh& out, std::string& err, double scale = 1.0, bool flip = false) {
    out = Mesh{};
    std::vector<V3> v, vn;
    std::vector<V2> vt;
    struct Corner { int v, t, n; };
    std::vector<std::vector<Corner>> faces;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream ls(line);
        std::string k;
        if (!(ls >> k) || k[0] == '#') continue;
        if (k == "v") { V3 p; if (ls >> p.x >> p.y >> p.z) v.push_back({p.x * scale, p.y * scale, p.z * scale}); else ++out.skipped; }
        else if (k == "vn") { V3 p; if (ls >> p.x >> p.y >> p.z) vn.push_back(unit(p)); else ++out.skipped; }
        else if (k == "vt") { V2 p; if (ls >> p.x >> p.y) vt.push_back({p.x, 1.0 - p.y}); else ++out.skipped; }
        else if (k == "f") {
            std::vector<Corner> f;
            std::string c;
            bool bad = false;
            while (ls >> c) {
                Corner q{0, 0, 0};
                const size_t s1 = c.find('/'), s2 = s1 == std::string::npos ? std::string::npos : c.find('/', s1 + 1);
                q.v = std::atoi(c.substr(0, s1).c_str());
                if (s1 != std::string::npos) q.t = std::atoi(c.substr(s1 + 1, s2 == std::string::npos ? std::string::npos : s2 - s1 - 1).c_str());
                if (s2 != std::string::npos) q.n = std::atoi(c.substr(s2 + 1).c_str());
                // numbers count from 1; a negative one counts back from the newest
                if (q.v < 0) q.v += (int)v.size() + 1;
                if (q.t < 0) q.t += (int)vt.size() + 1;
                if (q.n < 0) q.n += (int)vn.size() + 1;
                if (q.v < 1 || q.v > (int)v.size() || q.t > (int)vt.size() || q.n > (int)vn.size()) { bad = true; break; }
                f.push_back(q);
            }
            if (bad || f.size() < 3) { ++out.skipped; continue; }
            faces.push_back(std::move(f));
        }
    }
    if (faces.empty()) { err = v.empty() ? "no v lines" : "no usable f lines"; return false; }

    const bool with_uv = !vt.empty();
    std::map<std::tuple<int, int, int>, int32_t> seen;   // a corner kind with a normal of its own is shared
    auto add = [&](const Corner& q, V3 flat) -> int32_t {
        if (q.n > 0) {
            const auto key = std::make_tuple(q.v, q.t, q.n);
            if (auto it = seen.find(key); it != seen.end()) return it->second;
            seen[key] = (int32_t)out.pos.size();
        }
        out.pos.push_back(v[(size_t)q.v - 1]);
        out.nrm.push_back(q.n > 0 ? vn[(size_t)q.n - 1] : flat);
        if (with_uv) out.uv.push_back(q.t > 0 ? vt[(size_t)q.t - 1] : V2{});
        return (int32_t)out.pos.size() - 1;
    };
    for (const auto& f : faces) {
        ++out.faces;
        for (size_t i = 1; i + 1 < f.size(); ++i) {
            Corner a = f[0], b = f[i], c = f[i + 1];
            if (flip) std::swap(b, c);
            const V3 flat = front_normal(v[(size_t)a.v - 1], v[(size_t)b.v - 1], v[(size_t)c.v - 1]);
            out.tri.push_back(add(a, flat));
            out.tri.push_back(add(b, flat));
            out.tri.push_back(add(c, flat));
        }
        if ((int)out.pos.size() > MAX_CORNERS) { err = "too many corners for one part"; out = Mesh{}; return false; }
    }
    out.lo = out.hi = out.pos[0];
    for (const V3& p : out.pos) {
        out.lo = {std::fmin(out.lo.x, p.x), std::fmin(out.lo.y, p.y), std::fmin(out.lo.z, p.z)};
        out.hi = {std::fmax(out.hi.x, p.x), std::fmax(out.hi.y, p.y), std::fmax(out.hi.z, p.z)};
    }
    return true;
}

// 2026-12-24 (SH2-107, the bumps): which way the picture runs over the surface at each corner, as the engine's FProcMeshTangent
// lays it out: the direction of the picture's u, and whether its v runs against cross(normal, u). Without it every bump is lit
// from a wrong side (the engine's stand-in is "u runs along the gun" for every face). Empty when the file has no vt lines.
struct Tangent { V3 x; bool flip = false; char pad[7]{}; };
static_assert(sizeof(Tangent) == 32);
inline std::vector<Tangent> tangents(const Mesh& m) {
    if (m.uv.empty()) return {};
    std::vector<V3> along(m.pos.size()), down(m.pos.size());
    for (size_t i = 0; i + 2 < m.tri.size(); i += 3) {
        const size_t a = (size_t)m.tri[i], b = (size_t)m.tri[i + 1], c = (size_t)m.tri[i + 2];
        const V3 e1 = sub(m.pos[b], m.pos[a]), e2 = sub(m.pos[c], m.pos[a]);
        const double u1 = m.uv[b].x - m.uv[a].x, v1 = m.uv[b].y - m.uv[a].y, u2 = m.uv[c].x - m.uv[a].x, v2 = m.uv[c].y - m.uv[a].y;
        const double area = u1 * v2 - u2 * v1;
        if (std::fabs(area) < 1e-14) continue;      // this triangle has no room in the picture
        const double k = 1.0 / area;
        const V3 t{(e1.x * v2 - e2.x * v1) * k, (e1.y * v2 - e2.y * v1) * k, (e1.z * v2 - e2.z * v1) * k};
        const V3 d{(e2.x * u1 - e1.x * u2) * k, (e2.y * u1 - e1.y * u2) * k, (e2.z * u1 - e1.z * u2) * k};
        for (const size_t q : {a, b, c}) {
            along[q] = {along[q].x + t.x, along[q].y + t.y, along[q].z + t.z};
            down[q] = {down[q].x + d.x, down[q].y + d.y, down[q].z + d.z};
        }
    }
    std::vector<Tangent> out(m.pos.size());
    for (size_t i = 0; i < out.size(); ++i) {
        const V3 n = m.nrm[i];
        const double on_n = dot(along[i], n);
        V3 t{along[i].x - n.x * on_n, along[i].y - n.y * on_n, along[i].z - n.z * on_n};      // flat on the surface
        if (dot(t, t) < 1e-20) t = std::fabs(n.x) < 0.9 ? cross(n, V3{1, 0, 0}) : cross(n, V3{0, 1, 0});   // no picture here: any direction on the surface
        out[i].x = unit(t);
        out[i].flip = dot(cross(n, out[i].x), down[i]) < 0;
    }
    return out;
}

// how many triangles face the way their corners' normals say (the front as the engine draws it), and how many the
// other way: a file written in the convention above has `back` 0 (the test and the mesh maker's log line use it)
inline void facing(const Mesh& m, int& front, int& back) {
    front = back = 0;
    for (size_t i = 0; i + 2 < m.tri.size(); i += 3) {
        const V3 n = front_normal(m.pos[(size_t)m.tri[i]], m.pos[(size_t)m.tri[i + 1]], m.pos[(size_t)m.tri[i + 2]]);
        const V3 a = m.nrm[(size_t)m.tri[i]], b = m.nrm[(size_t)m.tri[i + 1]], c = m.nrm[(size_t)m.tri[i + 2]];
        (dot(n, V3{a.x + b.x + c.x, a.y + b.y + c.y, a.z + b.z + c.z}) >= 0 ? front : back)++;
    }
}

} // namespace sh2vr::objmesh
