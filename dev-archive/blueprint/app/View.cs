// View.cs -- Gameworld Blueprint: the picture of the area (plain blocks), the fly camera, and what a click hits. [ID SH2-237]
// Tefa, 2027-01-01: "it doesn't have to look like the game, it just has to have the floors, furniture, maybe not even walls
// all that much or a very simplified versions of walls and floors, no ceiling is needed, just the bare basics so i can still
// unterstand where i am"; "all the litter and little things still have to be shown, even if in gough cubes".
// Every thing is one block in its sort's colour, lit from above so its faces tell apart. Scattered litter whose own box is far
// bigger than the bits in it (a sheet of debris over half a room) is drawn as an OUTLINE on the floor or wall: it is there, but
// it is not a solid block, and nothing is stopped by it. The static blocks are handed to the graphics card once (a list), so
// flying costs nothing while nothing changes.
using System;
using System.Collections.Generic;
using System.Drawing;

class View {
    public World World;
    public MarkBook Book;
    public GLPanel Panel;
    public V3 Eye;
    public double Yaw, Pitch = -20, Fov = 70;
    public readonly bool[] Show = new bool[13];
    public double CutZ = double.NaN;    // everything above this height is cut away (NaN = nothing)
    public Thing PickedThing;
    public Mark PickedMark;
    public bool Labels = true;
    uint list; bool listStale = true;
    public Color Back = Color.Black;

    static readonly float[][] COLOUR = {
        new[] { 0.40f, 0.40f, 0.43f }, new[] { 0.63f, 0.58f, 0.49f }, new[] { 0.33f, 0.33f, 0.40f }, new[] { 0.30f, 0.52f, 0.82f }, new[] { 0.86f, 0.74f, 0.34f },
        new[] { 0.22f, 0.50f, 0.24f }, new[] { 0.50f, 0.52f, 0.62f }, new[] { 0.92f, 0.18f, 0.18f }, new[] { 0.92f, 0.25f, 0.82f }, new[] { 1.00f, 0.90f, 0.10f },
        new[] { 0.60f, 0.38f, 0.20f }, new[] { 0.15f, 0.90f, 0.90f }, new[] { 0.55f, 0.55f, 0.55f } };
    static readonly V3 LIGHT = new V3(0.35, 0.25, 0.9).Unit;

    public View() {
        for (int i = 0; i < Show.Length; i++) Show[i] = true;
        Show[(int)Sort.Ceiling] = false; Show[(int)Sort.Logic] = false;
    }
    public void Stale() { listStale = true; if (Panel != null) Panel.Invalidate(); }

    // ---- which things count (shown, and below the cut) ----
    public static bool Scatter(Thing t) {
        if (t.Sort != Sort.Small || t.Point) return false;
        double a = t.Box.H.X, b = t.Box.H.Y, c = t.Box.H.Z, lo = Math.Min(a, Math.Min(b, c)), hi = Math.Max(a, Math.Max(b, c)), mid = a + b + c - lo - hi;
        return mid > 40 && lo < 25;
    }
    public bool Shown(Thing t) { return Show[(int)t.Sort] && (double.IsNaN(CutZ) || t.Box.Bottom < CutZ); }
    public bool Solid(Thing t) { return Shown(t) && !t.Point && t.Sort != Sort.Plant && !Scatter(t); }

    // ---- the camera ----
    public V3 Ahead { get { double cp = Math.Cos(Pitch * Geo.RAD); return new V3(cp * Math.Cos(Yaw * Geo.RAD), cp * Math.Sin(Yaw * Geo.RAD), Math.Sin(Pitch * Geo.RAD)); } }
    public V3 Right { get { return new V3(-Math.Sin(Yaw * Geo.RAD), Math.Cos(Yaw * Geo.RAD), 0); } }
    public V3 Up { get { return V3.Cross(Ahead, Right); } }
    public V3 FlatAhead { get { return new V3(Math.Cos(Yaw * Geo.RAD), Math.Sin(Yaw * Geo.RAD), 0); } }
    public void LookAt(V3 p, double back, double pitch) {
        Pitch = pitch;
        Eye = p - Ahead * back;
    }
    public V3 RayThrough(int mx, int my) {
        double w = Math.Max(1, Panel.ClientSize.Width), h = Math.Max(1, Panel.ClientSize.Height), t = Math.Tan(Fov * Geo.RAD / 2);
        double nx = (2.0 * mx / w - 1.0) * t * (w / h), ny = (1.0 - 2.0 * my / h) * t;
        return (Ahead + Right * nx + Up * ny).Unit;
    }

    // ---- what a line from the eye meets first ----
    public double Hit(V3 from, V3 dir, out Thing thing, out Mark mark, Mark skip) {
        thing = null; mark = null;
        double best = 1e30;
        foreach (var t in World.Things) {
            if (!Shown(t)) continue;
            double d = Geo.Hit(t.Box, from, dir);
            if (d < 0 || d >= best) continue;
            if (!double.IsNaN(CutZ) && (from + dir * d).Z > CutZ + 0.01) {           // met above the cut: go on to where the line comes below it
                if (dir.Z >= -1e-6) continue;
                double dc = (CutZ - from.Z) / dir.Z;
                if (dc < d || Geo.Hit(t.Box, from + dir * dc, dir) != 0) continue;
                d = dc;
            }
            if (Scatter(t)) d += 3.0;                                               // what stands on the litter wins the click
            if (d < best) { best = d; thing = t; }
        }
        foreach (var m in Book.All) {
            if (m == skip) continue;
            var b = m.HasBody ? m.Box : TargetBox(m);
            if (b == null) continue;
            double d = Geo.Hit(b, from, dir);
            if (d >= 0 && d - 4.0 < best) { best = d; mark = m; thing = null; }
        }
        return best < 1e29 ? best : -1;
    }
    public Thing ThingOf(string id) { if (id == "") return null; foreach (var t in World.Things) if (t.Id == id) return t; return null; }
    public Box TargetBox(Mark m) {
        var t = ThingOf(m.Target);
        if (t != null) return t.Box;
        var at = m.Target.StartsWith("MK-") ? Book.Find(m.Target) : null;          // a step at one of our own marks: it follows that mark
        if (at != null && at.HasBody) return at.Box;
        return m.What == "note" || m.What == "event" ? new Box(m.Where, new V3(8, 8, 8)) : null;
    }

    // ---- the stop-on-things rule: what a block would sink into (null = free) ----
    public string Blocked(Box b, Mark self, string selfTarget) {
        var own = ThingOf(selfTarget);                                            // a MOVED game thing: what it already sat deep in at its own place (its cupboard, its pile) does not stop it
        foreach (int i in World.Near(b)) {
            var t = World.Things[i];
            if (t.Id == selfTarget || !Solid(t)) continue;
            if (own != null && Geo.Overlap(own.Box, t.Box, Rules.OWN_PLACE_DEPTH_CM)) continue;
            if (Geo.Overlap(b, t.Box, Rules.SINK_SLACK_CM)) return t.Plain;
        }
        foreach (var m in Book.All) if (m != self && m.HasBody && Geo.Overlap(b, m.Box, Rules.SINK_SLACK_CM)) return m.Id;
        return null;
    }

    // ---- drawing ----
    static void Vx(V3 v) { GL.glVertex3d(v.X, v.Z, v.Y); }                           // the game's z is the picture's up
    static readonly int[][] FACE = { new[] { 1, 3, 7, 5 }, new[] { 0, 4, 6, 2 }, new[] { 2, 6, 7, 3 }, new[] { 0, 1, 5, 4 }, new[] { 4, 5, 7, 6 }, new[] { 0, 2, 3, 1 } };
    static readonly int[] EDGE = { 0, 1, 1, 3, 3, 2, 2, 0, 4, 5, 5, 7, 7, 6, 6, 4, 0, 4, 1, 5, 2, 6, 3, 7 };
    static void Fill(Box b, float r, float g, float bl, float a) {
        var c = new V3[8];
        for (int i = 0; i < 8; i++) c[i] = b.Corner(i);
        for (int f = 0; f < 6; f++) {
            var n = b.A[f / 2] * (f % 2 == 0 ? 1.0 : -1.0);
            float s = (float)(0.62 + 0.38 * V3.Dot(n, LIGHT));
            GL.glColor4f(r * s, g * s, bl * s, a);
            for (int k = 0; k < 4; k++) Vx(c[FACE[f][k]]);
        }
    }
    static void Wire(Box b) {
        var c = new V3[8];
        for (int i = 0; i < 8; i++) c[i] = b.Corner(i);
        for (int i = 0; i < EDGE.Length; i++) Vx(c[EDGE[i]]);
    }
    // the small block that shows which way a figure faces
    static Box Nose(Box b) {
        var n = new Box(b.C + b.A[0] * (b.H.X + 7) + b.A[2] * (b.H.Z * 0.6), new V3(7, 5, 5));
        n.A = b.A;
        return n;
    }

    void BuildList() {
        if (list != 0) GL.glDeleteLists(list, 1);
        list = GL.glGenLists(1);
        GL.glNewList(list, GL.COMPILE);
        GL.glEnable(GL.POLYGON_OFFSET_FILL); GL.glPolygonOffset(1f, 1f);
        GL.glBegin(GL.QUADS);
        foreach (var t in World.Things) {
            if (!Show[(int)t.Sort] || Scatter(t)) continue;
            var c = COLOUR[(int)t.Sort];
            Fill(t.Box, c[0], c[1], c[2], 1f);
            if (t.Sort == Sort.Spawn || t.Sort == Sort.Enemy) Fill(Nose(t.Box), 1f, 1f, 1f, 1f);
        }
        GL.glEnd();
        GL.glDisable(GL.POLYGON_OFFSET_FILL);
        GL.glLineWidth(1f);
        GL.glBegin(GL.LINES);
        foreach (var t in World.Things) {
            if (!Show[(int)t.Sort]) continue;
            var c = COLOUR[(int)t.Sort];
            if (Scatter(t)) { GL.glColor4f(c[0], c[1], c[2], 1f); Wire(t.Box); continue; }
            if (t.Sort == Sort.Plant || Math.Max(t.Box.H.X, Math.Max(t.Box.H.Y, t.Box.H.Z)) < 4) continue;
            GL.glColor4f(c[0] * 0.25f, c[1] * 0.25f, c[2] * 0.25f, 1f);
            Wire(t.Box);
        }
        GL.glEnd();
        GL.glEndList();
        listStale = false;
    }

    public void Render() {
        GL.glClearColor(Back.R / 255f, Back.G / 255f, Back.B / 255f, 1f);
        GL.glClear(GL.COLOR_BUFFER_BIT | GL.DEPTH_BUFFER_BIT);
        if (World == null) return;
        GL.glEnable(GL.DEPTH_TEST); GL.glDepthFunc(GL.LEQUAL); GL.glDisable(GL.CULL_FACE);
        double w = Math.Max(1, Panel.ClientSize.Width), h = Math.Max(1, Panel.ClientSize.Height), f = 1.0 / Math.Tan(Fov * Geo.RAD / 2), near = 4, far = 90000;
        var p = new double[16];
        p[0] = f / (w / h); p[5] = f; p[10] = (far + near) / (near - far); p[11] = -1; p[14] = 2 * far * near / (near - far);
        GL.glMatrixMode(GL.PROJECTION); GL.glLoadMatrixd(p);
        V3 s = Sw(Right), u = Sw(Up), a = Sw(Ahead), e = Sw(Eye);
        var m = new double[16];
        m[0] = s.X; m[4] = s.Y; m[8] = s.Z; m[12] = -V3.Dot(s, e);
        m[1] = u.X; m[5] = u.Y; m[9] = u.Z; m[13] = -V3.Dot(u, e);
        m[2] = -a.X; m[6] = -a.Y; m[10] = -a.Z; m[14] = V3.Dot(a, e);
        m[15] = 1;
        GL.glMatrixMode(GL.MODELVIEW); GL.glLoadMatrixd(m);
        if (!double.IsNaN(CutZ)) { GL.glClipPlane(GL.CLIP_PLANE0, new[] { 0.0, -1.0, 0.0, CutZ }); GL.glEnable(GL.CLIP_PLANE0); }
        if (listStale || list == 0) BuildList();
        GL.glCallList(list);
        GL.glDisable(GL.CLIP_PLANE0);
        DrawMarks();
        DrawLabels();
        Crosshair();
    }
    static V3 Sw(V3 v) { return new V3(v.X, v.Z, v.Y); }

    void DrawMarks() {
        // where James stood when the area was read: a thin white post
        GL.glBegin(GL.QUADS);
        Fill(new Box(World.James + new V3(0, 0, 0), new V3(3, 3, 90)), 1f, 1f, 1f, 1f);
        foreach (var k in Book.All) {
            if (!k.HasBody) continue;
            bool enemy = k.Enemy;
            float r = k.What == "move" ? 0.2f : enemy ? 1.0f : 0.25f, g = k.What == "move" ? 0.9f : enemy ? 0.55f : 0.95f, b = k.What == "move" ? 0.95f : enemy ? 0.1f : 0.35f;
            Fill(k.Box, r, g, b, 1f);
            if (enemy) Fill(Nose(k.Box), 1f, 1f, 1f, 1f);
        }
        GL.glEnd();
        GL.glLineWidth(2f);
        GL.glBegin(GL.LINES);
        foreach (var k in Book.All) {
            var tb = TargetBox(k);
            if (k.HasBody) { GL.glColor4f(0f, 0f, 0f, 1f); Wire(k.Box); }
            if (k.What == "move" && tb != null) { GL.glColor4f(0.2f, 0.9f, 0.95f, 1f); Wire(Grow(tb, 1.5)); Vx(tb.C); Vx(k.Where); }
            if (k.What == "remove" && tb != null) {
                GL.glColor4f(1f, 0.1f, 0.1f, 1f);
                var gb = Grow(tb, 2.5); Wire(gb);
                Vx(gb.Corner(0)); Vx(gb.Corner(7)); Vx(gb.Corner(1)); Vx(gb.Corner(6)); Vx(gb.Corner(2)); Vx(gb.Corner(5)); Vx(gb.Corner(3)); Vx(gb.Corner(4));
            }
            if (k.What == "event" && tb != null) { GL.glColor4f(1f, 0.95f, 0.2f, 1f); Wire(Grow(tb, 4)); }
            if (k.What == "note" && tb != null) { GL.glColor4f(1f, 1f, 1f, 1f); Wire(Grow(tb, 3)); }
            var after = k.After != "" ? Book.Find(k.After) : null;
            if (after != null) { GL.glColor4f(1f, 0.95f, 0.2f, 1f); Vx(Centre(after)); Vx(Centre(k)); }
        }
        GL.glEnd();
        // the picked one: a thick yellow frame
        Box pick = PickedMark != null ? (PickedMark.HasBody ? PickedMark.Box : TargetBox(PickedMark)) : PickedThing != null ? PickedThing.Box : null;
        if (pick != null) {
            GL.glDisable(GL.DEPTH_TEST);
            GL.glLineWidth(3f);
            GL.glBegin(GL.LINES); GL.glColor4f(1f, 0.82f, 0f, 1f); Wire(Grow(pick, 1.0)); GL.glEnd();
            GL.glEnable(GL.DEPTH_TEST);
        }
        GL.glLineWidth(1f);
    }
    public V3 Centre(Mark m) { if (m.HasBody) return m.Where; var b = TargetBox(m); return b != null ? b.C : m.Where; }
    static Box Grow(Box b, double by) { var g = b.Copy(); g.H = new V3(b.H.X + by, b.H.Y + by, b.H.Z + by); return g; }

    void DrawLabels() {
        if (!Labels || Panel.FontBase == 0) return;
        GL.glDisable(GL.DEPTH_TEST);
        foreach (var k in Book.All) {
            var c = Centre(k); var b = k.HasBody ? k.Box : TargetBox(k);
            double top = b != null ? b.Top + 6 : c.Z + 12;
            if (V3.Dot(c - Eye, Ahead) < 5) continue;
            GL.glColor4f(1f, 1f, 1f, 1f);
            Panel.Words(Ascii(k.Id + " " + (k.What == "place" ? k.Kind : k.What + " " + k.TargetName)), c.X, top, c.Y);
        }
        if (PickedThing != null && PickedMark == null && V3.Dot(PickedThing.Box.C - Eye, Ahead) > 5) {
            GL.glColor4f(1f, 0.82f, 0f, 1f);
            Panel.Words(Ascii(PickedThing.Plain), PickedThing.Box.C.X, PickedThing.Box.Top + 6, PickedThing.Box.C.Y);
        }
        GL.glEnable(GL.DEPTH_TEST);
    }
    static string Ascii(string s) { var c = s.ToCharArray(); for (int i = 0; i < c.Length; i++) if (c[i] > 126 || c[i] < 32) c[i] = '?'; return new string(c); }

    void Crosshair() {
        GL.glMatrixMode(GL.PROJECTION); GL.glLoadIdentity(); GL.glMatrixMode(GL.MODELVIEW); GL.glLoadIdentity();
        GL.glDisable(GL.DEPTH_TEST);
        double w = Math.Max(1, Panel.ClientSize.Width), h = Math.Max(1, Panel.ClientSize.Height), x = 9.0 / w * 2, y = 9.0 / h * 2;
        GL.glBegin(GL.LINES); GL.glColor4f(1f, 1f, 1f, 1f);
        GL.glVertex3d(-x, 0, 0); GL.glVertex3d(-x / 3, 0, 0); GL.glVertex3d(x / 3, 0, 0); GL.glVertex3d(x, 0, 0);
        GL.glVertex3d(0, -y, 0); GL.glVertex3d(0, -y / 3, 0); GL.glVertex3d(0, y / 3, 0); GL.glVertex3d(0, y, 0);
        GL.glEnd();
        GL.glEnable(GL.DEPTH_TEST);
    }
}

// the numbers of the rules, named in one place
static class Rules {
    public const double SINK_SLACK_CM = 0.01;   // two blocks may touch this deep before it counts as sinking in
    public const double OWN_PLACE_DEPTH_CM = 3.0;   // a game thing that sat this deep in another at its own place is not stopped by that one when moved
    public const double LIFT_STEP_CM = 0.5, LIFT_MAX_CM = 300, DROP_MAX_CM = 400, PULL_BACK_MAX_CM = 250;
    public const double FLY_CM_S = 350, FLY_SLOW = 0.2, FLY_FAST = 4.0, LOOK_DEG_PER_PIXEL = 0.22, WHEEL_CM = 60;
    public const double HEAD_CM = 160;          // the cut and "to James" stand this far above a floor
}
