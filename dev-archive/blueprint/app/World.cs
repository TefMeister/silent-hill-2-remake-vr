// World.cs -- Gameworld Blueprint: one read-out area of a game, as plain blocks. [ID SH2-237]
// The file comes from readout.py (one per area): every drawn thing's place, turn and size, every copy of an instanced shape,
// the figures, and the game's own points (enemy spawn spots, items, doors, save points). Here each becomes a Thing with a
// Box and a sort (floor, wall, ceiling, furniture, small things, plants, enemy, spawn spot, item ...), by the words in its
// name: the sort only picks the colour and which tick box shows it; nothing is thrown away except what is not a thing at all
// (fog boxes, hidden helpers, the game's spare copies at 0,0,0, James himself).
using System;
using System.Collections.Generic;
using System.IO;

enum Sort { Floor, Wall, Ceiling, Furniture, Small, Plant, Other, Enemy, Spawn, Item, Door, Save, Logic }

class Thing {
    public string Id, Actor, Shape, Cls, Level;
    public Sort Sort;
    public Box Box;
    public bool Point;                 // one of the game's own points (no shape of its own): drawn as a marker
    public double Yaw;                 // which way it faces (points and figures)
    public V3 Place;                   // a point's own place in the game (its block may stand higher)
    // "Mattress 01 C" from "Mattress_01_C": what the person reads
    public string Plain { get { return World.Words(Shape != "" ? Shape : Cls) + (Point || Shape == "" ? "  (" + World.Words(Actor) + ")" : ""); } }
}

class World {
    public string Area = "", Game = "", Read = "", File = "";
    public V3 James;
    public readonly List<Thing> Things = new List<Thing>();
    public int Dropped;

    public static string Words(string name) {
        if (string.IsNullOrEmpty(name)) return "";
        string s = name.Replace("_BP_C", "").Replace("_C_", " ").Replace('_', ' ').Trim();
        if (s.EndsWith(" C")) s = s.Substring(0, s.Length - 2);
        return s;
    }

    static bool Has(string s, params string[] words) {
        foreach (var w in words) if (s.IndexOf(w, StringComparison.OrdinalIgnoreCase) >= 0) return true;
        return false;
    }

    // the sort of a drawn thing, from its shape's and its owner's names and its size
    public static Sort SortOf(string shape, string actor, string cls, V3 h) {
        string n = shape + " " + actor;
        if (Has(cls, "Foliage") || Has(n, "Ivy", "Grass", "Bush", "Tree", "Plant", "Weed", "Leaves", "Fern", "Hedge", "Branch", "Foliage")) return Sort.Plant;
        if (Has(n, "Ceiling", "Roof", "Attic")) return Sort.Ceiling;
        if (Has(n, "Floor", "Ground", "Road", "Asphalt", "Curb", "Sidewalk", "Pavement", "Terrain", "Landscape", "Stairs", "Step", "Carpet", "Rug")) return Sort.Floor;
        if (Has(n, "Debris", "Trash", "Paper", "Bottle", "Carton", "Dish", "Fork", "Knife", "Spoon", "Cup", "Glass_", "Can_", "Dust", "Flakes", "Peel", "Litter", "Rubble", "Garbage", "Magazine", "Book", "Leaflet", "Cigarette", "Puddle", "Stain")) return Sort.Small;
        if (Has(n, "Table", "Desk", "Chair", "Shelf", "Shelves", "Cabinet", "Cupboard", "Bed", "Mattress", "Sofa", "Couch", "Armchair", "Fridge", "Stove", "Oven", "Sink", "Bath", "Toilet", "Lamp", "Tv_", "Radio", "Drawer", "Wardrobe", "Counter", "Kitchen", "Bench", "Jeep", "Van_", "PickUp", "Car_", "Truck", "Locker", "Stool", "Dresser", "Bookcase", "Washer", "Barrel", "Crate", "Box_", "Piano", "Mirror", "Trolley", "Cart", "Heater", "Radiator", "Fan", "Dumpster", "Container", "Pallet", "Ladder", "Mailbox")) return Sort.Furniture;
        if (Has(n, "Wall", "Fence", "Pillar", "Column", "Facade", "House", "Building", "Window", "Door", "Frame", "Gate", "Railing", "Beam", "Plaster", "Plywood", "Board", "Plank", "Brick", "Garage", "Balcony", "Porch", "Siding", "Foundation", "Chimney", "Pipe", "Gutter")) return Sort.Wall;
        if (Math.Max(h.X, Math.Max(h.Y, h.Z)) < 25) return Sort.Small;
        return Sort.Other;
    }

    public static Sort SortOfPoint(string cls, string actor) {
        if (Has(cls, "_SP_", "SpawnPoint", "Spawner", "AmbushPoint", "CrawlPoint") || cls.EndsWith("_SP_C")) return Sort.Spawn;
        if (Has(cls, "ItemBase", "ItemsContainer", "Item_")) return Sort.Item;
        if (Has(cls, "SavePoint")) return Sort.Save;
        if (Has(cls, "Door") && !Has(cls, "NavLink")) return Sort.Door;
        return Sort.Logic;
    }

    static double N(object o) { return o is double ? (double)o : 0; }
    static V3 Vec(List<object> a, int at) { return new V3(N(a[at]), N(a[at + 1]), N(a[at + 2])); }
    static string S(Dictionary<string, object> d, string k) { object v; return d.TryGetValue(k, out v) ? (v as string ?? "") : ""; }

    public static World Load(string path) {
        var w = new World { File = path };
        var doc = Json.Obj(Json.Parse(System.IO.File.ReadAllText(path)));
        if (doc == null) throw new Exception("not an area file: " + path);
        w.Area = S(doc, "area"); w.Game = S(doc, "game"); w.Read = S(doc, "read");
        var j = Json.Arr(doc["james"]);
        w.James = Vec(j, 0);
        foreach (var o in Json.Arr(doc["things"])) {
            var d = Json.Obj(o);
            try { w.AddThing(d); } catch (Exception) { w.Dropped++; }
        }
        object pts;
        if (doc.TryGetValue("points", out pts) && Json.Arr(pts) != null)
            foreach (var o in Json.Arr(pts)) { try { w.AddPoint(Json.Obj(o)); } catch (Exception) { w.Dropped++; } }
        return w;
    }

    void AddThing(Dictionary<string, object> d) {
        string actor = S(d, "actor"), cls = S(d, "cls"), shape = S(d, "shape"), kind = S(d, "kind"), id = S(d, "id");
        if (Json.Bool(d["hidden"])) return;
        var place = Vec(Json.Arr(d["place"]), 0);
        var q = Json.Arr(d["turn"]);
        double qx = N(q[0]), qy = N(q[1]), qz = N(q[2]), qw = N(q[3]);
        var scale = Vec(Json.Arr(d["scale"]), 0);
        var wb = Json.Arr(d["box"]);
        if (Math.Abs(place.X) + Math.Abs(place.Y) < 1.0 && Math.Abs(N(wb[0])) + Math.Abs(N(wb[1])) < 1.0) return;   // the game's spare copy of a kind, not a thing in the world
        if (Has(actor, "SHCharacterPlay", "FogVolume", "Occluder", "SkySphere", "Sky_") || Has(shape, "Occluder", "SkySphere") || Has(cls, "DLCSkin", "LandscapeMeshProxy")) return;
        if (actor.StartsWith("Weapon") && kind != "shape") return;             // the guns James carries
        object mbo, tabs;
        bool hasMesh = d.TryGetValue("meshbox", out mbo) && Json.Arr(mbo) != null && Json.Arr(mbo).Count == 6;
        if (kind == "copies") {
            if (!hasMesh || !d.TryGetValue("tables", out tabs) || Json.Arr(tabs) == null) return;   // grass in the thousands: left out
            var mb = Json.Arr(mbo);
            V3 o = Vec(mb, 0), e = Vec(mb, 3);
            int n = 0;
            foreach (var t in Json.Arr(tabs)) {
                var m = Json.Arr(t);
                if (m == null || m.Count < 16) continue;
                V3 r0 = Vec(m, 0), r1 = Vec(m, 4), r2 = Vec(m, 8), r3 = Vec(m, 12);
                var local = r0 * o.X + r1 * o.Y + r2 * o.Z + r3;
                var b = new Box();
                b.C = place + Geo.Turn(qx, qy, qz, qw, Mul(local, scale));
                V3 a0 = Geo.Turn(qx, qy, qz, qw, Mul(r0, scale)), a1 = Geo.Turn(qx, qy, qz, qw, Mul(r1, scale)), a2 = Geo.Turn(qx, qy, qz, qw, Mul(r2, scale));
                b.H = new V3(Math.Abs(e.X) * a0.Len, Math.Abs(e.Y) * a1.Len, Math.Abs(e.Z) * a2.Len);
                b.A = new[] { a0.Unit, a1.Unit, a2.Unit };
                Keep(id + "." + (++n), actor, shape, cls, S(d, "level"), b, false);
            }
            return;
        }
        var box = new Box();
        if (hasMesh && kind == "shape") {
            var mb = Json.Arr(mbo);
            V3 o = Vec(mb, 0), e = Vec(mb, 3);
            box.C = place + Geo.Turn(qx, qy, qz, qw, Mul(o, scale));
            box.H = new V3(Math.Abs(e.X * scale.X), Math.Abs(e.Y * scale.Y), Math.Abs(e.Z * scale.Z));
            box.A = new[] { Geo.Turn(qx, qy, qz, qw, new V3(1, 0, 0)), Geo.Turn(qx, qy, qz, qw, new V3(0, 1, 0)), Geo.Turn(qx, qy, qz, qw, new V3(0, 0, 1)) };
        } else {
            box.C = Vec(wb, 0); box.H = Vec(wb, 3);
        }
        var th = Keep(id, actor, shape, cls, S(d, "level"), box, kind == "figure");
        if (th != null && kind == "figure") th.Yaw = Math.Atan2(2 * (qw * qz + qx * qy), 1 - 2 * (qy * qy + qz * qz)) / Geo.RAD;
    }
    static V3 Mul(V3 a, V3 b) { return new V3(a.X * b.X, a.Y * b.Y, a.Z * b.Z); }

    Thing Keep(string id, string actor, string shape, string cls, string level, Box b, bool figure) {
        double big = Math.Max(b.H.X, Math.Max(b.H.Y, b.H.Z));
        if (big > 4000 || big < 0.05) return null;                              // fog boxes and the like; things with no size
        if (double.IsNaN(b.C.X) || double.IsNaN(b.H.X)) return null;
        var t = new Thing { Id = id, Actor = actor, Shape = shape, Cls = cls, Level = level, Box = b };
        if (figure) t.Sort = Has(actor + cls, "Mannequin", "LyingFigure", "Creeper", "Nurse", "Pyramid", "Monster", "_CH_", "Enemy", "Spider", "Abstract") ? Sort.Enemy : Has(actor, "Item", "FirstAid") ? Sort.Item : Sort.Other;
        else t.Sort = SortOf(shape, actor, cls, b.H);
        Things.Add(t);
        return t;
    }

    void AddPoint(Dictionary<string, object> d) {
        string cls = S(d, "cls"), actor = S(d, "actor");
        if (Has(cls, "_CH_", "_AI_", "SHCharacterPlay", "Weapon", "PlayerController", "GameMode", "GameState", "Hud", "WorldSettings", "Manager", "PlayerState", "GameSession") || cls.EndsWith("_CH_C") || cls.EndsWith("_AI_C")) return;
        var place = Vec(Json.Arr(d["place"]), 0);
        var q = Json.Arr(d["turn"]);
        double qx = N(q[0]), qy = N(q[1]), qz = N(q[2]), qw = N(q[3]);
        var sort = SortOfPoint(cls, actor);
        V3 h; double lift;
        switch (sort) {
            case Sort.Spawn: h = new V3(22, 22, 85); lift = place.Z > 60 && !Has(cls, "Ambush", "Crawl") ? 0 : 85; break;   // a spawner stands on the ground, a spawned figure's point is its middle
            case Sort.Item: h = new V3(9, 9, 9); lift = 0; break;
            case Sort.Save: h = new V3(12, 12, 12); lift = 0; break;
            case Sort.Door: h = new V3(6, 6, 6); lift = 0; break;
            default: h = new V3(8, 8, 8); lift = 0; break;
        }
        var b = new Box(place + new V3(0, 0, lift), h);
        double yaw = Math.Atan2(2 * (qw * qz + qx * qy), 1 - 2 * (qy * qy + qz * qz)) / Geo.RAD;
        b.A = Geo.Axes(yaw, 0, 0);
        Things.Add(new Thing { Id = S(d, "id"), Actor = actor, Shape = "", Cls = cls, Level = "", Box = b, Point = true, Sort = sort, Yaw = yaw, Place = place });
    }

    // ---- the grid: which things are near a block (for the stop-on-things rule and for clicks) ----
    const double CELL = 250.0;
    Dictionary<long, List<int>> grid;
    readonly List<int> huge = new List<int>();
    static long Key(int x, int y) { return ((long)x << 32) ^ (uint)y; }
    public void BuildGrid() {
        grid = new Dictionary<long, List<int>>(); huge.Clear();
        for (int i = 0; i < Things.Count; i++) {
            var b = Things[i].Box;
            double rx = b.Reach(new V3(1, 0, 0)), ry = b.Reach(new V3(0, 1, 0));
            int x0 = (int)Math.Floor((b.C.X - rx) / CELL), x1 = (int)Math.Floor((b.C.X + rx) / CELL), y0 = (int)Math.Floor((b.C.Y - ry) / CELL), y1 = (int)Math.Floor((b.C.Y + ry) / CELL);
            if ((x1 - x0 + 1) * (y1 - y0 + 1) > 600) { huge.Add(i); continue; }
            for (int x = x0; x <= x1; x++) for (int y = y0; y <= y1; y++) {
                List<int> l; long k = Key(x, y);
                if (!grid.TryGetValue(k, out l)) grid[k] = l = new List<int>();
                l.Add(i);
            }
        }
    }
    public IEnumerable<int> Near(Box b) {
        var seen = new HashSet<int>();
        double rx = b.Reach(new V3(1, 0, 0)), ry = b.Reach(new V3(0, 1, 0));
        int x0 = (int)Math.Floor((b.C.X - rx) / CELL), x1 = (int)Math.Floor((b.C.X + rx) / CELL), y0 = (int)Math.Floor((b.C.Y - ry) / CELL), y1 = (int)Math.Floor((b.C.Y + ry) / CELL);
        for (int x = x0; x <= x1; x++) for (int y = y0; y <= y1; y++) {
            List<int> l;
            if (grid.TryGetValue(Key(x, y), out l)) foreach (int i in l) if (seen.Add(i)) yield return i;
        }
        foreach (int i in huge) if (seen.Add(i)) yield return i;
    }
}
