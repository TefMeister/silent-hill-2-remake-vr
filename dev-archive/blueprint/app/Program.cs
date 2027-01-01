// Program.cs -- Gameworld Blueprint: the start. [ID SH2-185]
//   GameworldBlueprint.exe                        the window, on the area read last
//   GameworldBlueprint.exe <area file>            the window, on that area
//   GameworldBlueprint.exe --selftest <folder>    the rules checked on a COPY of an area in <folder> (no window, no real marks touched)
//   GameworldBlueprint.exe --shot <png> <area file> [x y z yaw pitch]   one picture of the area, for checking the drawing
//   GameworldBlueprint.exe --uitest <folder> [area file]   the window's own buttons pressed by the program on a COPY of an area (no mouse)
// The areas and the marks live outside every repo (the game's own layout is not ours to upload): --root <folder> or
// D:\Gameworld Blueprint, one folder per game, its areas in "areas".
using System;
using System.IO;
using System.Windows.Forms;

static class Setup {
    public static string Root = @"D:\Gameworld Blueprint\settings\setup";        // Themes.cs keeps theme.txt beside this
}

static class Program {
    public const string DEFAULT_ROOT = @"D:\Gameworld Blueprint";

    static string Newest(string root) {
        string best = null; DateTime at = DateTime.MinValue;
        try {
            foreach (var game in Directory.GetDirectories(root)) {
                string dir = Path.Combine(game, "areas");
                if (!Directory.Exists(dir)) continue;
                foreach (var f in Directory.GetFiles(dir, "*.json")) {
                    if (f.EndsWith(".marks.json", StringComparison.OrdinalIgnoreCase)) continue;
                    var t = File.GetLastWriteTime(f);
                    if (t > at) { at = t; best = f; }
                }
            }
        } catch (Exception) { }
        return best;
    }

    [STAThread]
    static int Main(string[] args) {
        string root = DEFAULT_ROOT, area = null, selftest = null, shot = null, uitest = null;
        var rest = new System.Collections.Generic.List<string>();
        for (int i = 0; i < args.Length; i++) {
            if (args[i] == "--root" && i + 1 < args.Length) root = args[++i];
            else if (args[i] == "--selftest" && i + 1 < args.Length) selftest = args[++i];
            else if (args[i] == "--shot" && i + 1 < args.Length) shot = args[++i];
            else if (args[i] == "--uitest" && i + 1 < args.Length) uitest = args[++i];
            else rest.Add(args[i]);
        }
        if (rest.Count > 0) area = rest[0];
        Setup.Root = Path.Combine(root, "settings", "setup");
        if (selftest != null) return SelfTest.Run(selftest, area ?? Newest(root));
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        if (area == null) area = Newest(root);
        if (uitest != null) {                                                    // the window's own buttons, on a COPY of the area in that folder
            if (area == null) return 2;
            Directory.CreateDirectory(uitest);
            string copy = Path.Combine(uitest, Path.GetFileName(area));
            File.Copy(area, copy, true);
            foreach (var f in new[] { Path.ChangeExtension(copy, null) + ".marks.json", Path.ChangeExtension(copy, null) + ".list.txt" }) if (File.Exists(f)) File.Delete(f);
            var tw = new MainWindow(root, copy) { Quiet = true };
            tw.Show(); Application.DoEvents();
            var log = tw.UiTest(Path.Combine(uitest, "uitest.png"));
            tw.Close();
            bool bad = false;
            foreach (var l in log) { Console.WriteLine(l); if (l.StartsWith("FAIL")) bad = true; }
            Console.WriteLine(bad ? "WINDOW TEST: FAILED" : "WINDOW TEST: ALL PASS");
            return bad ? 1 : 0;
        }
        var w = new MainWindow(root, area);
        if (shot != null) {
            w.Quiet = true;
            w.Show();
            Application.DoEvents();
            if (rest.Count >= 6) {
                var inv = Geo.Inv;
                w.view.Eye = new V3(double.Parse(rest[1], inv), double.Parse(rest[2], inv), double.Parse(rest[3], inv));
                w.view.Yaw = double.Parse(rest[4], inv); w.view.Pitch = double.Parse(rest[5], inv);
            }
            w.ShotTo(shot);
            w.Close();
            return 0;
        }
        Application.Run(w);
        return 0;
    }
}
