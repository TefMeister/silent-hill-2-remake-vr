"""revolver_standin.py -- the stand-in revolver for Silent Hill 2 VR's new-gun work [SH2-107], made by script, parts apart.

    blender -b -P revolver_standin.py -- <out folder> [--blend <file.blend>] [--picture <file.png>]

Writes one OBJ per part (frame, grip, barrel, crane, drum, hammer, trigger), each around its own PIVOT, and the parts
text the plugin reads (sh2vr_newgun_parts.txt: gunparts.h in dev-archive/native/src says how a line reads).

A stand-in: plain shapes with a little bevel, sized to sit where the game's pistol sits in the hand. It is ours (made
here from nothing, no bought or generated model), so it may go to GitHub. A bought model later takes the same road:
its parts apart, each exported around its pivot by the same writer below.

THE FRAME. Built here in the game's pistol-mesh frame, in centimetres, but RIGHT-handed as Blender is:
x forward (the muzzle), y to the LEFT, z up. The pistol's own numbers [measured 2026-12-22, modding-notes 2026-12-22f]:
muzzle 17.1 / 0 / 4.2, trigger 5.1 / 0 / 0.95, the grip below and behind the trigger.
The writer turns y over (the game is left-handed, y to the RIGHT) and leaves each triangle's corner order as Blender
has it, which then runs clockwise seen from the front: the engine's front (objmesh.h).
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

BORE_Z = 4.2          # the barrel's line (the pistol's muzzle height)
DRUM_Z = 3.05         # the drum's axle: one chamber's distance below the bore
CHAMBER_R = 1.15      # the chambers' circle
DRUM_R = 1.9
DRUM_X0, DRUM_X1 = 0.6, 4.4
MUZZLE_X = 17.1

# every part's pivot (here: y to the left). The crane's hinge sits low and a little to the left, so a swing of
# about 80 degrees carries the drum clear of the frame to the left.
PIVOTS = {
    "frame": (0.0, 0.0, 0.0),
    "grip": (-0.2, 0.0, 0.9),
    "barrel": (6.0, 0.0, BORE_Z),
    "crane": (4.4, 0.6, 0.7),
    "drum": (2.5, 0.0, DRUM_Z),
    "hammer": (-0.9, 0.0, 4.4),
    "trigger": (4.6, 0.0, 0.6),
}
ORDER = ["frame", "grip", "barrel", "crane", "drum", "hammer", "trigger"]   # the crane before the drum (it rides on it)
COLOURS = {"grip": (0.16, 0.08, 0.04)}        # the rest: gun metal
METAL = (0.10, 0.10, 0.11)
# how far the moving parts go (degrees, the engine's own turn directions; put right with the game running if one is
# the wrong way round): the crane's roll when open, the hammer's pitch when cocked (it is modelled DOWN), the
# trigger's pitch when pulled, the drum's turn per shot
SETS = {"swing_deg": -80.0, "hammer_deg": 38.0, "trigger_deg": -18.0, "drum_step_deg": 60.0}


def box(bm, lo, hi, bevel=0.07, turn=None, about=None):
    """An axis box from corner to corner, its edges a little bevelled; `turn` = (angle in degrees about y, +: the bottom
    goes back) about the point `about`."""
    size = Vector(hi) - Vector(lo)
    mid = (Vector(hi) + Vector(lo)) / 2
    m = Matrix.Translation(mid) @ Matrix.Diagonal((size.x, size.y, size.z, 1.0))
    geom = bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    verts = geom["verts"]
    if bevel > 0:
        edges = list({e for v in verts for e in v.link_edges})
        out = bmesh.ops.bevel(bm, geom=edges, offset=min(bevel, min(size) * 0.3), segments=1, affect="EDGES")
        verts = list({v for f in out["faces"] for v in f.verts} | {v for v in verts if v.is_valid})
        faces = {f for v in verts for f in v.link_faces}
        verts = list({v for f in faces for v in f.verts})
    if turn:
        bmesh.ops.rotate(bm, verts=verts, cent=Vector(about), matrix=Matrix.Rotation(math.radians(turn), 3, "Y"))


def rod(bm, x0, x1, y, z, r, segments=24):
    """A round bar along x."""
    m = Matrix.Translation(((x0 + x1) / 2, y, z)) @ Matrix.Rotation(math.radians(90), 4, "Y")
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segments, radius1=r, radius2=r, depth=abs(x1 - x0), matrix=m)


def to_object(name, bm):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def cut(ob, cutter):
    """ob minus cutter (the drum's chambers and flutes)."""
    mod = ob.modifiers.new("cut", "BOOLEAN")
    mod.operation = "DIFFERENCE"
    mod.object = cutter
    mod.solver = "EXACT"
    done = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    ob.modifiers.remove(mod)
    old = ob.data
    ob.data = done
    bpy.data.meshes.remove(old)
    bpy.data.objects.remove(cutter)


def build():
    parts = {}

    bm = bmesh.new()   # the frame: the shield behind the drum, the straps over and under it, the block the barrel sits in, the guard
    box(bm, (-1.2, -0.85, 0.6), (0.5, 0.85, 5.6))
    box(bm, (-1.2, -0.55, 5.05), (6.0, 0.55, 5.6))
    box(bm, (-1.2, -0.60, 0.6), (6.0, 0.60, 1.05))
    box(bm, (4.75, -0.80, 0.6), (6.0, 0.80, 5.6))
    box(bm, (0.3, -0.30, -1.75), (6.0, 0.30, -1.45), bevel=0.05)     # the trigger guard's bottom, back to the grip
    box(bm, (5.7, -0.30, -1.75), (6.0, 0.30, 0.7), bevel=0.05)       # its front
    box(bm, (-1.2, -0.25, 5.6), (-0.4, 0.25, 5.95), bevel=0.04)      # the rear sight
    parts["frame"] = to_object("frame", bm)

    bm = bmesh.new()   # the grip: raked, its bottom further back than its top
    top = PIVOTS["grip"]
    box(bm, (top[0] - 1.25, -1.05, top[2] - 7.6), (top[0] + 1.25, 1.05, top[2] + 0.5), bevel=0.3, turn=16.0, about=top)
    parts["grip"] = to_object("grip", bm)

    bm = bmesh.new()   # the barrel, the rod's housing under it, the front sight
    rod(bm, 6.0, MUZZLE_X, 0.0, BORE_Z, 0.75)
    rod(bm, 6.0, 11.5, 0.0, BORE_Z - 1.2, 0.42, segments=16)
    box(bm, (15.5, -0.14, BORE_Z + 0.6), (16.8, 0.14, BORE_Z + 1.35), bevel=0.04)
    parts["barrel"] = to_object("barrel", bm)

    bm = bmesh.new()   # the crane: the hinge pin, the arm up to the drum's axle, the axle itself
    hx, hy, hz = PIVOTS["crane"]
    arm = math.degrees(math.atan2(hy - 0.0, DRUM_Z - hz))   # the arm leans from the hinge over to the axle
    box(bm, (hx, hy - 0.45, hz - 0.3), (hx + 0.3, hy + 0.45, hz + math.hypot(hy, DRUM_Z - hz) + 0.3), bevel=0.04)
    bmesh.ops.rotate(bm, verts=bm.verts[:], cent=Vector((hx, hy, hz)), matrix=Matrix.Rotation(math.radians(arm), 3, "X"))   # the arm alone so far
    rod(bm, hx, 6.0, hy, hz, 0.26, segments=12)
    rod(bm, DRUM_X0 - 0.3, hx + 0.3, 0.0, DRUM_Z, 0.24, segments=12)
    parts["crane"] = to_object("crane", bm)

    bm = bmesh.new()   # the drum: six chambers through it, six flutes on its front half
    rod(bm, DRUM_X0, DRUM_X1, 0.0, DRUM_Z, DRUM_R, segments=36)
    drum = to_object("drum", bm)
    bm = bmesh.new()
    for i in range(6):
        a = math.radians(90 + 60 * i)            # a chamber at the top, in line with the bore
        rod(bm, DRUM_X0 - 0.2, DRUM_X1 + 0.2, CHAMBER_R * math.cos(a), DRUM_Z + CHAMBER_R * math.sin(a), 0.48, segments=16)
        b = a + math.radians(30)                 # a flute between two chambers
        rod(bm, 2.3, DRUM_X1 + 0.2, (DRUM_R + 0.25) * math.cos(b), DRUM_Z + (DRUM_R + 0.25) * math.sin(b), 0.6, segments=16)
    rod(bm, DRUM_X0 - 0.2, DRUM_X1 + 0.2, 0.0, DRUM_Z, 0.27, segments=12)   # the axle's hole
    cut(drum, to_object("drum_cutter", bm))
    parts["drum"] = drum

    bm = bmesh.new()   # the hammer, modelled DOWN (fired): the body up out of the frame, the spur back
    box(bm, (-1.45, -0.28, 4.2), (-0.55, 0.28, 6.25), bevel=0.06)
    box(bm, (-2.35, -0.32, 5.85), (-1.2, 0.32, 6.3), bevel=0.06)
    parts["hammer"] = to_object("hammer", bm)

    bm = bmesh.new()   # the trigger: a blade hanging from its pin, a little forward at the tip
    box(bm, (4.38, -0.22, -1.05), (4.78, 0.22, 0.75), bevel=0.06, turn=-10.0, about=PIVOTS["trigger"])
    parts["trigger"] = to_object("trigger", bm)

    for name, ob in parts.items():   # each part's origin onto its pivot, its round faces smooth, its corners sharp
        p = Vector(PIVOTS[name])
        ob.data.transform(Matrix.Translation(-p))
        ob.location = p
        for poly in ob.data.polygons:
            poly.use_smooth = True
        ob.data.set_sharp_from_angle(angle=math.radians(35))
        ob.data.materials.clear()   # (a cut part comes back with an empty slot)
        mat = bpy.data.materials.new(name)
        mat.diffuse_color = (*COLOURS.get(name, METAL), 1.0)
        ob.data.materials.append(mat)
    return parts


def write_obj(ob, path):
    """One part as OBJ text around its pivot, in the game's frame: y turned over, every face cut into triangles, one
    normal per corner. Returns (corners, triangles, the box)."""
    me = ob.data
    me.calc_loop_triangles()
    normals = me.corner_normals
    lines = ["# %s: the stand-in revolver, made by dev-archive/tools/blender/revolver_standin.py" % ob.name,
             "# the game's gun frame around this part's pivot: cm, x forward, y RIGHT, z up; corners clockwise seen from the front",
             "o %s" % ob.name]
    for v in me.vertices:
        lines.append("v %.4f %.4f %.4f" % (v.co.x, -v.co.y, v.co.z))
    for i in range(len(me.loops)):
        n = normals[i].vector
        lines.append("vn %.4f %.4f %.4f" % (n.x, -n.y, n.z))
    lo = [min(v.co[k] * (-1 if k == 1 else 1) for v in me.vertices) for k in range(3)]
    hi = [max(v.co[k] * (-1 if k == 1 else 1) for v in me.vertices) for k in range(3)]
    for t in me.loop_triangles:
        lines.append("f " + " ".join("%d//%d" % (me.loops[l].vertex_index + 1, l + 1) for l in t.loops))
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    return len(me.loops), len(me.loop_triangles), lo, hi


def picture(path):
    """Two looks at it for a check by eye: from its left side, and from behind-left above (where the player's eye is)."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.render.resolution_x, scene.render.resolution_y = 1100, 700
    scene.render.film_transparent = False
    scene.world = bpy.data.worlds.new("w")
    scene.world.color = (0.55, 0.55, 0.58)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type = "ORTHO"
    aim = Vector((6.5, 0.0, 1.5))
    for tag, where, scale in (("side", Vector((6.5, 60.0, 1.5)), 26.0), ("eye", Vector((-22.0, 22.0, 20.0)), 26.0)):
        cam.location = where
        cam.rotation_euler = (aim - where).to_track_quat("-Z", "Y").to_euler()
        cam.data.ortho_scale = scale
        scene.render.filepath = path.replace(".png", "-%s.png" % tag)
        bpy.ops.render.render(write_still=True)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if not args:
        sys.exit("usage: blender -b -P revolver_standin.py -- <out folder> [--blend file] [--picture file.png] [--open N]")
    out = args[0]
    os.makedirs(os.path.join(out, "sh2vr_newgun"), exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    parts = build()
    text = ["# the stand-in revolver from mesh files (made by dev-archive/tools/blender/revolver_standin.py; do not edit the",
            "# numbers of the mesh lines by hand: change the script). In the pistol mesh's own frame, cm: x forward, y right, z up.",
            "# mesh[:name] <socket or -> x y z  pitch yaw roll  <file> [scale] [flip]     (x y z = the part's pivot)",
            "# the moving parts: how far each goes, in degrees (change a sign here if one moves the wrong way, then `look`)"]
    text += ["set %s %g" % kv for kv in SETS.items()]
    colour = None
    for name in ORDER:
        corners, tris, lo, hi = write_obj(parts[name], os.path.join(out, "sh2vr_newgun", name + ".obj"))
        want = COLOURS.get(name, METAL)
        if want != colour:
            colour = want
            text.append("colour %g %g %g" % colour)
        px, py, pz = PIVOTS[name]
        tag = "mesh" if name in ("frame", "grip", "barrel") else "mesh:" + name
        text.append("%s - %g %g %g  0 0 0  sh2vr_newgun/%s.obj" % (tag, px, -py + 0.0, pz, name))
        print("PART %-8s pivot %6.2f %6.2f %6.2f  %5d corners %5d triangles  box %s .. %s" % (
            name, px, -py, pz, corners, tris, " ".join("%.2f" % v for v in lo), " ".join("%.2f" % v for v in hi)))
    with open(os.path.join(out, "sh2vr_newgun_parts.txt"), "w", newline="\n") as f:
        f.write("\n".join(text) + "\n")
    if "--open" in args:   # the picture with the cylinder swung out by this many degrees (a look at the crane's road)
        deg = float(args[args.index("--open") + 1])
        hinge = Vector(PIVOTS["crane"])
        turn = Matrix.Translation(hinge) @ Matrix.Rotation(math.radians(deg), 4, "X") @ Matrix.Translation(-hinge)
        for name in ("crane", "drum"):
            parts[name].matrix_world = turn @ parts[name].matrix_world
    if "--blend" in args:
        bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(args[args.index("--blend") + 1]))
    if "--picture" in args:
        picture(os.path.abspath(args[args.index("--picture") + 1]))


main()
