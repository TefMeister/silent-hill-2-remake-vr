// Places.cs -- wiremesh's "places": where the game's wires hang, read from the level files (row SH2-065, 2026-12-28).
// One line per component whose mesh lies in a CableSystem folder:
//   level | component type | actor | mesh | x y z | pitch yaw roll | sx sy sz | instances
// A component's own transform is relative to its attach parent, so the parents are walked and multiplied.
using CUE4Parse.FileProvider;
using CUE4Parse.UE4.Assets.Exports;
using CUE4Parse.UE4.Assets.Objects;
using CUE4Parse.UE4.Objects.Core.Math;
using CUE4Parse.UE4.Objects.UObject;
using System.Collections.Concurrent;
using System.Globalization;

static class Places {
    static readonly CultureInfo Inv = CultureInfo.InvariantCulture;

    static FTransform Own(UObject c) => new(
        c.GetOrDefault("RelativeRotation", new FRotator(0f, 0f, 0f)),
        c.GetOrDefault("RelativeLocation", new FVector(0f, 0f, 0f)),
        c.GetOrDefault("RelativeScale3D", new FVector(1f, 1f, 1f)));

    static FTransform World(UObject c) {
        var t = Own(c);
        var up = c.GetOrDefault<FPackageIndex>("AttachParent", null);
        for (int i = 0; i < 16 && up != null && !up.IsNull; i++) {
            if (!up.TryLoad(out var p) || p == null) break;
            t *= Own(p);
            up = p.GetOrDefault<FPackageIndex>("AttachParent", null);
        }
        return t;
    }

    // things <paks> <usmap> <out file> <level name part> <class word,class word>: every export of those classes with its place and all it carries
    // as text (2026-12-31, SH2-208: which vaults, crawls and gaps have a way across for the enemies)
    public static int Things(DefaultFileProvider provider, string[] args) {
        var words = args[5].Split(',');
        var maps = provider.Files.Keys.Where(k => k.EndsWith(".umap", StringComparison.OrdinalIgnoreCase) && k.Contains(args[4], StringComparison.OrdinalIgnoreCase)).ToList();
        var lines = new ConcurrentBag<string>();
        int bad = 0;
        Parallel.ForEach(maps, new ParallelOptions { MaxDegreeOfParallelism = 4 }, m => {
            try {
                var level = Path.GetFileNameWithoutExtension(m);
                foreach (var e in provider.LoadPackage(m).GetExports()) {
                    var type = e.ExportType;
                    if (type == null || !words.Any(w => type.Contains(w, StringComparison.OrdinalIgnoreCase))) continue;
                    var root = e.GetOrDefault<FPackageIndex>("RootComponent", null);
                    var c = root != null && !root.IsNull && root.TryLoad(out var r0) && r0 != null ? r0 : e;
                    var t = World(c);
                    var r = t.Rotator();
                    var text = Newtonsoft.Json.JsonConvert.SerializeObject(e.Properties.Where(p => !p.Name.Text.StartsWith("UCS") && p.Name.Text != "BlueprintCreatedComponents").Select(p => { var s = p.Tag?.ToString() ?? ""; return p.Name.Text + "=" + (s.Contains("FStructFallback") ? Newtonsoft.Json.JsonConvert.SerializeObject(p.Tag) : s); }));
                    lines.Add(string.Format(Inv, "{0}|{1}|{2}|{3}|{4:0.#} {5:0.#} {6:0.#}|{7:0.#}|{8:0.##} {9:0.##} {10:0.##}|{11}",
                        level, type, e.Outer?.Name, e.Name, t.Translation.X, t.Translation.Y, t.Translation.Z, r.Yaw, t.Scale3D.X, t.Scale3D.Y, t.Scale3D.Z, text.Substring(0, Math.Min(9000, text.Length))));
                }
            } catch (Exception ex) { Interlocked.Increment(ref bad); lines.Add($"#bad|{m}|{ex.GetType().Name}: {ex.Message}"); }
        });
        File.WriteAllLines(args[3], lines.OrderBy(l => l, StringComparer.Ordinal));
        Console.WriteLine($"{maps.Count} levels read, {bad} failed, {lines.Count} lines");
        return 0;
    }

    public static int Run(DefaultFileProvider provider, string[] args) {
        var filter = args.Length > 4 ? args[4] : "";
        var word = args.Length > 5 ? args[5] : "/CableSystem/";   // 2026-12-31 (SH2-198): any mesh of a room, "*" = every mesh
        var cable = word == "/CableSystem/";
        var maps = provider.Files.Keys.Where(k => k.EndsWith(".umap", StringComparison.OrdinalIgnoreCase) && k.Contains(filter, StringComparison.OrdinalIgnoreCase)).ToList();
        var lines = new ConcurrentBag<string>();
        int bad = 0, done = 0;
        // four at a time: the PC may be running a game beside this
        Parallel.ForEach(maps, new ParallelOptions { MaxDegreeOfParallelism = 4 }, m => {
            try {
                var pkg = provider.LoadPackage(m);
                var level = Path.GetFileNameWithoutExtension(m);
                foreach (var e in pkg.GetExports()) {
                    if (e.ExportType == null) continue;
                    var type = e.ExportType;
                    if (!type.EndsWith("MeshComponent") && !(cable && type.Contains("Cable"))) continue;
                    var idx = e.GetOrDefault<FPackageIndex>("StaticMesh", null);
                    var mesh = idx != null && !idx.IsNull ? idx.ResolvedObject?.GetPathName() ?? "" : "";
                    if (word != "*" && !mesh.Contains(word, StringComparison.OrdinalIgnoreCase) && !(cable && type.Contains("Cable"))) continue;
                    var t = World(e);
                    var r = t.Rotator();
                    var n = (e as CUE4Parse.UE4.Assets.Exports.Component.StaticMesh.UInstancedStaticMeshComponent)?.PerInstanceSMData?.Length ?? 0;
                    lines.Add(string.Format(Inv, "{0}|{1}|{2}|{3}|{4:0.#} {5:0.#} {6:0.#}|{7:0.##} {8:0.##} {9:0.##}|{10:0.###} {11:0.###} {12:0.###}|{13}",
                        level, type, e.Outer?.Name, mesh, t.Translation.X, t.Translation.Y, t.Translation.Z, r.Pitch, r.Yaw, r.Roll, t.Scale3D.X, t.Scale3D.Y, t.Scale3D.Z, n));
                }
            } catch (Exception ex) { Interlocked.Increment(ref bad); lines.Add($"#bad|{m}|{ex.GetType().Name}: {ex.Message}"); }
            Interlocked.Increment(ref done);
        });
        File.WriteAllLines(args[3], lines.OrderBy(l => l, StringComparer.Ordinal));
        Console.WriteLine($"{done} levels read, {bad} failed, {lines.Count} lines");
        return 0;
    }
}
