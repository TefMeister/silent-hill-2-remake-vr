// Themes.cs -- Enhanced VR Presence (2026-12-06): COLOUR THEMES. Tefa: "can you come up with different colour themes for the app?
// ... search the internet about what colours go well together and make different themes and a button for it next to load
// setup. i am not very good with deciding colours".
//
// Each theme is a well-known, tried palette (not colours made up here), all dark (the app sits beside a dark game and is used
// through Window View too), each with one bright ink for words, a dimmer one for what is greyed or less important, and its
// own colours for good / warning / bad and for the help box:
//   Terminal green   the app's first look (Tefa 2026-12-06: "matrix and fallout 3 terminals themed")
//   Fallout amber    the same terminal, in the amber of the old monitors
//   Nord             Arctic Studio's Nord: calm, cool, low in saturation (nordtheme.com)
//   Dracula          Dracula: dark, high in contrast, purple and pink (draculatheme.com)
//   Gruvbox          gruvbox dark: warm browns and yellows, retro (github.com/morhetz/gruvbox)
//   Catppuccin       Catppuccin Mocha: soft pastels on a deep blue-grey (catppuccin.com)
//   Village          blood red and bone, for Resident Evil Village
// Solarized was left out: reviews of it name its low contrast. The THEME button (beside LOAD SETUP) goes to the next one; the
// choice is kept in Documents\Enhanced VR Presence\theme.txt.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Windows.Forms;

class Theme {
    public string Name;
    public Color Back, BoxTint, Ink, Dim, Good, Warn, Bad, ButtonBack, Edge, Lit, Help, Off, OffEdge, HelpBack;
    public Color TrackBack, FillA, FillB, Thumb, SliderOff;

    static Color H(string hex) { return ColorTranslator.FromHtml(hex); }
    static Theme Make(string name, string back, string box, string ink, string dim, string good, string warn, string bad, string button,
                      string edge, string lit, string help, string off, string offEdge, string helpBack, string fillA, string fillB) {
        return new Theme {
            Name = name, Back = H(back), BoxTint = H(box), Ink = H(ink), Dim = H(dim), Good = H(good), Warn = H(warn), Bad = H(bad),
            ButtonBack = H(button), Edge = H(edge), Lit = H(lit), Help = H(help), Off = H(off), OffEdge = H(offEdge), HelpBack = H(helpBack),
            TrackBack = H(back), FillA = H(fillA), FillB = H(fillB), Thumb = H(ink), SliderOff = H(offEdge),
        };
    }

    //                                   back       box        ink        dim        good       warn       bad        button     edge       lit        help       off        offEdge    helpBack   fillA      fillB
    public static readonly Theme[] All = {
        Make("Terminal green",           "#030904", "#071409", "#60FF80", "#2EA04A", "#60FF80", "#F0BE3C", "#FF6E50", "#08200D", "#24823C", "#1C602C", "#C8A000", "#2C9646", "#164822", "#0A0A04", "#28C85A", "#60FF80"),
        Make("Fallout amber",            "#0A0600", "#160E02", "#FFB642", "#B07A20", "#FFD27A", "#FFE08A", "#FF6A3C", "#201404", "#8A5A14", "#4A300A", "#FFE08A", "#9A6A1C", "#4A3008", "#0A0600", "#C88A28", "#FFB642"),
        Make("Nord",                     "#2E3440", "#3B4252", "#ECEFF4", "#8792A6", "#A3BE8C", "#EBCB8B", "#BF616A", "#434C5E", "#4C566A", "#5E81AC", "#EBCB8B", "#7B8598", "#4C566A", "#2E3440", "#81A1C1", "#88C0D0"),
        Make("Dracula",                  "#21222C", "#282A36", "#F8F8F2", "#8A93C4", "#50FA7B", "#F1FA8C", "#FF5555", "#343746", "#6272A4", "#44475A", "#F1FA8C", "#7A80A8", "#44475A", "#21222C", "#BD93F9", "#FF79C6"),
        Make("Gruvbox",                  "#1D2021", "#282828", "#EBDBB2", "#A89984", "#B8BB26", "#FABD2F", "#FB4934", "#3C3836", "#665C54", "#504945", "#FABD2F", "#8A7F72", "#504945", "#1D2021", "#D79921", "#FE8019"),
        Make("Catppuccin",               "#181825", "#1E1E2E", "#CDD6F4", "#9399B2", "#A6E3A1", "#F9E2AF", "#F38BA8", "#313244", "#585B70", "#45475A", "#F9E2AF", "#7F849C", "#45475A", "#11111B", "#89B4FA", "#CBA6F7"),
        Make("Village",                  "#0C0808", "#160E0E", "#E8DCC8", "#9C8A78", "#C8D08C", "#E0B050", "#E04A3C", "#241414", "#6E2020", "#4A1414", "#E0B050", "#8A7868", "#3A2020", "#0C0808", "#8A2020", "#C83C2C"),
    };
    public static Theme Find(string name) { foreach (var t in All) if (t.Name == name) return t; return All[0]; }
    public Theme Next() { int i = Array.IndexOf(All, this); return All[(i + 1) % All.Length]; }

    static string FilePath { get { return Path.Combine(Path.GetDirectoryName(Setup.Root), "theme.txt"); } }
    public static Theme Saved() { try { return Find(File.Exists(FilePath) ? File.ReadAllText(FilePath).Trim() : ""); } catch (Exception) { return All[0]; } }
    public void Keep() { try { Directory.CreateDirectory(Path.GetDirectoryName(FilePath)); File.WriteAllText(FilePath, Name); } catch (Exception) { } }

    // every colour of the window from one theme to another: each control's own colours that were the old theme's role become the
    // new theme's (the words, the backs, the button edges, the box tints); then the window draws again
    public static void Recolour(Control root, Theme from, Theme to) {
        var map = new Dictionary<int, Color>();
        Action<Color, Color> pair = (a, b) => { if (!map.ContainsKey(a.ToArgb())) map[a.ToArgb()] = b; };
        pair(from.Ink, to.Ink); pair(from.Back, to.Back); pair(from.BoxTint, to.BoxTint); pair(from.Dim, to.Dim);
        pair(from.ButtonBack, to.ButtonBack); pair(from.Edge, to.Edge); pair(from.Lit, to.Lit); pair(from.Good, to.Good);
        pair(from.Warn, to.Warn); pair(from.Bad, to.Bad); pair(from.Help, to.Help); pair(from.Off, to.Off);
        Walk(root, map);
        root.Invalidate(true);
    }
    static void Walk(Control c, Dictionary<int, Color> map) {
        Color v;
        if (c.BackColor.A > 0 && map.TryGetValue(c.BackColor.ToArgb(), out v)) c.BackColor = v;
        if (map.TryGetValue(c.ForeColor.ToArgb(), out v)) c.ForeColor = v;
        var b = c as ButtonBase;
        if (b != null && map.TryGetValue(b.FlatAppearance.BorderColor.ToArgb(), out v)) b.FlatAppearance.BorderColor = v;
        var p = c as SkinPanel;
        if (p != null && p.Tint.A > 0 && map.TryGetValue(Color.FromArgb(255, p.Tint).ToArgb(), out v)) p.Tint = Color.FromArgb(p.Tint.A, v);
        foreach (Control k in c.Controls) Walk(k, map);
    }
}
