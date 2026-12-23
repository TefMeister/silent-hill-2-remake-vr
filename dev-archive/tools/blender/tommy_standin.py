"""tommy_standin.py -- the stand-in tommy gun (a 1928-style submachine gun) for Silent Hill 2 VR's new-gun work
[SH2-107], made by script, parts apart. A sibling of sawnoff_standin.py and dev-archive/tools/blender/revolver_standin.py:
the same helpers, the same writer, the same rules.

    blender -b --factory-startup -P tommy_standin.py -- <out folder> [--blend <file.blend>] [--picture <file.jpg>] [--bolt N]

Writes one OBJ per part into <out folder>/sh2vr_newgun_tommy/ (receiver, grip, stock, barrel, foregrip, mag, bolt,
trigger), each around its own PIVOT, and the parts text <out folder>/sh2vr_newgun_tommy_parts.txt (gunparts.h in
dev-archive/native/src says how a line reads).

A stand-in: plain shapes with a little bevel. It is ours (made here from nothing, no bought or generated model), so it
may go to GitHub.

THE FRAME. The revolver's exactly, because this gun is a second actor of the PISTOL's class: centimetres, x forward
(the muzzle), z up, the origin where the pistol mesh's is (the trigger about 5 cm in front of it and a little above,
the rear grip below and behind; the bore 4.2 cm up, the pistol's own muzzle height). Built RIGHT-handed as Blender is
(y to the LEFT); the writer turns y over (the game is left-handed, y to the RIGHT) and leaves each triangle's corner
order as Blender has it, which then runs clockwise seen from the front: the engine's front (objmesh.h).
No whole-set turn.

The pictures are written as JPG (--picture file.jpg): a PNG from Blender carries the .blend's and the picture's path in
its text fields.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

FOLDER = "sh2vr_newgun_tommy"
BORE_Z = 4.2
MUZZLE_X = 45.0
REC_X0, REC_X1 = -8.0, 18.0          # the receiver, back to front
REC_Z0, REC_Z1 = 1.0, 5.6
GRIP_TOP = (-0.2, 0.0, 0.9)          # as the revolver's grip
STOCK_FRONT = (-7.5, 0.0, 2.0)       # where the buttstock meets the receiver's back
STOCK_DEG = 9.0                      # how much the stock drops towards the butt
FORE_X = 25.0                        # the front grip, this far in front of the origin
MAG_X0, MAG_X1 = 10.0, 13.4

PIVOTS = {
    "receiver": (0.0, 0.0, 0.0),
    "grip": GRIP_TOP,
    "stock": STOCK_FRONT,
    "barrel": (REC_X1, 0.0, BORE_Z),
    "foregrip": (FORE_X, 0.0, 2.3),                      # its top, under the bar it hangs from
    "mag": ((MAG_X0 + MAG_X1) / 2, 0.0, REC_Z0 - 1.2),   # the magazine's top, where it enters the well
    "bolt": (9.8, 0.0, REC_Z1),                          # the knob on top at rest; it slides back along -x
    "trigger": (5.0, 0.0, 0.0),
}
ORDER = ["receiver", "grip", "stock", "barrel", "foregrip", "mag", "bolt", "trigger"]
STILL = ("receiver", "grip", "stock", "barrel")          # plain `mesh` lines; the rest mesh:<name>
WOOD = (0.20, 0.10, 0.045)                               # walnut
METAL = (0.045, 0.05, 0.065)                             # dark blued steel
COLOURS = {"grip": WOOD, "stock": WOOD, "foregrip": WOOD}
# clip = rounds in the stick magazine; bolt_cm = how far the bolt's knob slides back; trigger_deg = the trigger's
# pitch when pulled (the revolver's own number and sign, seen right with the game running)
# hand_* = the left hand on the foregrip (src/handspot.h): cm along the gun and degrees about its axes, added to the
# game's own pump hold; worked out for a handle that hangs down, a rough start for Tefa's own pose
SETS = {"clip": 30, "bolt_cm": 4.0, "trigger_deg": -18.0, "hand_fwd": -6.5, "hand_right": -0.7, "hand_up": -2.1, "hand_pitch": 40.3, "hand_yaw": -23.1, "hand_roll": 26.3}


def box(bm, lo, hi, bevel=0.07, turn=None, about=None):
    """An axis box from corner to corner, its edges a little bevelled; `turn` = (angle in degrees about y, +: the bottom
    goes back, the back goes up) about the point `about`."""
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
    """ob minus cutter (the bore)."""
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

    bm = bmesh.new()   # the receiver: the long box, the trigger housing with the magazine's well under it, the guard, the rear sight
    box(bm, (REC_X0, -1.6, REC_Z0), (REC_X1, 1.6, REC_Z1), bevel=0.3)
    box(bm, (-6.0, -1.3, -0.3), (MAG_X1 + 0.8, 1.3, REC_Z0 + 0.2), bevel=0.15)          # the trigger housing
    box(bm, (MAG_X0 - 0.5, -1.35, REC_Z0 - 1.6), (MAG_X1 + 0.5, 1.35, REC_Z0 + 0.2), bevel=0.1)   # the well's lip
    box(bm, (1.2, -0.3, -2.7), (8.3, 0.3, -2.3), bevel=0.08)                            # the guard's bottom
    box(bm, (7.9, -0.3, -2.7), (8.3, 0.3, -0.2), bevel=0.08)                            # its front
    box(bm, (-6.6, -0.9, REC_Z1 - 0.05), (-4.6, 0.9, REC_Z1 + 1.3), bevel=0.12)         # the rear sight's block
    box(bm, (REC_X1 - 0.3, -1.75, 2.3), (REC_X1 + 0.8, 1.75, REC_Z1 + 0.15), bevel=0.15)   # the ring the barrel screws into
    parts["receiver"] = to_object("receiver", bm)

    bm = bmesh.new()   # the rear grip: raked, its bottom further back than its top (the revolver's, a little longer)
    top = GRIP_TOP
    box(bm, (top[0] - 1.35, -1.25, top[2] - 9.0), (top[0] + 1.35, 1.25, top[2] + 0.5), bevel=0.35, turn=16.0, about=top)
    parts["grip"] = to_object("grip", bm)

    bm = bmesh.new()   # the short buttstock: a neck back from the receiver, the butt deeper at its end, dropping a little
    sx, _, sz = STOCK_FRONT
    box(bm, (sx - 27.0, -1.35, sz - 2.6), (sx + 0.6, 1.35, sz + 1.6), bevel=0.5, turn=-STOCK_DEG, about=STOCK_FRONT)
    box(bm, (sx - 27.0, -1.4, sz - 7.0), (sx - 15.0, 1.4, sz + 1.6), bevel=0.6, turn=-STOCK_DEG, about=STOCK_FRONT)
    parts["stock"] = to_object("stock", bm)

    bm = bmesh.new()   # the barrel: the tube, its cooling fins, the compensator with the front sight, the bar the front grip hangs from
    rod(bm, REC_X1, 38.5, 0.0, BORE_Z, 0.85, segments=20)
    for i in range(10):
        x = 19.6 + 1.15 * i
        rod(bm, x, x + 0.4, 0.0, BORE_Z, 1.35, segments=16)
    rod(bm, 38.0, MUZZLE_X, 0.0, BORE_Z, 1.3, segments=20)
    barrel = to_object("barrel", bm)
    bm = bmesh.new()
    rod(bm, MUZZLE_X - 3.0, MUZZLE_X + 0.5, 0.0, BORE_Z, 0.6, segments=16)              # the bore (.45), 3 cm deep
    cut(barrel, to_object("barrel_cutter", bm))
    bm = bmesh.new()
    bm.from_mesh(barrel.data)
    box(bm, (39.2, -0.18, BORE_Z + 1.2), (40.4, 0.18, BORE_Z + 2.1), bevel=0.05)        # the front sight
    for x in (40.9, 42.1, 43.3):                                                        # the compensator's slots, as raised bars
        box(bm, (x, -0.7, BORE_Z + 1.22), (x + 0.5, 0.7, BORE_Z + 1.4), bevel=0.04)
    box(bm, (REC_X1, -0.75, 2.3), (FORE_X + 4.5, 0.75, 3.45), bevel=0.15)               # the grip's bar under the barrel
    old = barrel.data
    bpy.data.objects.remove(barrel)
    bpy.data.meshes.remove(old)
    parts["barrel"] = to_object("barrel", bm)

    bm = bmesh.new()   # the vertical front grip, a little raked, a swell at its foot
    fx, _, fz = PIVOTS["foregrip"]
    box(bm, (fx - 1.5, -1.35, fz - 9.0), (fx + 1.5, 1.35, fz + 0.1), bevel=0.4, turn=8.0, about=PIVOTS["foregrip"])
    box(bm, (fx - 1.8, -1.5, fz - 9.6), (fx + 1.8, 1.5, fz - 7.2), bevel=0.5, turn=8.0, about=PIVOTS["foregrip"])
    parts["foregrip"] = to_object("foregrip", bm)

    bm = bmesh.new()   # the straight 30-round stick: the body from inside the well down, its floor plate
    mx, _, mz = PIVOTS["mag"]
    box(bm, (MAG_X0, -0.95, mz - 19.0), (MAG_X1, 0.95, mz + 1.0), bevel=0.12)
    box(bm, (MAG_X0 - 0.2, -1.1, mz - 19.5), (MAG_X1 + 0.2, 1.1, mz - 18.8), bevel=0.1)
    parts["mag"] = to_object("mag", bm)

    bm = bmesh.new()   # the bolt's knob on top of the receiver: a foot in its slot, the knob across
    bx, _, bz = PIVOTS["bolt"]
    box(bm, (bx - 0.5, -0.35, bz - 0.1), (bx + 0.5, 0.35, bz + 0.6), bevel=0.06)
    box(bm, (bx - 0.75, -1.0, bz + 0.5), (bx + 0.75, 1.0, bz + 1.35), bevel=0.2)
    parts["bolt"] = to_object("bolt", bm)

    bm = bmesh.new()   # the trigger: a blade hanging from its pin, a little forward at the tip
    tx, _, tz = PIVOTS["trigger"]
    box(bm, (tx - 0.2, -0.22, tz - 1.9), (tx + 0.2, 0.22, tz + 0.15), bevel=0.06, turn=-10.0, about=PIVOTS["trigger"])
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
    lines = ["# %s: the stand-in tommy gun, made by tommy_standin.py" % ob.name,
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
    """Two looks at it for a check by eye: from its left side, and from behind-left above (where the player's eye is).
    JPG, with Blender's own text fields off."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.render.resolution_x, scene.render.resolution_y = 1500, 700
    scene.render.film_transparent = False
    scene.render.image_settings.file_format = "JPEG"
    scene.render.image_settings.quality = 90
    scene.render.use_stamp = False
    scene.world = bpy.data.worlds.new("w")
    scene.world.color = (0.55, 0.55, 0.58)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type = "ORTHO"
    aim = Vector((5.0, 0.0, -2.0))
    stem = os.path.splitext(path)[0]
    for tag, where, scale in (("side", Vector((5.0, 150.0, -2.0)), 92.0), ("eye", Vector((-70.0, 50.0, 45.0)), 92.0)):
        cam.location = where
        cam.rotation_euler = (aim - where).to_track_quat("-Z", "Y").to_euler()
        cam.data.ortho_scale = scale
        scene.render.filepath = "%s-%s.jpg" % (stem, tag)
        bpy.ops.render.render(write_still=True)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if not args:
        sys.exit("usage: blender -b --factory-startup -P tommy_standin.py -- <out folder> [--blend file] [--picture file.jpg] [--bolt N]")
    out = args[0]
    os.makedirs(os.path.join(out, FOLDER), exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    parts = build()
    text = ["# the stand-in tommy gun from mesh files (made by tommy_standin.py; do not edit the numbers of the mesh lines by",
            "# hand: change the script). In the pistol mesh's own frame, cm: x forward, y right, z up (the revolver's frame).",
            "# mesh[:name] <socket or -> x y z  pitch yaw roll  <file> [scale] [flip]     (x y z = the part's pivot)",
            "# clip = rounds in the magazine; bolt_cm = how far the bolt's knob slides back (along -x); trigger_deg = the",
            "# trigger's pitch when pulled (change the sign here if it moves the wrong way, then `look`)"]
    text += ["set %s %g" % kv for kv in SETS.items()]
    colour = None
    total = 0
    for name in ORDER:
        corners, tris, lo, hi = write_obj(parts[name], os.path.join(out, FOLDER, name + ".obj"))
        total += tris
        want = COLOURS.get(name, METAL)
        if want != colour:
            colour = want
            text.append("colour %g %g %g" % colour)
        px, py, pz = PIVOTS[name]
        tag = "mesh" if name in STILL else "mesh:" + name
        text.append("%s - %g %g %g  0 0 0  %s/%s.obj" % (tag, px, -py + 0.0, pz, FOLDER, name))
        print("PART %-8s pivot %6.2f %6.2f %6.2f  %5d corners %5d triangles  box %s .. %s" % (
            name, px, -py + 0.0, pz, corners, tris, " ".join("%.2f" % v for v in lo), " ".join("%.2f" % v for v in hi)))
    print("TOTAL %d triangles" % total)
    with open(os.path.join(out, "sh2vr_newgun_tommy_parts.txt"), "w", newline="\n") as f:
        f.write("\n".join(text) + "\n")
    if "--bolt" in args:   # the picture with the bolt's knob slid back by this many cm
        parts["bolt"].location.x -= float(args[args.index("--bolt") + 1])
    if "--blend" in args:
        bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(args[args.index("--blend") + 1]))
    if "--picture" in args:
        picture(os.path.abspath(args[args.index("--picture") + 1]))


main()
