// MainWindow.cs -- Gameworld Blueprint: the window and its bands. [ID SH2-185]
// Tefa, 2027-01-01: "EVP layout for this app would work well so you don't have to start inventig how the app window looks,
// just use the buttons and slider placements as much as you can". So, as Enhanced VR Presence: the terminal look and its
// themes, the status line on top, one row of small buttons under it (the keys F1 .. F4 on the first ones), lit buttons for
// what is switched on, rows of label + slider + number, HELP & INFO and THEME at the right end. Wider, never taller: the
// picture at the left, two columns of controls at the right, everything in sight at once (no tabs to hunt through).
//
//   1. the status line                       4. PLACE A NEW THING (the kinds)  and  THE MARKS (the numbered list)
//   2. the top row: camera, what is shown     5. THE PICKED THING: its buttons, its sliders, its words
//   3. the picture (fly: right mouse + W A S D Q E)
// What the buttons do: Actions.cs.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Windows.Forms;

partial class MainWindow : Form {
    const int CW = 1800, CH = 900, ROW_H = 28, TOP_Y = 28, HINT_Y = 60, BODY_Y = 88, COL_W = 340, GAP = 8;
    public View view = new View();
    public World world;
    public MarkBook book;
    GLPanel pic;
    SkinPanel root;
    SkinLabel status, hint, pickedTitle, pickedFacts, listTitle;
    ListBox kindList, markList;
    ComboBox areaBox, poseBox, afterBox, whenBox;
    TextBox noteBox;
    SkinCheckBox stopBox;
    SkinButton placeButton, copyButton, moveButton, removeButton, eventButton, noteButton, dropButton, hereButton, deleteButton, undoButton, goButton, listButton, namesButton, themeButton;
    readonly Dictionary<Sort, SkinButton> sortButtons = new Dictionary<Sort, SkinButton>();
    readonly List<SliderRow> sliders = new List<SliderRow>();
    SliderRow sLeft, sAhead, sUp, sTurn, sTip, sRoll, sSize;
    readonly Timer clock = new Timer { Interval = 15 };
    readonly HashSet<Keys> held = new HashSet<Keys>();
    bool filling;                          // the controls are being filled from a mark: their change events are not the person's
    public string DataRoot;

    class SliderRow { public SkinLabel Name, Number; public FancySlider Slider; public string Unit; public double Per; }

    public MainWindow(string dataRoot, string areaFile) {
        DataRoot = dataRoot;
        Term.Use(Theme.Saved()); Term.Kit();
        Text = "Gameworld Blueprint";
        ClientSize = new Size(CW, CH);
        MinimumSize = new Size(1200, 640);
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Term.Back; ForeColor = Term.Ink; Font = Term.F(10f);
        KeyPreview = true;
        try { Backdrop.Init(this, Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "blueprint.ico"), Term.Back); } catch (Exception) { }
        Build();
        view.Panel = pic; view.Back = Term.Back;
        pic.Draw += view.Render;
        clock.Tick += (s, e) => Fly();
        clock.Start();
        FillAreas(areaFile);
        if (areaFile != null) Open(areaFile);
    }

    SkinButton Button(string text, int x, int y, int w, int h, Action click, Control parent, string help) {
        var b = new TermButton { Text = text, Location = new Point(x, y), Size = new Size(w, h), FlatStyle = FlatStyle.Flat, BackColor = Term.ButtonBack, ForeColor = Term.Ink, Font = Term.F(9.5f) };
        b.FlatAppearance.BorderColor = Term.Edge;
        b.Click += (s, e) => { click(); pic.Focus(); };
        parent.Controls.Add(b);
        Say(b, help);
        return b;
    }
    SkinLabel Label(string text, int x, int y, int w, int h, Color ink, Control parent) {
        var l = new SkinLabel { Text = text, Location = new Point(x, y), Size = new Size(w, h), ForeColor = ink, Font = Term.F(9.5f) };
        parent.Controls.Add(l);
        return l;
    }
    static int TopW(string text, int least) { return Math.Max(least, TextRenderer.MeasureText(Term.Title(text), Term.F(9.5f)).Width + 16); }
    readonly Dictionary<Control, string> helpWords = new Dictionary<Control, string>();
    void Say(Control c, string words) {
        if (c == null || string.IsNullOrEmpty(words)) return;
        helpWords[c] = words;
        c.MouseEnter += (s, e) => { hint.ForeColor = Term.Help; hint.Text = words; };
        c.MouseLeave += (s, e) => { hint.ForeColor = Term.Dim; hint.Text = HINT; };
    }
    const string HINT = "Fly: hold the RIGHT mouse button and move to look, W A S D to move, Q down, E up, Shift slow, Ctrl fast, the wheel ahead / back.  LEFT click picks.  Ctrl + LEFT click puts the picked mark there.  Arrow keys and PgUp / PgDn nudge it 1 cm (Shift 1 mm, Ctrl 10 cm).";

    SliderRow Row(string name, int x, int y, int min, int max, bool signed, string unit, double per, Control parent, string help) {
        var r = new SliderRow { Unit = unit, Per = per };
        r.Name = Label(name, x, y + 4, 92, 20, Term.Ink, parent);
        r.Slider = new FancySlider { Location = new Point(x + 94, y), Size = new Size(COL_W - 94 - 84, 26), Minimum = min, Maximum = max, Signed = signed, BackColor = Color.Transparent };
        parent.Controls.Add(r.Slider);
        r.Number = Label("", x + COL_W - 82, y + 4, 66, 20, Term.Dim, parent);
        r.Number.TextAlign = ContentAlignment.MiddleRight;
        Say(r.Slider, help); Say(r.Name, help);
        r.Slider.Pressed += () => { if (!filling) SliderTaken(r); };
        r.Slider.Scroll += (s, e) => { if (!filling) SliderMoved(r); };
        r.Slider.Released += () => { if (!filling) SliderLetGo(r); };
        sliders.Add(r);
        return r;
    }

    void Build() {
        root = new SkinPanel { Dock = DockStyle.Fill };
        Controls.Add(root);

        // ---- 1. the status ----
        status = Label("", 10, 5, CW - 20, 20, Term.Dim, root);
        status.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;

        // ---- 2. the top row ----
        int x = 10;
        Label("Area", x, TOP_Y + 5, 38, 20, Term.Dim, root); x += 40;
        areaBox = new ComboBox { Location = new Point(x, TOP_Y + 1), Size = new Size(190, 24), DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat, BackColor = Term.ButtonBack, ForeColor = Term.Ink, Font = Term.F(9.5f) };
        areaBox.SelectedIndexChanged += (s, e) => { if (!filling && areaBox.SelectedItem != null) Open(((AreaItem)areaBox.SelectedItem).File); };
        root.Controls.Add(areaBox); x += 196;
        var b = Button("F1 TO JAMES", x, TOP_Y, TopW("F1 TO JAMES", 96), ROW_H, ToJames, root, "TO JAMES (F1): the camera goes to where James stood when this area was read from the game (the white post), at head height."); x = b.Right + 4;
        b = Button("F2 FROM ABOVE", x, TOP_Y, TopW("F2 FROM ABOVE", 110), ROW_H, FromAbove, root, "FROM ABOVE (F2): the camera rises and looks straight down at the spot it was looking at, like a floor plan."); x = b.Right + 4;
        b = Button("F3 CUT HERE", x, TOP_Y, TopW("F3 CUT HERE", 96), ROW_H, CutHere, root, "CUT HERE (F3): everything above the camera's head height is cut away (upper floors, roofs, the tops of tall walls), so a room is open from above. Fly to the floor you want first. Press again at another height to cut there."); x = b.Right + 4;
        b = Button("F4 NO CUT", x, TOP_Y, TopW("F4 NO CUT", 84), ROW_H, NoCut, root, "NO CUT (F4): nothing is cut away any more."); x = b.Right + 14;
        string[] names = { "FLOORS", "WALLS", "CEILINGS", "FURNITURE", "SMALL", "PLANTS", "OTHER", "ENEMIES", "SPAWNS", "ITEMS", "DOORS", "SAVES", "LOGIC" };
        string[] helps = {
            "FLOORS (grey): floors, ground, roads, pavements, stairs.", "WALLS (sand): walls, fences, pillars, windows, boards, whole house shells.", "CEILINGS (dark): ceilings and roofs. Off at the start: a room is easier to see without its lid.",
            "FURNITURE (blue): tables, desks, chairs, shelves, beds, cupboards, lamps, cars.", "SMALL THINGS (yellow): litter, papers, bottles, plates, forks, and anything under 50 cm that has no better sort. Scattered debris is drawn as an OUTLINE: it is there, but it is not one solid block and stops nothing.",
            "PLANTS (green): ivy, bushes, trees, grass in patches. They stop nothing.", "OTHER (blue-grey): everything the names did not sort.", "ENEMIES (red): enemies that stood in the world when the area was read. The white nose shows which way each faces.",
            "SPAWN SPOTS (pink): the makers' own enemy spots: where the game lets an enemy appear, and its ambush points. Pick one and press REMOVE IT to mark that enemy as taken away.", "ITEMS (bright yellow): the game's pick-ups and item boxes.", "DOORS (brown): the game's door points.",
            "SAVE POINTS (cyan).", "LOGIC (grey): the game's unseen helpers: triggers, action points, links. Off at the start; switch on when a trigger is what you want to point at." };
        for (int i = 0; i < names.Length; i++) {
            var sort = (Sort)i;
            var sb = Button(names[i], x, TOP_Y, TopW(names[i], 40), ROW_H, () => ToggleSort(sort), root, helps[i]);
            sortButtons[sort] = sb; x = sb.Right + 3;
        }
        x += 8;
        namesButton = Button("NAMES", x, TOP_Y, TopW("NAMES", 60), ROW_H, ToggleNames, root, "NAMES: the marks' numbers and the picked thing's name written in the picture."); x = namesButton.Right + 4;
        themeButton = Button("THEME", x, TOP_Y, TopW("THEME", 60), ROW_H, NextTheme, root, "THEME: the next colour theme (the same seven as Enhanced VR Presence).");

        // ---- the hint line (what the pointer is over; the keys) ----
        hint = Label(HINT, 10, HINT_Y, CW - 20, 22, Term.Dim, root);
        hint.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;

        // ---- 3. the picture ----
        int rightW = COL_W * 2 + GAP * 3;
        pic = new GLPanel { Location = new Point(10, BODY_Y), Size = new Size(CW - 10 - rightW, CH - BODY_Y - 10), Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right | AnchorStyles.Bottom };
        root.Controls.Add(pic);
        pic.MouseDown += PicDown; pic.MouseMove += PicMove; pic.MouseUp += PicUp; pic.MouseWheel += PicWheel;
        pic.KeyDown += PicKeyDown; pic.KeyUp += (s, e) => held.Remove(e.KeyCode); pic.LostFocus += (s, e) => held.Clear();

        // ---- 4. the first column: place a new thing, the marks ----
        int cx = CW - rightW + GAP, cy = BODY_Y;
        var col1 = new SkinPanel { Location = new Point(cx, cy), Size = new Size(COL_W, CH - BODY_Y - 10), Anchor = AnchorStyles.Top | AnchorStyles.Right | AnchorStyles.Bottom, Tint = Term.BoxTint };
        root.Controls.Add(col1);
        var t1 = Label("PLACE A NEW THING", 8, 6, COL_W - 16, 20, Term.Ink, col1); t1.Font = Term.Bold(10f);
        kindList = NewList(8, 30, COL_W - 16, 250, col1);
        foreach (var k in Kinds.All) kindList.Items.Add(k.Name + (k.Enemy ? "   (enemy)" : ""));
        kindList.SelectedIndex = 0;
        Say(kindList, "The kinds that can be placed: the game's enemies and items, and our own guns. Each comes as a block of about its size (rough, set by eye). For a thing of the game's exact size, pick it in the picture and press COPY OF THE PICKED THING.");
        placeButton = Button("PLACE WHERE I LOOK", 8, 286, COL_W - 16, ROW_H, PlaceKind, col1, "PLACE WHERE I LOOK: the kind chosen above is put on whatever the white cross in the middle of the picture points at (a floor, a tabletop, a shelf), standing on it, not sunk in. It becomes a numbered mark.");
        copyButton = Button("COPY OF THE PICKED THING", 8, 286 + ROW_H + 4, COL_W - 16, ROW_H, CopyPicked, col1, "COPY OF THE PICKED THING: one more of the thing picked in the picture (a chair, a med kit, an enemy's spawn spot), in its real size, put where the white cross points.");
        int my = 286 + 2 * (ROW_H + 4) + 10;
        listTitle = Label("THE MARKS", 8, my, COL_W - 16, 20, Term.Ink, col1); listTitle.Font = Term.Bold(10f);
        markList = NewList(8, my + 24, COL_W - 16, col1.Height - (my + 24) - (ROW_H + 8) * 2 - 4, col1);
        markList.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right | AnchorStyles.Bottom;
        markList.SelectedIndexChanged += (s, e) => { if (!filling && markList.SelectedIndex >= 0 && markList.SelectedIndex < book.All.Count) Pick(null, book.All[markList.SelectedIndex]); };
        markList.DoubleClick += (s, e) => GoToPicked();
        Say(markList, "Every mark made in this area, in order. Click one to pick it; double-click to fly to it. A number is never used twice.");
        int by = col1.Height - (ROW_H + 8) * 2;
        goButton = Button("GO TO IT", 8, by, 106, ROW_H, GoToPicked, col1, "GO TO IT: the camera flies to the picked mark or thing.");
        undoButton = Button("UNDO", 118, by, 106, ROW_H, Undo, col1, "UNDO (Ctrl + Z): the last change to the marks is taken back, up to " + MarkBook.MAX_UNDO + " steps.");
        deleteButton = Button("DELETE MARK", 228, by, COL_W - 236, ROW_H, DeleteMark, col1, "DELETE MARK (Del): the picked mark is taken off the list. Its number is not given out again.");
        listButton = Button("OPEN THE LIST CLAUDE READS", 8, by + ROW_H + 6, COL_W - 16, ROW_H, OpenList, col1, "OPEN THE LIST: the text file with one line per mark, as Claude reads it. It is written again after every change; nothing has to be saved by hand.");
        foreach (var c in new Control[] { goButton, undoButton, deleteButton, listButton }) c.Anchor = AnchorStyles.Left | AnchorStyles.Bottom;

        // ---- 5. the second column: the picked thing ----
        var col2 = new SkinPanel { Location = new Point(cx + COL_W + GAP, cy), Size = new Size(COL_W, CH - BODY_Y - 10), Anchor = AnchorStyles.Top | AnchorStyles.Right | AnchorStyles.Bottom, Tint = Term.BoxTint };
        root.Controls.Add(col2);
        var t2 = Label("THE PICKED THING", 8, 6, COL_W - 16, 20, Term.Ink, col2); t2.Font = Term.Bold(10f);
        pickedTitle = Label("Nothing is picked. Click a thing in the picture.", 8, 28, COL_W - 16, 40, Term.Warn, col2);
        pickedFacts = Label("", 8, 68, COL_W - 16, 40, Term.Dim, col2);
        int y = 112, half = (COL_W - 20) / 2;
        moveButton = Button("MOVE IT", 8, y, half, ROW_H, MovePicked, col2, "MOVE IT: the picked thing of the GAME (a chair, a med kit, an item) becomes a mark that can be moved, turned and resized. The game's own place stays drawn, with a line to the new one.");
        removeButton = Button("REMOVE IT", 12 + half, y, half, ROW_H, RemovePicked, col2, "REMOVE IT: the picked thing of the GAME is marked as taken away (a red frame with a cross). On a pink spawn spot: that enemy of the makers' is not to appear."); y += ROW_H + 4;
        eventButton = Button("SOMETHING HAPPENS HERE", 8, y, half, ROW_H, EventPicked, col2, "SOMETHING HAPPENS HERE: a numbered step at the picked thing: the player picks it up, opens it, closes it, comes near, looks at it (choose under WHEN). Other marks can then wait for it under AFTER: 1 the key is picked up, 2 the mannequin appears.");
        noteButton = Button("NOTE HERE", 12 + half, y, half, ROW_H, NotePicked, col2, "NOTE HERE: a numbered note on the picked thing, or, with nothing picked, on the spot the white cross points at. Write the words under NOTE."); y += ROW_H + 10;
        sLeft = Row("left / right", 8, y, -1500, 1500, true, "cm", 0.1, col2, "The picked mark to the left or the right, as the camera sees it, to the millimetre. The slider springs back to the middle when let go, so it never runs out."); y += 30;
        sAhead = Row("back / ahead", 8, y, -1500, 1500, true, "cm", 0.1, col2, "The picked mark away from the camera or toward it (level), to the millimetre."); y += 30;
        sUp = Row("down / up", 8, y, -1500, 1500, true, "cm", 0.1, col2, "The picked mark down or up, to the millimetre. With STOPS ON THINGS ticked it will not go into a tabletop or a floor."); y += 30;
        sTurn = Row("turn", 8, y, -180, 180, true, "deg", 1, col2, "Which way it faces, left / right, in degrees. An enemy's white nose shows its front."); y += 30;
        sTip = Row("tip", 8, y, -180, 180, true, "deg", 1, col2, "Tipped forward or back, in degrees (a thing leaning on a wall, lying on its face)."); y += 30;
        sRoll = Row("roll", 8, y, -180, 180, true, "deg", 1, col2, "Rolled onto its side, in degrees (a bottle lying down)."); y += 30;
        sSize = Row("size", 8, y, 10, 400, false, "%", 1, col2, "Bigger or smaller, in per cent of its own size. The list tells Claude the number and the block's size in cm."); y += 34;
        stopBox = new SkinCheckBox { Text = "Stops on things (cannot sink in)", Location = new Point(8, y), Size = new Size(COL_W - 16, 22), ForeColor = Term.Ink, Font = Term.F(9.5f), Checked = true };
        stopBox.CheckedChanged += (s, e) => { if (!filling) StopChanged(); };
        col2.Controls.Add(stopBox);
        Say(stopBox, "STOPS ON THINGS: while ticked, the mark cannot be pushed into a table, a wall or another mark: it stops at the surface. Untick it to put something half inside or floating ON PURPOSE; the list then says so, and Claude does not have to guess."); y += 26;
        dropButton = Button("DROP ONTO WHAT IS BELOW", 8, y, half, ROW_H, DropPicked, col2, "DROP: the picked mark is lowered until it stands exactly on whatever is under it (a tabletop, a shelf, the floor).");
        hereButton = Button("PUT IT WHERE I LOOK", 12 + half, y, half, ROW_H, PutPickedHere, col2, "PUT IT WHERE I LOOK: the picked mark jumps to what the white cross points at, standing on it. The same as Ctrl + LEFT click on a spot."); y += ROW_H + 10;
        Label("pose", 8, y + 4, 60, 20, Term.Ink, col2);
        poseBox = NewCombo(70, y, COL_W - 78, true, col2, new[] { "", "standing", "hiding", "lying down", "sitting", "crouched behind it", "back to the wall", "under the desk", "hanging" },
            "POSE (enemies): how it waits there, in your own words or one from the list. Claude finds the game's own pose that fits."); y += 30;
        Label("after", 8, y + 4, 60, 20, Term.Ink, col2);
        afterBox = NewCombo(70, y, COL_W - 78, false, col2, new string[0], "AFTER: this mark waits for another mark: it is not there (or does not happen) until that one has happened. A yellow line joins the two in the picture. Empty = there from the start."); y += 30;
        Label("when", 8, y + 4, 60, 20, Term.Ink, col2);
        whenBox = NewCombo(70, y, COL_W - 78, true, col2, new[] { "", "picked up", "opened", "closed", "the player comes near", "the player looks at it", "the player walks past", "a door closes behind the player", "it is hurt", "the player turns his back" },
            "WHEN: what sets it off, in your own words or one from the list: for a SOMETHING HAPPENS HERE step what the player does, for an enemy what wakes it."); y += 30;
        Label("note", 8, y + 4, 60, 20, Term.Ink, col2);
        noteBox = new TextBox { Location = new Point(70, y), Size = new Size(COL_W - 78, 96), Multiline = true, BackColor = Term.ButtonBack, ForeColor = Term.Ink, BorderStyle = BorderStyle.FixedSingle, Font = Term.F(9.5f) };
        noteBox.TextChanged += (s, e) => { if (!filling) WordsChanged(); };
        col2.Controls.Add(noteBox);
        Say(noteBox, "NOTE: anything else Claude should know about this mark, in your own words.");
        FillPicked();
    }

    ListBox NewList(int x, int y, int w, int h, Control parent) {
        var l = new ListBox { Location = new Point(x, y), Size = new Size(w, h), BackColor = Term.Back, ForeColor = Term.Ink, BorderStyle = BorderStyle.FixedSingle, Font = Term.F(9.5f), IntegralHeight = false };
        parent.Controls.Add(l);
        return l;
    }
    ComboBox NewCombo(int x, int y, int w, bool free, Control parent, string[] items, string help) {
        var c = new ComboBox { Location = new Point(x, y), Size = new Size(w, 24), DropDownStyle = free ? ComboBoxStyle.DropDown : ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat, BackColor = Term.ButtonBack, ForeColor = Term.Ink, Font = Term.F(9.5f) };
        c.Items.AddRange(items);
        c.TextChanged += (s, e) => { if (!filling) WordsChanged(); };
        c.SelectedIndexChanged += (s, e) => { if (!filling) WordsChanged(); };
        parent.Controls.Add(c);
        Say(c, help);
        return c;
    }

    class AreaItem { public string File, Name; public override string ToString() { return Name; } }
    void FillAreas(string current) {
        filling = true;
        areaBox.Items.Clear();
        try {
            foreach (var game in Directory.GetDirectories(DataRoot)) {
                string dir = Path.Combine(game, "areas");
                if (!Directory.Exists(dir)) continue;
                foreach (var f in Directory.GetFiles(dir, "*.json")) {
                    if (f.EndsWith(".marks.json", StringComparison.OrdinalIgnoreCase)) continue;
                    var item = new AreaItem { File = f, Name = Path.GetFileName(game) + " / " + Path.GetFileNameWithoutExtension(f) };
                    areaBox.Items.Add(item);
                    if (current != null && string.Equals(Path.GetFullPath(f), Path.GetFullPath(current), StringComparison.OrdinalIgnoreCase)) areaBox.SelectedItem = item;
                }
            }
        } catch (Exception) { }
        filling = false;
    }

    protected override bool ProcessCmdKey(ref Message msg, Keys keyData) {
        if (keyData == Keys.F1) { ToJames(); return true; }
        if (keyData == Keys.F2) { FromAbove(); return true; }
        if (keyData == Keys.F3) { CutHere(); return true; }
        if (keyData == Keys.F4) { NoCut(); return true; }
        if (keyData == (Keys.Control | Keys.Z) && !(ActiveControl is TextBox) && !(ActiveControl is ComboBox)) { Undo(); return true; }
        return base.ProcessCmdKey(ref msg, keyData);
    }
}
