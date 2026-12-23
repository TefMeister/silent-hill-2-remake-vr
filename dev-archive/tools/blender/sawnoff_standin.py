"""sawnoff_standin.py -- the stand-in lever-action sawn-off shotgun for Silent Hill 2 VR's new-gun work [SH2-107],
made by script, parts apart. A sibling of dev-archive/tools/blender/revolver_standin.py: the same writer, the same rules.

    blender -b -P sawnoff_standin.py -- <out folder> [--blend <file.blend>] [--picture <file.png>] [--lever N] [--yaw N]

Writes one OBJ per part into <out folder>/sh2vr_newgun_sawnoff/ (receiver, stock, barrel, foreend, lever, hammer,
trigger, gate), each around its own PIVOT, and the parts text <out folder>/sh2vr_newgun_sawnoff_parts.txt
(gunparts.h in dev-archive/native/src says how a line reads).

A stand-in: plain shapes with a little bevel, a cut-down lever gun in the manner of the 1887: a short barrel over a
tube, a tall slab receiver, the lever's loop behind the trigger, an outside hammer, the stock cut off at the wrist.
It is ours (made here from nothing, no bought or generated model), so it may go to GitHub.

THE FRAME. As the revolver's files: centimetres, x forward (the muzzle), z up, the origin where the pistol's is (the
trigger a hand's breadth in front of it and a little above, the grip below and behind). Built RIGHT-handed as Blender
is (y to the LEFT); the writer turns y over (the game is left-handed, y to the RIGHT) and leaves each triangle's corner
order as Blender has it, which then runs clockwise seen from the front: the engine's front (objmesh.h).

!! The game's LONG guns have their barrel along the mesh's +Y, not +X (settings.h, the earlier reader's plan section 0).
These files are written x-forward like the revolver's; hung on the shotgun's mesh they need one whole-set turn (in
gunparts, or here in write_obj once the shotgun's FX_muzzle has been printed in its mesh frame and the turn is known).

The receiver and the stock are two files (the task's "receiver with grip stock"), because a parts line has one colour
and the stock is wood.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

FOLDER = "sh2vr_newgun_sawnoff"
BORE_Z = 5.0            # the barrel's line
TUBE_Z = 2.8            # the magazine tube under it
BARREL_R, TUBE_R = 1.15, 0.95
MUZZLE_X = 45.0         # grip (the origin) to muzzle
TUBE_END_X = 41.0
REC_X0, REC_X1 = 0.0, 15.0        # the receiver, back to front
REC_Z0, REC_Z1 = 1.2, 6.6
STOCK_TOP = (0.5, 0.0, 3.2)       # where the stock's middle line leaves the receiver
STOCK_DEG = 40.0                  # how steeply the cut-off stock runs down and back
STOCK_LEN = 18.0
HINGE = (9.5, 0.0, 1.0)           # the lever's pin, under the receiver in front of the trigger

PIVOTS = {
    "receiver": (0.0, 0.0, 0.0),
    "stock": STOCK_TOP,
    "barrel": (REC_X1, 0.0, BORE_Z),
    "foreend": (23.0, 0.0, 2.9),
    "lever": HINGE,
    "hammer": (1.5, 0.0, 5.6),
    "trigger": (5.5, 0.0, 1.3),
    "gate": (10.2, 0.0, 1.2),     # the loading gate under the receiver: hinged at its back, its front goes up and in
}
ORDER = ["receiver", "stock", "barrel", "foreend", "lever", "hammer", "trigger", "gate"]
STILL = ("receiver", "stock", "barrel")          # written as plain `mesh` lines; the rest as mesh:<name>
WOOD = (0.20, 0.10, 0.045)                       # walnut
METAL = (0.045, 0.05, 0.065)                     # dark blued steel
COLOURS = {"stock": WOOD, "foreend": WOOD}
# how far the moving parts go (degrees, the engine's own turn directions, worked out the same way as the revolver's
# hammer +38 and trigger -18, which were seen right with the game running; not run for this gun):
# the lever's pitch when swung down and forward, the hammer's when cocked (it is modelled DOWN), the trigger's when
# pulled, the gate's when pushed in. clip = shells in the tube.
SETS = {"clip": 5, "lever_deg": 60.0, "hammer_deg": 38.0, "trigger_deg": -18.0, "gate_deg": 25.0}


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


def along(bm, u0, u1, w0, w1, half_y, bevel=0.07):
    """A box in the STOCK's own directions: u = cm down the stock's middle line from STOCK_TOP, w = cm off that line
    to its under side (forward and down). The lever's loop lies along the stock this way."""
    px, _, pz = STOCK_TOP
    box(bm, (px - u1, -half_y, pz - w1), (px - u0, half_y, pz - w0), bevel=bevel, turn=-STOCK_DEG, about=STOCK_TOP)


def rod(bm, x0, x1, y, z, r, segments=24):
    """A round bar along x."""
    m = Matrix.Translation(((x0 + x1) / 2, y, z)) @ Matrix.Rotation(math.radians(90), 4, "Y")
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segments, radius1=r, radius2=r, depth=abs(x1 - x0), matrix=m)


def pin(bm, x, z, r, half_y, segments=12):
    """A round pin across the gun (along y)."""
    m = Matrix.Translation((x, 0.0, z)) @ Matrix.Rotation(math.radians(90), 4, "X")
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segments, radius1=r, radius2=r, depth=2 * half_y, matrix=m)


def to_object(name, bm):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def cut(ob, cutter):
    """ob minus cutter (the bore and the tube's mouth)."""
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

    bm = bmesh.new()   # the receiver: a tall slab, a ring where the barrel screws in, the tang over the stock, a rear sight
    box(bm, (REC_X0, -1.55, REC_Z0), (REC_X1, 1.55, REC_Z1), bevel=0.25)
    box(bm, (REC_X1 - 0.2, -1.7, TUBE_Z - 1.25), (REC_X1 + 0.9, 1.7, BORE_Z + 1.45), bevel=0.2)
    box(bm, (-3.6, -0.6, 4.35), (0.6, 0.6, 4.85), bevel=0.1, turn=-STOCK_DEG * 0.5, about=(0.6, 0.0, 4.6))   # the upper tang
    box(bm, (11.0, -0.5, REC_Z1 - 0.05), (12.2, 0.5, REC_Z1 + 0.4), bevel=0.06)                              # the rear sight
    pin(bm, HINGE[0], HINGE[2] + 0.35, 0.32, 1.62)                                                           # the lever pin's heads
    parts["receiver"] = to_object("receiver", bm)

    bm = bmesh.new()   # the stock, cut off behind the wrist: a pistol grip running down and back
    px, _, pz = STOCK_TOP
    box(bm, (px - STOCK_LEN, -1.5, pz - 2.1), (px + 1.0, 1.5, pz + 2.1), bevel=0.6, turn=-STOCK_DEG, about=STOCK_TOP)
    parts["stock"] = to_object("stock", bm)

    bm = bmesh.new()   # the barrel over the tube, a band round both, the bead
    rod(bm, REC_X1, MUZZLE_X, 0.0, BORE_Z, BARREL_R, segments=28)
    rod(bm, REC_X1, TUBE_END_X, 0.0, TUBE_Z, TUBE_R, segments=24)
    rod(bm, TUBE_END_X, TUBE_END_X + 0.5, 0.0, TUBE_Z, TUBE_R * 0.7, segments=16)       # the tube's cap
    barrel = to_object("barrel", bm)
    bm = bmesh.new()
    rod(bm, MUZZLE_X - 3.0, MUZZLE_X + 0.5, 0.0, BORE_Z, 0.80, segments=20)             # the bore (20 gauge), 3 cm deep
    cut(barrel, to_object("barrel_cutter", bm))
    bm = bmesh.new()
    bm.from_mesh(barrel.data)
    box(bm, (36.8, -1.35, TUBE_Z - 1.15), (38.0, 1.35, BORE_Z + 1.3), bevel=0.25)       # the band
    box(bm, (43.4, -0.16, BORE_Z + BARREL_R - 0.1), (44.2, 0.16, BORE_Z + BARREL_R + 0.45), bevel=0.05)   # the bead
    old = barrel.data
    bpy.data.objects.remove(barrel)
    bpy.data.meshes.remove(old)
    parts["barrel"] = to_object("barrel", bm)

    bm = bmesh.new()   # the fore-end: wood round the tube, up to the barrel's under side (the left hand's place)
    box(bm, (16.4, -1.75, 1.35), (29.6, 1.75, 4.55), bevel=0.55)
    parts["foreend"] = to_object("foreend", bm)

    bm = bmesh.new()   # the lever: from its pin the guard's front and bottom, then the loop lying along the stock
    hx, _, hz = HINGE
    box(bm, (hx - 0.55, -0.4, hz - 0.45), (hx + 0.55, 0.4, hz + 0.75), bevel=0.12)      # the boss on the pin
    box(bm, (hx - 0.75, -0.4, -2.1), (hx - 0.25, 0.4, hz), bevel=0.1, turn=8.0, about=(hx, 0.0, hz))   # the guard's front
    box(bm, (0.9, -0.4, -2.1), (hx - 0.35, 0.4, -1.6), bevel=0.1)                       # its bottom, back to the loop
    along(bm, 2.5, 12.5, 2.2, 2.7, 0.4, bevel=0.1)      # the loop: the bar against the stock,
    along(bm, 2.5, 12.5, 6.1, 6.6, 0.4, bevel=0.1)      # the outer bar,
    along(bm, 2.5, 3.0, 2.2, 6.6, 0.4, bevel=0.1)       # the front
    along(bm, 12.0, 12.5, 2.2, 6.6, 0.4, bevel=0.1)     # and the back
    parts["lever"] = to_object("lever", bm)

    bm = bmesh.new()   # the hammer, modelled DOWN (fired): the body up out of the receiver's back, the spur back
    box(bm, (0.35, -0.32, 5.0), (1.55, 0.32, 7.7), bevel=0.08)
    box(bm, (-1.3, -0.38, 7.25), (0.7, 0.38, 7.75), bevel=0.08)
    parts["hammer"] = to_object("hammer", bm)

    bm = bmesh.new()   # the trigger: a blade hanging from its pin, a little forward at the tip
    tx, _, tz = PIVOTS["trigger"]
    box(bm, (tx - 0.2, -0.22, tz - 2.3), (tx + 0.2, 0.22, tz + 0.15), bevel=0.06, turn=-10.0, about=PIVOTS["trigger"])
    parts["trigger"] = to_object("trigger", bm)

    bm = bmesh.new()   # the loading gate: a plate in the receiver's floor in front of the lever's pin
    gx, _, gz = PIVOTS["gate"]
    box(bm, (gx, -1.0, gz - 0.3), (gx + 4.2, 1.0, gz + 0.05), bevel=0.06)
    parts["gate"] = to_object("gate", bm)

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
    lines = ["# %s: the stand-in sawn-off, made by sawnoff_standin.py" % ob.name,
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
    scene.render.resolution_x, scene.render.resolution_y = 1400, 700
    scene.render.film_transparent = False
    scene.world = bpy.data.worlds.new("w")
    scene.world.color = (0.55, 0.55, 0.58)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type = "ORTHO"
    aim = Vector((15.0, 0.0, 0.0))
    for tag, where, scale in (("side", Vector((15.0, 120.0, 0.0)), 70.0), ("eye", Vector((-45.0, 40.0, 40.0)), 70.0)):
        cam.location = where
        cam.rotation_euler = (aim - where).to_track_quat("-Z", "Y").to_euler()
        cam.data.ortho_scale = scale
        scene.render.filepath = path.replace(".png", "-%s.png" % tag)
        bpy.ops.render.render(write_still=True)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if not args:
        sys.exit("usage: blender -b -P sawnoff_standin.py -- <out folder> [--blend file] [--picture file.png] [--lever N]")
    out = args[0]
    os.makedirs(os.path.join(out, FOLDER), exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    parts = build()
    text = ["# the stand-in lever-action sawn-off from mesh files (made by sawnoff_standin.py; do not edit the numbers of the",
            "# mesh lines by hand: change the script). Written like the revolver's: cm, x forward, y right, z up.",
            "# !! the game's long guns have the barrel along their mesh's +Y: this set needs one whole-set turn on the shotgun's mesh.",
            "# mesh[:name] <socket or -> x y z  pitch yaw roll  <file> [scale] [flip]     (x y z = the part's pivot)",
            "# clip = shells in the tube. The moving parts: how far each goes, in degrees (change a sign here if one moves",
            "# the wrong way, then `look`): lever down and forward, hammer cocked, trigger pulled, gate pushed in"]
    text += ["set %s %g" % kv for kv in SETS.items()]
    # --yaw N: a SECOND parts text beside the plain one, the whole set turned N degrees about up for a mesh whose barrel
    # is not its +X (the game's long guns: +Y, so N = 90 if their z is up and nothing is mirrored: not yet seen live).
    # Each pivot is turned and each part gets N as its rest yaw; the OBJ files stay as they are, and a part's own pitch
    # (lever, hammer, trigger, gate) still turns about its own pin, because the engine applies the yaw first.
    yaw = float(args[args.index("--yaw") + 1]) if "--yaw" in args else None
    turned = list(text)
    if yaw is not None:
        turned.insert(3, "# THE WHOLE SET TURNED %g degrees about up (pivots turned, rest yaw %g on every part)" % (yaw, yaw))
    colour = None
    total = 0
    for name in ORDER:
        corners, tris, lo, hi = write_obj(parts[name], os.path.join(out, FOLDER, name + ".obj"))
        total += tris
        want = COLOURS.get(name, METAL)
        if want != colour:
            colour = want
            text.append("colour %g %g %g" % colour)
            turned.append("colour %g %g %g" % colour)
        px, py, pz = PIVOTS[name]
        tag = "mesh" if name in STILL else "mesh:" + name
        text.append("%s - %g %g %g  0 0 0  %s/%s.obj" % (tag, px, -py + 0.0, pz, FOLDER, name))
        if yaw is not None:   # the game's frame (y right): a yaw of +N takes x towards y
            c, s_ = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
            gx, gy = px, -py
            turned.append("%s - %g %g %g  0 %g 0  %s/%s.obj" % (tag, round(gx * c - gy * s_, 4) + 0.0, round(gx * s_ + gy * c, 4) + 0.0, pz, yaw, FOLDER, name))
        print("PART %-8s pivot %6.2f %6.2f %6.2f  %5d corners %5d triangles  box %s .. %s" % (
            name, px, -py, pz, corners, tris, " ".join("%.2f" % v for v in lo), " ".join("%.2f" % v for v in hi)))
    print("TOTAL %d triangles" % total)
    with open(os.path.join(out, "sh2vr_newgun_sawnoff_parts.txt"), "w", newline="\n") as f:
        f.write("\n".join(text) + "\n")
    if yaw is not None:
        with open(os.path.join(out, "sh2vr_newgun_sawnoff_parts.yaw%g.txt" % yaw), "w", newline="\n") as f:
            f.write("\n".join(turned) + "\n")
    if "--lever" in args:   # the picture with the lever swung down by this many degrees (a look at its road)
        deg = float(args[args.index("--lever") + 1])
        hinge = Vector(HINGE)
        # seen from the gun's left (Blender's +y) the loop must go DOWN and forward: a turn about y by -deg
        turn = Matrix.Translation(hinge) @ Matrix.Rotation(math.radians(-deg), 4, "Y") @ Matrix.Translation(-hinge)
        parts["lever"].matrix_world = turn @ parts["lever"].matrix_world
    if "--blend" in args:
        bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(args[args.index("--blend") + 1]))
    if "--picture" in args:
        picture(os.path.abspath(args[args.index("--picture") + 1]))


main()
