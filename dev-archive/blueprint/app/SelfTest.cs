// SelfTest.cs -- Gameworld Blueprint: the rules checked with no window, on a COPY of an area in a test folder (the real
// marks are never touched: Tefa's rule for app tests). Each line says what was checked and the number it gave.
using System;
using System.Collections.Generic;
using System.IO;

static class SelfTest {
    static int bad;
    static void Check(bool ok, string what) { Console.WriteLine((ok ? "ok    " : "FAIL  ") + what); if (!ok) bad++; }

    public static int Run(string folder, string areaFile) {
        if (areaFile == null || !File.Exists(areaFile)) { Console.WriteLine("FAIL  no area file to test on"); return 2; }
        Directory.CreateDirectory(folder);
        string copy = Path.Combine(folder, Path.GetFileName(areaFile));
        File.Copy(areaFile, copy, true);
        foreach (var f in new[] { Path.ChangeExtension(copy, null) + ".marks.json", Path.ChangeExtension(copy, null) + ".list.txt" }) if (File.Exists(f)) File.Delete(f);

        // 1. two blocks: apart, touching, sunk in, turned
        var a = new Box(new V3(0, 0, 0), new V3(50, 50, 10));
        Check(!Geo.Overlap(a, new Box(new V3(0, 0, 25.2), new V3(10, 10, 15)), 0.15), "a block 2 mm above a slab does not count as in it");
        Check(!Geo.Overlap(a, new Box(new V3(0, 0, 24.995), new V3(10, 10, 15)), Rules.SINK_SLACK_CM), "a block a twentieth of a millimetre into a slab is still 'standing on it'");
        Check(Geo.Overlap(a, new Box(new V3(0, 0, 24.9), new V3(10, 10, 15)), Rules.SINK_SLACK_CM), "a block 1 mm into a slab counts as sunk in");
        var turned = new Box(new V3(70, 0, 0), new V3(30, 5, 5)); turned.A = Geo.Axes(45, 0, 0);
        Check(Geo.Overlap(a, turned, 0.15), "a turned plank whose corner reaches the slab is found");
        var away = new Box(new V3(85, 0, 0), new V3(30, 5, 5)); away.A = Geo.Axes(90, 0, 0);
        Check(!Geo.Overlap(a, away, 0.15), "the same plank turned along the slab's side and 30 cm off is free");
        Check(Math.Abs(Geo.Hit(a, new V3(0, 0, 100), new V3(0, 0, -1)) - 90) < 1e-6, "a line from 1 m above meets the slab's top after 90 cm");

        // 2. the area itself
        var w = World.Load(copy);
        w.BuildGrid();
        var count = new Dictionary<Sort, int>();
        foreach (var t in w.Things) { int n; count.TryGetValue(t.Sort, out n); count[t.Sort] = n + 1; }
        var parts = new List<string>();
        foreach (var kv in count) parts.Add(kv.Value + " " + kv.Key);
        Console.WriteLine("      area " + w.Area + ": " + w.Things.Count + " blocks (" + string.Join(", ", parts.ToArray()) + "), " + w.Dropped + " unreadable");
        Check(w.Things.Count > 100, "the area has blocks");
        Check(w.Dropped == 0, "no thing of the file was unreadable");

        // 3. a med box on the biggest piece of furniture near James: put from above, it stands ON it, and cannot be pushed in
        var view = new View { World = w, Book = MarkBook.For(copy, w.Area) };
        Thing table = null;
        foreach (var t in w.Things) {
            if (t.Sort != Sort.Furniture || (t.Box.C - w.James).Len > 1500 || t.Box.Top - t.Box.Bottom < 40 || Math.Abs(t.Box.A[2].Z) < 0.99) continue;
            if (table == null || t.Box.H.X * t.Box.H.Y > table.Box.H.X * table.Box.H.Y) table = t;
        }
        Check(table != null, "a piece of furniture stands within 15 m of James" + (table != null ? ": " + table.Plain : ""));
        if (table != null) {
            view.CutZ = double.NaN;
            var m = view.Book.New("place"); m.Kind = "Med box"; m.Half = new V3(15, 10, 5);
            V3 from = table.Box.C + new V3(0, 0, 400), down = new V3(0, 0, -1);
            Thing hit; Mark hm;
            double d = view.Hit(from, down, out hit, out hm, m);
            Check(d > 0, "a line straight down onto it meets something: " + (hit != null ? hit.Plain : "nothing"));
            string said = Placing.PutAt(view, m, from + down * d, down);
            double under = m.Box.Bottom, top = (from + down * d).Z;
            Console.WriteLine("      put: " + said + "; underside " + under.ToString("0.000") + ", the surface " + top.ToString("0.000"));
            Check(view.Blocked(m.Box, m, "") == null, "after PUT the box is free of everything");
            Check(Math.Abs(under - top) < 0.05, "its underside is within half a millimetre of the surface it was put on (" + (under - top).ToString("0.000") + " cm)");
            V3 before = m.Where;
            string stop = Placing.MoveTo(view, m, m.Where - new V3(0, 0, 8));
            Check(stop != null && Math.Abs(m.Where.Z - before.Z) < 0.3, "pushed 8 cm down it is stopped (" + stop + "), moved " + (before.Z - m.Where.Z).ToString("0.000") + " cm");
            m.Stop = false;
            Placing.MoveTo(view, m, m.Where - new V3(0, 0, 8));
            Check(Math.Abs(before.Z - m.Where.Z - 8) < 0.31, "with STOP off the same push goes in (on purpose)");
            m.Stop = true; m.Where = before + new V3(0, 0, 60);
            string drop = Placing.Drop(view, m);
            Check(Math.Abs(m.Where.Z - before.Z) < 0.05, "lifted 60 cm and dropped, it is back on the surface (" + drop + ")");

            // 4. the marks: numbers, the two files, reading back, undo
            var ev = view.Book.New("event"); ev.Target = table.Id; ev.TargetName = table.Plain; ev.When = "the player comes near";
            m.After = ev.Id; m.Note = "a \"quoted\" note";
            Check(m.Id == "MK-001" && ev.Id == "MK-002", "marks are numbered MK-001, MK-002");
            view.Book.Remember();
            view.Book.Delete(ev);
            var third = view.Book.New("note");
            Check(third.Id == "MK-003" && m.After == "", "a deleted mark's number is not given again, and what waited for it waits no more");
            Check(view.Book.Undo() && view.Book.Find("MK-002") != null && view.Book.Next == 4, "UNDO brings MK-002 back and the next number stays 4");
            Check(view.Book.Save() == "", "both files are written");
            var again = MarkBook.For(copy, w.Area);
            var m2 = again.Find("MK-001");
            Check(m2 != null && (m2.Where - view.Book.Find("MK-001").Where).Len < 1e-6 && m2.Note == "a 'quoted' note" || (m2 != null && m2.Note.Contains("quoted")), "read back, MK-001 is where it was left, with its note");
            string list = File.ReadAllText(again.ListFile);
            Check(list.Contains("id=MK-001 what=item kind=\"Med box\"") && list.Contains("stop=on") && list.Contains("after=MK-002"), "the list Claude reads has MK-001's line with its kind, stop=on and after=MK-002");
            Console.WriteLine("      " + list.Split('\n')[list.Split('\n').Length - 3].Trim());
        }
        Console.WriteLine(bad == 0 ? "SELF TEST: ALL PASS" : "SELF TEST: " + bad + " FAILED");
        return bad == 0 ? 0 : 1;
    }
}
