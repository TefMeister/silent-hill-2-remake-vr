// wiremesh -- reads the game's own power-line meshes from the user's own game files (row SH2-065).
// list <paks dir>                      : every package whose name has "Cable" in it
// dump <paks dir> <usmap> <out dir>    : each cable mesh's LOD0 points and triangles, one text file per mesh
// mats <paks dir> <usmap> [mesh name part] : the materials on one mesh, their parents and their parameters
// Nothing of the game's goes into the repo: the output folder lives outside it.
// imp <paks dir> <usmap> <package name>... : what a package imports and its exports as text; the raw bytes and the names beside it (in the
//                                            current folder: run it outside the repo)
// maps <paks dir>                      : every level file of the game (.umap)
// places <paks dir> <usmap> <out file> [level name part] : where every wire of the cable system hangs in the world: one line per
//                                            component of a level that shows a mesh out of a CableSystem folder (2026-12-28, SH2-065)
//                                            6th word: another part of the mesh path, or * for every mesh of the level (2026-12-31)
// things <paks dir> <usmap> <out file> <level name part> <class word,...> : every actor or part of those classes, its place and its set values
// script <paks dir> <usmap> <package name>... : what the functions of a game script do, step by step, as text (2026-12-31, SH2-198); rows of a table too
// NEVER ONLINE (2026-12-25): the reader fetches a native unpacking library from the internet by itself when it has none; every download
// goes through the checks (safe_get.py) or not at all, so all web access is shut off below and its own C# unpacker does the work.
using CUE4Parse.Compression;
using CUE4Parse.FileProvider;
using CUE4Parse.MappingsProvider.Usmap;
using CUE4Parse.UE4.Assets.Exports.StaticMesh;
using CUE4Parse.UE4.Versions;
using System.Globalization;
using System.Reflection;

System.Net.Http.HttpClient.DefaultProxy = new System.Net.WebProxy("http://127.0.0.1:9");   // nobody listens there: no request leaves the PC
var mode = args.Length > 0 ? args[0] : "";
if (args.Length < 2) { Console.WriteLine("wiremesh list <paks dir> | dump <paks dir> <usmap> <out dir> [name filter]"); return 1; }
var provider = new DefaultFileProvider(args[1], SearchOption.TopDirectoryOnly, true, new VersionContainer(EGame.GAME_SilentHill2Remake));
if (mode == "dump" || mode == "mats" || mode == "imp" || mode == "places" || mode == "things" || mode == "script") provider.MappingsContainer = new FileUsmapTypeMappingsProvider(args[2]);
if (mode == "script") provider.ReadScriptData = true;
provider.Initialize();
provider.Mount();
var cables = provider.Files.Keys.Where(k => k.Contains("Cable", StringComparison.OrdinalIgnoreCase) && k.EndsWith(".uasset", StringComparison.OrdinalIgnoreCase)).OrderBy(k => k).ToList();
if (mode == "list") {
    Console.WriteLine($"{provider.Files.Count} files, {cables.Count} with Cable in the name");
    foreach (var c in cables) Console.WriteLine(c);
    return 0;
}
if (mode == "maps") {
    foreach (var m in provider.Files.Keys.Where(k => k.EndsWith(".umap", StringComparison.OrdinalIgnoreCase)).OrderBy(k => k)) Console.WriteLine($"{provider.Files[m].Size} {m}");
    return 0;
}
if (mode == "places") return Places.Run(provider, args);
if (mode == "things") return Places.Things(provider, args);
if (mode == "script") {
    foreach (var name in args.Skip(3)) {
        var file = provider.Files.Keys.FirstOrDefault(k => k.EndsWith("/" + name + ".uasset", StringComparison.OrdinalIgnoreCase));
        if (file == null) { Console.WriteLine("not found: " + name); continue; }
        Console.WriteLine("== " + file);
        foreach (var e in provider.LoadPackage(file).GetExports()) {
            if (e is CUE4Parse.UE4.Assets.Exports.Engine.UDataTable dt) { foreach (var r in dt.RowMap) Console.WriteLine("row " + r.Key.Text + " " + Newtonsoft.Json.JsonConvert.SerializeObject(r.Value, Newtonsoft.Json.Formatting.None)); continue; }
            var t = Newtonsoft.Json.JsonConvert.SerializeObject(e, Newtonsoft.Json.Formatting.None);
            if (e is CUE4Parse.UE4.Objects.UObject.UFunction || t.Contains("ScriptBytecode")) Console.WriteLine("function " + e.Name + " " + t);
            else Console.WriteLine("export " + e.ExportType + " " + e.Name + " " + t.Substring(0, Math.Min(1500, t.Length)));
        }
    }
    return 0;
}
if (mode == "imp") {
    foreach (var name in args.Skip(3)) {
        var file = provider.Files.Keys.FirstOrDefault(k => k.EndsWith(name + ".uasset", StringComparison.OrdinalIgnoreCase));
        if (file == null) { Console.WriteLine("not found: " + name); continue; }
        var p = provider.LoadPackage(file);
        File.WriteAllBytes(Path.GetFileName(file) + ".bin", provider.SaveAsset(file));
        Console.WriteLine("== " + file + " " + p.GetType().Name);
        if (p is CUE4Parse.UE4.Assets.IoPackage io) foreach (var ip in io.ImportedPackages.Value) Console.WriteLine("  imports " + ip?.Name);
        if (p is CUE4Parse.UE4.Assets.IoPackage io2) File.WriteAllLines(Path.GetFileName(file) + ".names", io2.NameMap.Select((n, i) => i + " " + n.Name));
        foreach (var e in p.GetExports()) {
            Console.WriteLine($"  export {e.ExportType} {e.Name}");
            var t = Newtonsoft.Json.JsonConvert.SerializeObject(e, Newtonsoft.Json.Formatting.None);
            Console.WriteLine("    " + t.Substring(0, Math.Min(60000, t.Length)));
        }
    }
    return 0;
}
if (mode == "mats") {
    // mats <paks> <usmap> <mesh name part>: the materials on one cable mesh, their parents and their parameters
    var want = args.Length > 3 ? args[3] : "MERGED_CableConnect_BP_Lv_EastCity_13";
    var c = cables.First(k => k.Contains(want, StringComparison.OrdinalIgnoreCase));
    var pkg = c[..^".uasset".Length];
    var mesh = provider.LoadPackageObject<UStaticMesh>(pkg + "." + Path.GetFileName(pkg));
    foreach (var sm in mesh.StaticMaterials) {
        var mi = sm.MaterialInterface?.Load();
        Console.WriteLine($"slot {sm.MaterialSlotName}: {mi?.GetPathName()}");
        var cur = mi;
        for (int depth = 0; cur != null && depth < 6; depth++) {
            Console.WriteLine($"  {cur.ExportType} {cur.GetPathName()}");
            if (cur is CUE4Parse.UE4.Assets.Exports.Material.UMaterialInstance inst) {
                foreach (var prop in inst.Properties) Console.WriteLine($"    {prop.Name} = {Newtonsoft.Json.JsonConvert.SerializeObject(prop.Tag)}".Substring(0, Math.Min(400, $"    {prop.Name} = {Newtonsoft.Json.JsonConvert.SerializeObject(prop.Tag)}".Length)));
                cur = inst.Parent?.Load() as CUE4Parse.UE4.Assets.Exports.Material.UMaterialInterface;
            } else {
                foreach (var prop in cur.Properties) { var t = $"    {prop.Name} = {Newtonsoft.Json.JsonConvert.SerializeObject(prop.Tag)}"; Console.WriteLine(t.Substring(0, Math.Min(300, t.Length))); }
                break;
            }
        }
    }
    return 0;
}
if (mode != "dump" || args.Length < 4) return 1;
var outDir = args[3];
Directory.CreateDirectory(outDir);
var filter = args.Length > 4 ? args[4] : "SM_MERGED_CableConnect";
int ok = 0, bad = 0;
// a 6th word "any" (2026-12-31, SH2-198): the names (comma between) are looked for in every model of the game, not only the cables; whole names
var pick = args.Length > 5 && args[5] == "any"
    ? provider.Files.Keys.Where(k => filter.Split(',').Any(n => k.EndsWith("/" + n + ".uasset", StringComparison.OrdinalIgnoreCase))).ToList()
    : cables.Where(k => k.Contains(filter, StringComparison.OrdinalIgnoreCase)).ToList();
foreach (var c in pick) {
    try {
        var pkg = c[..^".uasset".Length];
        var mesh = provider.LoadPackageObject<UStaticMesh>(pkg + "." + Path.GetFileName(pkg));
        var lod = mesh.RenderData?.LODs?.FirstOrDefault(l => !l.SkipLod && l.PositionVertexBuffer != null);
        if (lod == null) { Console.WriteLine($"no LOD: {c}"); bad++; continue; }
        var ib = lod.IndexBuffer;
        int[] idx = ReadIndices(ib);
        var inv = CultureInfo.InvariantCulture;
        using var w = new StreamWriter(Path.Combine(outDir, Path.GetFileName(pkg) + ".txt"));
        w.WriteLine($"# {pkg} verts {lod.PositionVertexBuffer.Verts.Length} tris {idx.Length / 3}");
        foreach (var v in lod.PositionVertexBuffer.Verts) w.WriteLine(string.Format(inv, "v {0:0.###} {1:0.###} {2:0.###}", v.X, v.Y, v.Z));
        for (int i = 0; i + 2 < idx.Length; i += 3) w.WriteLine($"f {idx[i]} {idx[i + 1]} {idx[i + 2]}");
        ok++;
    } catch (Exception e) { Console.WriteLine($"failed: {c}: {e.GetType().Name}: {e.Message}"); bad++; }
}
Console.WriteLine($"dumped {ok}, failed {bad}");
return bad > 0 && ok == 0 ? 2 : 0;

static int[] ReadIndices(FRawStaticIndexBuffer ib) {
    // the index arrays are not public in every CUE4Parse version: read whichever field holds them
    foreach (var f in typeof(FRawStaticIndexBuffer).GetFields(BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance)) {
        var v = f.GetValue(ib);
        if (v is int[] a && a.Length > 0) return a;
        if (v is uint[] u && u.Length > 0) return u.Select(x => (int)x).ToArray();
        if (v is ushort[] s && s.Length > 0) return s.Select(x => (int)x).ToArray();
    }
    foreach (var p in typeof(FRawStaticIndexBuffer).GetProperties(BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance)) {
        var v = p.GetValue(ib);
        if (v is int[] a && a.Length > 0) return a;
        if (v is uint[] u && u.Length > 0) return u.Select(x => (int)x).ToArray();
        if (v is ushort[] s && s.Length > 0) return s.Select(x => (int)x).ToArray();
    }
    return Array.Empty<int>();
}
