// Marks.cs -- Gameworld Blueprint: what Tefa marks, each with its own number. [ID SH2-185, SH2-238]
// Tefa, 2027-01-01: "the app is just a way to show you what you need to work on, like a really cool and interactive marker";
// "i need some sort of a marking system like 3d model marker app has right now". A mark is one wish, numbered MK-001 upward
// (a number is never used twice, also after a mark is deleted: the rule of 2026-12-25):
//   place   a NEW thing put in the world (an enemy, an item, one of our guns, a copy of a thing the game has)
//   move    a thing the GAME put there, moved, turned or resized
//   remove  a thing the game put there (an enemy's spawn spot, an item, a chair), taken away
//   event   something the player does at a thing (picks it up, opens it, comes near): other marks can wait for it
//   note    words on a thing or a spot
// Every mark can wait for another one ("after MK-002") and carries free words. Two files per area, beside the area's file
// (on this PC, outside every repo): <area>.marks.json is the app's own, <area>.list.txt is the list Claude reads: one line
// per mark, in the words of the mod's places list (sh2vr_places.txt: what= kind= where= facing= ...), so a line the list
// already understands can be taken over as it is.
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;

class Mark {
    public string Id = "", What = "place", Kind = "", Target = "", TargetName = "", Actor = "";
    public bool Enemy;                  // a placed thing that is an enemy (its block gets a nose: which way it faces)
    public V3 Where;                    // the MIDDLE of its block
    public V3 Half = new V3(15, 15, 15);   // half its size at 100 %
    public double Yaw, Pitch, Roll, Size = 100;
    public bool Stop = true;            // it may not sink into other things (off = on purpose)
    public string Pose = "", When = "", After = "", Note = "";
    public V3 Was;                      // move / remove / event / note on a game thing: where the game has it
    public double WasYaw;
    public Box Box {
        get { var b = new Box(Where, Half * (Size / 100.0)); b.A = Geo.Axes(Yaw, Pitch, Roll); return b; }
    }
    public bool HasBody { get { return What == "place" || What == "move"; } }
    public string Title { get { return Id + "  " + What.ToUpperInvariant() + "  " + (Kind != "" ? Kind : TargetName); } }
    public Mark Copy() { return (Mark)MemberwiseClone(); }
}

class MarkBook {
    public readonly List<Mark> All = new List<Mark>();
    public int Next = 1;
    public string Area = "", File = "", ListFile = "";
    readonly List<string> undo = new List<string>();
    public const int MAX_UNDO = 60;

    public static MarkBook For(string areaFile, string area) {
        string stem = Path.Combine(Path.GetDirectoryName(areaFile), Path.GetFileNameWithoutExtension(areaFile));
        var b = new MarkBook { Area = area, File = stem + ".marks.json", ListFile = stem + ".list.txt" };
        if (System.IO.File.Exists(b.File)) { try { b.Read(System.IO.File.ReadAllText(b.File)); } catch (Exception) { } }
        return b;
    }

    public Mark New(string what) {
        var m = new Mark { Id = "MK-" + Next.ToString("000"), What = what };
        Next++;
        All.Add(m);
        return m;
    }
    public Mark Find(string id) { foreach (var m in All) if (m.Id == id) return m; return null; }
    public Mark OnTarget(string target, string what) { foreach (var m in All) if (m.Target == target && m.What == what) return m; return null; }
    public void Delete(Mark m) {
        All.Remove(m);
        foreach (var o in All) if (o.After == m.Id) o.After = "";
    }

    // ---- undo: the whole book as it was before each change ----
    public void Remember() { undo.Add(Text()); if (undo.Count > MAX_UNDO) undo.RemoveAt(0); }
    public bool Undo() {
        if (undo.Count == 0) return false;
        string s = undo[undo.Count - 1]; undo.RemoveAt(undo.Count - 1);
        int keep = Next;
        Read(s);
        if (Next < keep) Next = keep;                                            // a number given once is never given again
        return true;
    }

    static List<object> L(V3 v) { return new List<object> { v.X, v.Y, v.Z }; }
    static V3 V(object o) { var a = Json.Arr(o); return a == null || a.Count < 3 ? new V3() : new V3(Json.Num(a[0], 0), Json.Num(a[1], 0), Json.Num(a[2], 0)); }
    static string S(Dictionary<string, object> d, string k) { object v; return d.TryGetValue(k, out v) ? (v as string ?? "") : ""; }
    static double D(Dictionary<string, object> d, string k, double dflt) { object v; return d.TryGetValue(k, out v) ? Json.Num(v, dflt) : dflt; }

    public string Text() {
        var list = new List<object>();
        foreach (var m in All) list.Add(new Dictionary<string, object> {
            { "id", m.Id }, { "what", m.What }, { "kind", m.Kind }, { "target", m.Target }, { "targetName", m.TargetName }, { "actor", m.Actor }, { "enemy", m.Enemy },
            { "where", L(m.Where) }, { "half", L(m.Half) }, { "yaw", m.Yaw }, { "pitch", m.Pitch }, { "roll", m.Roll }, { "size", m.Size },
            { "stop", m.Stop }, { "pose", m.Pose }, { "when", m.When }, { "after", m.After }, { "note", m.Note }, { "was", L(m.Was) }, { "wasYaw", m.WasYaw } });
        return Json.Write(new Dictionary<string, object> { { "area", Area }, { "next", (double)Next }, { "marks", list } });
    }
    void Read(string text) {
        var doc = Json.Obj(Json.Parse(text));
        All.Clear();
        if (doc == null) return;
        Next = (int)D(doc, "next", 1);
        object ms;
        if (!doc.TryGetValue("marks", out ms) || Json.Arr(ms) == null) return;
        foreach (var o in Json.Arr(ms)) {
            var d = Json.Obj(o);
            if (d == null) continue;
            object st;
            All.Add(new Mark {
                Id = S(d, "id"), What = S(d, "what"), Kind = S(d, "kind"), Target = S(d, "target"), TargetName = S(d, "targetName"), Actor = S(d, "actor"), Enemy = d.ContainsKey("enemy") && Json.Bool(d["enemy"]),
                Where = V(d.ContainsKey("where") ? d["where"] : null), Half = V(d.ContainsKey("half") ? d["half"] : null),
                Yaw = D(d, "yaw", 0), Pitch = D(d, "pitch", 0), Roll = D(d, "roll", 0), Size = D(d, "size", 100),
                Stop = !d.TryGetValue("stop", out st) || Json.Bool(st), Pose = S(d, "pose"), When = S(d, "when"), After = S(d, "after"), Note = S(d, "note"),
                Was = V(d.ContainsKey("was") ? d["was"] : null), WasYaw = D(d, "wasYaw", 0) });
        }
    }

    // ---- saving: both files, after every change ----
    public string Save() {
        try {
            System.IO.File.WriteAllText(File, Text());
            System.IO.File.WriteAllText(ListFile, ListText());
            return "";
        } catch (Exception e) { return e.Message; }
    }

    static string Q(string s) { return "\"" + s.Replace("\"", "'").Replace("\r", " ").Replace("\n", " ") + "\""; }
    static string F(double v) { return v.ToString("0.#", Geo.Inv); }

    public string ListText() {
        var sb = new StringBuilder();
        sb.AppendLine("# Gameworld Blueprint: the marks of area " + Area + "  (written " + DateTime.Now.ToString("yyyy-MM-dd HH:mm") + ")");
        sb.AppendLine("# One line per mark. cm, the game's own axes. where = the MIDDLE of the block, floor = the height of its underside,");
        sb.AppendLine("# facing / tip / roll in degrees, size in % of the kind's own size, block = its full size in cm as marked (long x wide x high).");
        sb.AppendLine("# stop=on: it was kept from sinking into other things. stop=off: it sits where it sits ON PURPOSE (floating or sunk).");
        sb.AppendLine("# after = it waits for that mark; when = what sets it off, in Tefa's words. Numbers are never used twice.");
        foreach (var m in All) {
            var b = m.Box;
            var s = new StringBuilder("id=" + m.Id + " what=" + (m.What == "place" ? (m.Enemy ? "enemy" : "item") : m.What));
            if (m.Kind != "") s.Append(" kind=" + Q(m.Kind));
            bool onMark = m.Target.StartsWith("MK-");                             // a step at one of our own marks, not at a thing of the game
            if (onMark) s.Append(" at=" + m.Target);
            else if (m.Target != "") s.Append(" thing=" + m.Target + " name=" + Q(m.TargetName) + (m.Actor != "" ? " actor=" + m.Actor : ""));
            if (m.What != "place" && !onMark) s.Append((m.Target != "" ? " was=" + m.Was : " where=" + m.Where) + (m.What == "move" ? " wasfacing=" + F(m.WasYaw) : ""));
            if (m.HasBody) {
                s.Append(" where=" + m.Where + " floor=" + F(b.Bottom) + " facing=" + F(m.Yaw));
                if (m.Pitch != 0) s.Append(" tip=" + F(m.Pitch));
                if (m.Roll != 0) s.Append(" roll=" + F(m.Roll));
                s.Append(" size=" + F(m.Size) + " block=" + F(b.H.X * 2) + "x" + F(b.H.Y * 2) + "x" + F(b.H.Z * 2) + " stop=" + (m.Stop ? "on" : "off"));
            }
            if (m.Pose != "") s.Append(" pose=" + Q(m.Pose));
            if (m.After != "") s.Append(" after=" + m.After);
            if (m.When != "") s.Append(" when=" + Q(m.When));
            if (m.Note != "") s.Append(" note=" + Q(m.Note));
            sb.AppendLine(s.ToString());
        }
        return sb.ToString();
    }
}

// what can be placed: the game's own kinds and ours, each with a block of about its size. The sizes are ROUGH (set by eye,
// 2027-01-01, not measured in the game); "a copy of the picked thing" takes the game's real size instead.
class Kind {
    public string Name; public V3 Half; public bool Enemy;
    public Kind(string name, double lon, double wide, double high, bool enemy) { Name = name; Half = new V3(lon / 2, wide / 2, high / 2); Enemy = enemy; }
}
static class Kinds {
    public static readonly Kind[] All = {
        new Kind("Mannequin", 45, 45, 170, true), new Kind("Lying Figure", 50, 50, 175, true), new Kind("Nurse", 50, 50, 175, true),
        new Kind("Creeper (bug)", 40, 25, 12, true), new Kind("Other enemy", 50, 50, 175, true),
        new Kind("Health drink", 7, 7, 18, false), new Kind("Syringe", 14, 4, 3, false), new Kind("Med box (full health, ours)", 30, 20, 10, false),
        new Kind("Handgun ammo", 10, 6, 3, false), new Kind("Shotgun shells", 12, 8, 6, false), new Kind("Rifle ammo", 12, 8, 4, false),
        new Kind("Handgun", 20, 3, 14, false), new Kind("Shotgun", 100, 6, 16, false), new Kind("Rifle", 115, 6, 18, false),
        new Kind("Revolver (ours)", 24, 4, 15, false), new Kind("Tommy gun (ours)", 85, 7, 25, false), new Kind("Sawn-off (ours)", 45, 6, 14, false),
        new Kind("Key or small item", 8, 3, 1, false), new Kind("Note or paper", 30, 21, 0.6, false), new Kind("Something else (30 cm box)", 30, 30, 30, false),
    };
}
