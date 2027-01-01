// Term.cs -- Enhanced VR Presence: the terminal look (Tefa, 2026-12-06: "if possible, please make it the whole app look like
// these sessions here, matrix and fallout 3 terminals themed"). Green on black, one monospace font, nothing that moves (the
// family rule for helper windows: no animations, no scan lines; they cost VR frames when shown through Window View).
//
// The kit (kit\Skin.cs) is a COPY of hand-poser-vr's and is not edited here: its slider keeps its own colours in static
// fields, so Kit() sets those few for this window's process only. Every other colour in the app comes from here.
using System;
using System.Drawing;
using System.Reflection;
using System.Drawing.Text;
using System.Runtime.InteropServices;

static class Term {
    public static Color Back;
    public static Color BoxTint;         // a band's box (solid: no picture behind it)
    public static Color Ink;
    public static Color Dim;
    public static Color Off;               // a greyed-out button's words: a slightly darker green (Tefa 2026-12-06)
    public static Color OffEdge;            // and its edge
    public static Color Good;
    public static Color Warn;              // amber, as the Fallout terminals
    public static Color Bad;
    public static Color ButtonBack;
    public static Color Edge;
    public static Color Lit;                 // the open tab, the move under way
    public static Color Help;              // HELP & INFO's text: dark yellow, bold
    public static Color HelpBack;
    public static Theme Now;                                                       // the theme in use (Themes.cs)
    public static void Use(Theme t) {
        Now = t;
        Back = t.Back; BoxTint = t.BoxTint; Ink = t.Ink; Dim = t.Dim; Off = t.Off; OffEdge = t.OffEdge; Good = t.Good; Warn = t.Warn;
        Bad = t.Bad; ButtonBack = t.ButtonBack; Edge = t.Edge; Lit = t.Lit; Help = t.Help; HelpBack = t.HelpBack;
    }
    static Term() { Use(Theme.All[0]); }
    // 2026-12-18 (RE8-195, Tefa from the samples picture: "nr 5 font Chakra Petch"; the font before it was "too wide"): the
    // app's font is Chakra Petch (Google Fonts, SIL Open Font License 1.1: free to ship with its licence,
    // app/fonts/ChakraPetch-OFL.txt), Medium for the words and Bold for the bold ones. Built into the exe (build.bat /resource)
    // and registered for this process only, for GDI+ and for GDI (TextRenderer) both. At the same size it is a little
    // narrower than Consolas, so its sizes are used as they are. If it cannot load: Consolas, as before.
    public const string FALLBACK = "Consolas";
    static FontFamily family, boldFamily;
    static bool tried;
    static readonly PrivateFontCollection fonts = new PrivateFontCollection();
    [DllImport("gdi32.dll")] static extern IntPtr AddFontMemResourceEx(IntPtr pbFont, uint cbFont, IntPtr pdv, ref uint pcFonts);
    static FontFamily Add(string resource) {
        try {
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream(resource)) {
                if (s == null) return null;
                var bytes = new byte[s.Length];
                int got = 0; while (got < bytes.Length) { int n = s.Read(bytes, got, bytes.Length - got); if (n <= 0) break; got += n; }
                IntPtr p = Marshal.AllocCoTaskMem(bytes.Length);       // kept for the life of the process (the fonts use it)
                Marshal.Copy(bytes, 0, p, bytes.Length);
                uint count = 0;
                AddFontMemResourceEx(p, (uint)bytes.Length, IntPtr.Zero, ref count);
                var before = new System.Collections.Generic.HashSet<string>();
                foreach (var f in fonts.Families) before.Add(f.Name);
                fonts.AddMemoryFont(p, bytes.Length);
                foreach (var f in fonts.Families) if (!before.Contains(f.Name)) return f;
                return null;
            }
        } catch (Exception) { return null; }
    }
    static void Load() {
        if (tried) return;
        tried = true;
        family = Add("ChakraPetch-Medium.ttf");
        var bold = Add("ChakraPetch-Bold.ttf");
        // the Bold file is the family "Chakra Petch" with its bold face; the Medium file a family of its own
        if (bold == null) foreach (var f in fonts.Families) if (f.Name == "Chakra Petch") bold = f;
        boldFamily = bold != null && bold.IsStyleAvailable(FontStyle.Bold) ? bold : null;
        if (family == null) family = new FontFamily(FALLBACK);
    }
    public static string FontName { get { Load(); return family.Name; } }
    public static Font F(float size) { Load(); return new Font(family, size); }
    public static Font Bold(float size) {
        Load();
        if (boldFamily != null) return new Font(boldFamily, size, FontStyle.Bold);
        return family.IsStyleAvailable(FontStyle.Bold) ? new Font(family, size, FontStyle.Bold) : new Font(family, size);
    }

    // 2026-12-18 (RE8-188, Tefa: "every button's words start with a capital (each word: Left Hand, Sort Layout)"): a button's
    // words, each with a capital and the rest small; the controller's and the guns' short names stay as they are (LG, F3, LEMI)
    static readonly string[] KEEP = { "LG", "LT", "RG", "RT", "LB", "RB", "A", "B", "X", "Y", "EVP", "LEMI", "WCX", "VR", "UI", "OK", "MCP", "IK", "ID" };
    public static string Title(string text) {
        if (string.IsNullOrEmpty(text)) return text;
        var sb = new System.Text.StringBuilder(text.Length);
        int i = 0;
        while (i < text.Length) {
            if (!char.IsLetterOrDigit(text[i])) { sb.Append(text[i]); i++; continue; }
            int j = i;
            while (j < text.Length && (char.IsLetterOrDigit(text[j]) || text[j] == '\'' || text[j] == '.' || text[j] == '-')) j++;
            sb.Append(Word(text.Substring(i, j - i)));
            i = j;
        }
        return sb.ToString();
    }
    static string Word(string w) {
        if (Array.IndexOf(KEEP, w) >= 0) return w;
        foreach (char c in w) if (char.IsDigit(c)) return w;                   // F3, M1897, 40 (the guns' and keys' own)
        if (w == "cm" || w == "mm") return w;                                   // units stay small
        if ((w.IndexOf('-') >= 0 || w.IndexOf('.') >= 0) && w == w.ToUpperInvariant()) return w;   // USM-AI, S.T.A.K.E.
        return char.ToUpperInvariant(w[0]) + w.Substring(1).ToLowerInvariant();
    }

    // the kit's slider in the theme's colours: its static colours, for this process only
    public static void Kit() {
        Set(typeof(FancySlider), "TrackBack", Now.TrackBack);
        Set(typeof(FancySlider), "TrackEdge", Edge);
        Set(typeof(FancySlider), "FillA", Now.FillA);
        Set(typeof(FancySlider), "FillB", Now.FillB);
        Set(typeof(FancySlider), "ThumbFace", Now.Thumb);
        Set(typeof(FancySlider), "Off", Now.SliderOff);
    }
    static void Set(Type t, string name, Color c) {
        try { var f = t.GetField(name, BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic); if (f != null) f.SetValue(null, c); } catch (Exception) { }
    }
}
