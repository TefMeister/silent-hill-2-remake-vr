// wiremesh -- reads the game's own power-line meshes from the user's own game files (row SH2-065).
// list <paks dir>                      : every package whose name has "Cable" in it
// dump <paks dir> <usmap> <out dir>    : each cable mesh's LOD0 points and triangles, one text file per mesh
// Nothing of the game's goes into the repo: the output folder lives outside it.
using CUE4Parse.Compression;
using CUE4Parse.FileProvider;
using CUE4Parse.MappingsProvider.Usmap;
using CUE4Parse.UE4.Assets.Exports.StaticMesh;
using CUE4Parse.UE4.Versions;
using System.Globalization;
using System.Reflection;

var mode = args.Length > 0 ? args[0] : "";
if (args.Length < 2) { Console.WriteLine("wiremesh list <paks dir> | dump <paks dir> <usmap> <out dir> [name filter]"); return 1; }
var provider = new DefaultFileProvider(args[1], SearchOption.TopDirectoryOnly, true, new VersionContainer(EGame.GAME_SilentHill2Remake));
if (mode == "dump" || mode == "mats") provider.MappingsContainer = new FileUsmapTypeMappingsProvider(args[2]);
provider.Initialize();
provider.Mount();
var cables = provider.Files.Keys.Where(k => k.Contains("Cable", StringComparison.OrdinalIgnoreCase) && k.EndsWith(".uasset", StringComparison.OrdinalIgnoreCase)).OrderBy(k => k).ToList();
if (mode == "list") {
    Console.WriteLine($"{provider.Files.Count} files, {cables.Count} with Cable in the name");
    foreach (var c in cables) Console.WriteLine(c);
    return 0;
}
if (mode == "mats") {
    // mats <paks> <usmap> <mesh name part>: the materials on one cable mesh, their parents and their parameters
    var want = args.Length > 3 ? args[3] : "MERGED_CableConnect_BP_Lv_EastCity_13";
    var oo = Path.Combine(AppContext.BaseDirectory, OodleHelper.OODLE_NAME_CURRENT);
    if (!File.Exists(oo)) OodleHelper.DownloadOodleDll(ref oo);
    OodleHelper.Initialize(oo);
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
var oodle = Path.Combine(AppContext.BaseDirectory, OodleHelper.OODLE_NAME_CURRENT);
if (!File.Exists(oodle)) OodleHelper.DownloadOodleDll(ref oodle);
OodleHelper.Initialize(oodle);
var outDir = args[3];
Directory.CreateDirectory(outDir);
var filter = args.Length > 4 ? args[4] : "SM_MERGED_CableConnect";
int ok = 0, bad = 0;
foreach (var c in cables.Where(k => k.Contains(filter, StringComparison.OrdinalIgnoreCase))) {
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
