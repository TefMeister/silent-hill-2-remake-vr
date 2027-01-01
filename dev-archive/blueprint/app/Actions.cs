// Actions.cs -- Gameworld Blueprint: what the buttons, the sliders, the mouse and the keys do. [ID SH2-185, SH2-238]
// Every change to the marks goes through Changed(): both files are written at once (nothing to save by hand), the list and
// the picture follow. Before a change the book is remembered, so UNDO takes it back.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Windows.Forms;

partial class MainWindow {
    public bool Quiet;                     // the self test's picture: shown without taking the keyboard
    protected override bool ShowWithoutActivation { get { return Quiet; } }
    string lastSaid = "";
    public void ShotTo(string png) {
        pic.Refresh();
        using (var b = pic.Snapshot()) if (b != null) b.Save(png, System.Drawing.Imaging.ImageFormat.Png);
        using (var w = new Bitmap(ClientSize.Width, ClientSize.Height)) { root.DrawToBitmap(w, new Rectangle(Point.Empty, ClientSize)); w.Save(png + ".window.png", System.Drawing.Imaging.ImageFormat.Png); }   // the controls (the picture itself is not in this one)
    }
    readonly Stopwatch flyClock = Stopwatch.StartNew();
    Point downAt; bool looking, moved; long hoverAt;
    V3 slideBase, slideRight, slideAhead;  // a place slider: where the mark was when it was taken hold of, and the camera's directions then
    bool wordsRemembered;

    // ---- the window tried by its own buttons (no mouse, no keyboard): every step says what it did; the caller opened a COPY of an area ----
    public List<string> UiTest(string png) {
        var log = new List<string>();
        Action<bool, string> check = (ok, what) => log.Add((ok ? "ok    " : "FAIL  ") + what);
        try {
            view.Eye = new V3(-9800, 30600, 290); view.Yaw = 140; view.Pitch = -28;
            V3 spot; Thing t; Mark hm;
            LookSpot(out spot, out t, out hm, null);
            check(t != null, "the cross points at a thing: " + (t != null ? Describe(t) : "nothing"));
            Pick(t, null);
            check(removeButton.Enabled && pickedTitle.Text == t.Plain, "picked: its name is shown and REMOVE IT is lit");
            RemovePicked();
            check(book.All.Count == 1 && book.All[0].What == "remove" && view.PickedMark == book.All[0], "REMOVE IT made MK-001, a remove mark, and picked it");
            view.Yaw = 159.4; view.Pitch = -37.7;
            kindList.SelectedIndex = 5;
            PlaceKind();
            var m = view.PickedMark;
            check(m != null && m.What == "place" && m.Kind == "Health drink", "PLACE WHERE I LOOK made " + (m != null ? m.Title : "nothing") + ": " + lastSaid);
            check(m != null && view.Blocked(m.Box, m, "") == null, "the drink is free of everything (underside " + (m != null ? m.Box.Bottom.ToString("0.00") : "?") + " cm)");
            double z0 = m.Where.Z;
            sTurn.Slider.SetByUser(45);
            check(Math.Abs(m.Yaw - 45) < 0.01 && sTurn.Number.Text.StartsWith("45"), "the turn slider set to 45: the mark faces " + m.Yaw.ToString("0") + ", the number says " + sTurn.Number.Text);
            sUp.Slider.SetByUser(-300);
            check(Math.Abs(m.Where.Z - z0) < 0.05, "down / up pulled 30 cm down: it stays on the surface (moved " + (z0 - m.Where.Z).ToString("0.000") + " cm): " + lastSaid);
            check(sUp.Slider.Value == 0, "the place slider sprang back to the middle");
            sLeft.Slider.SetByUser(40);
            check(Math.Abs(m.Where.Z - z0) < 0.05 && view.Blocked(m.Box, m, "") == null, "left / right by 4 cm: moved level, still free");
            sSize.Slider.SetByUser(200);
            check(Math.Abs(m.Size - 200) < 0.01 && view.Blocked(m.Box, m, "") == null, "size 200 %: taken, and still not sunk in (underside " + m.Box.Bottom.ToString("0.00") + ")");
            poseBox.Text = "lying down"; whenBox.Text = "picked up"; noteBox.Text = "test note";
            check(m.Pose == "lying down" && m.When == "picked up" && m.Note == "test note", "pose, when and note typed: kept on the mark");
            EventPicked();
            var ev = view.PickedMark;
            check(ev != null && ev.What == "event" && ev != m, "SOMETHING HAPPENS HERE on the drink made " + (ev != null ? ev.Title : "nothing"));
            Pick(null, book.All[0]);
            foreach (var o in afterBox.Items) if (((AfterItem)o).Id == ev.Id) afterBox.SelectedItem = o;
            check(book.All[0].After == ev.Id, "AFTER chosen on MK-001: it waits for " + ev.Id);
            stopBox.Checked = true;
            Pick(null, m);
            stopBox.Checked = false;
            check(!m.Stop, "STOPS ON THINGS unticked on the drink");
            z0 = m.Where.Z;
            sUp.Slider.SetByUser(-50);
            check(z0 - m.Where.Z > 4.9, "now 5 cm down goes INTO the surface (moved " + (z0 - m.Where.Z).ToString("0.00") + " cm)");
            int n = book.All.Count;
            DeleteMark();
            check(book.All.Count == n - 1, "DELETE MARK took it off the list");
            Undo();
            check(book.All.Count == n, "UNDO brought it back");
            ToggleSort(Sort.Plant); ToggleSort(Sort.Plant); CutHere(); NoCut(); FromAbove(); ToJames(); ToggleNames(); ToggleNames();   // (THEME is not pressed here: it writes the person's own choice)
            check(true, "every top-row button pressed once without a fault");
            string list = File.ReadAllText(book.ListFile);
            check(list.Contains("what=remove") && list.Contains("what=item") && list.Contains("what=event") && list.Contains("stop=off"), "the list holds the remove, the item (stop=off) and the event");
            foreach (var line in list.Split('\n')) if (line.StartsWith("id=")) log.Add("      " + line.Trim());
            view.Eye = new V3(-9800, 30600, 290); view.Yaw = 150; view.Pitch = -30;
            Pick(null, book.Find(m.Id));
            ShotTo(png);
        } catch (Exception e) { log.Add("FAIL  a fault: " + e); }
        return log;
    }

    // ---- opening an area ----
    public void Open(string file) {
        try {
            world = World.Load(file);
            world.BuildGrid();
            book = MarkBook.For(file, world.Area);
            view.World = world; view.Book = book; view.PickedMark = null; view.PickedThing = null;
            view.Eye = world.James + new V3(0, 0, 65); view.Pitch = -12; view.Yaw = 90;
            view.CutZ = world.James.Z + 200;
            view.Stale();
            foreach (var kv in sortButtons) Light(kv.Value, view.Show[(int)kv.Key]);
            Light(namesButton, view.Labels);
            RefreshList(); FillPicked();
            Tell("Opened. The white post is where James stood. Upper floors are cut away (F4 shows them).");
        } catch (Exception e) { world = null; Tell("This area could not be opened: " + e.Message); }
    }
    static void Light(Control b, bool on) { b.BackColor = on ? Term.Lit : Term.ButtonBack; b.ForeColor = on ? Term.Ink : Term.Dim; }   // a switch: lit and bright while on
    void Tell(string words) { lastSaid = words; StatusNow(); }
    void StatusNow() {
        if (world == null) { status.Text = "No area is open. Read one out of the running game first (readout.py), then choose it under Area.   " + lastSaid; return; }
        status.Text = world.Game + " / " + world.Area + " (read from the game " + world.Read + ")  ·  " + world.Things.Count.ToString("N0") + " blocks  ·  " + book.All.Count + " marks, saved after every change  ·  "
            + (double.IsNaN(view.CutZ) ? "no cut" : "cut above " + view.CutZ.ToString("0") + " cm") + "   >  " + lastSaid;
    }
    void Changed(string words) {
        string err = book.Save();
        RefreshList();
        Tell(err != "" ? "NOT SAVED: " + err : words);
        pic.Invalidate();
    }
    void RefreshList() {
        filling = true;
        markList.Items.Clear();
        foreach (var m in book.All) markList.Items.Add(m.Title + (m.After != "" ? "   after " + m.After : ""));
        markList.SelectedIndex = view.PickedMark != null ? book.All.IndexOf(view.PickedMark) : -1;
        listTitle.Text = "THE MARKS (" + book.All.Count + ")";
        filling = false;
    }

    // ---- the camera ----
    void ToJames() { if (world == null) return; view.Eye = world.James + new V3(0, 0, 65); view.Pitch = -12; pic.Invalidate(); Tell("At James's place."); }
    void FromAbove() {
        if (world == null) return;
        V3 spot; Thing t; Mark m;
        if (!LookSpot(out spot, out t, out m, null)) spot = view.Eye + view.Ahead * 300;
        view.Pitch = -89.5; view.Eye = spot + new V3(0, 0, 900);
        pic.Invalidate(); Tell("From above. The wheel goes nearer or further.");
    }
    void CutHere() { if (world == null) return; view.CutZ = view.Eye.Z + 30; pic.Invalidate(); Tell("Cut just above the camera's height."); }
    void NoCut() { if (world == null) return; view.CutZ = double.NaN; pic.Invalidate(); Tell("Nothing is cut away."); }
    void ToggleSort(Sort s) {
        view.Show[(int)s] = !view.Show[(int)s];
        Light(sortButtons[s], view.Show[(int)s]);
        view.Stale(); StatusNow();
    }
    void ToggleNames() { view.Labels = !view.Labels; Light(namesButton, view.Labels); pic.Invalidate(); }
    void NextTheme() {
        var from = Term.Now; var to = from.Next();
        Term.Use(to); Term.Kit();
        Theme.Recolour(this, from, to);
        to.Keep();
        view.Back = Term.Back; BackColor = Term.Back;
        foreach (var kv in sortButtons) Light(kv.Value, view.Show[(int)kv.Key]);
        Light(namesButton, view.Labels);
        hint.ForeColor = Term.Dim;
        pic.Invalidate(); Invalidate(true);
        Tell("Theme: " + to.Name + ".");
    }
    // what the white cross points at
    bool LookSpot(out V3 spot, out Thing thing, out Mark mark, Mark skip) {
        double d = view.Hit(view.Eye, view.Ahead, out thing, out mark, skip);
        spot = d >= 0 ? view.Eye + view.Ahead * d : view.Eye + view.Ahead * 200;
        return d >= 0;
    }
    void Fly() {
        double dt = flyClock.Elapsed.TotalSeconds; flyClock.Restart();
        if (world == null || held.Count == 0 || !pic.Focused) return;
        if (dt > 0.1) dt = 0.1;
        double sp = Rules.FLY_CM_S * dt * (held.Contains(Keys.ShiftKey) ? Rules.FLY_SLOW : held.Contains(Keys.ControlKey) ? Rules.FLY_FAST : 1.0);
        var d = new V3();
        if (held.Contains(Keys.W)) d = d + view.Ahead;
        if (held.Contains(Keys.S)) d = d - view.Ahead;
        if (held.Contains(Keys.D)) d = d + view.Right;
        if (held.Contains(Keys.A)) d = d - view.Right;
        if (held.Contains(Keys.E)) d = d + new V3(0, 0, 1);
        if (held.Contains(Keys.Q)) d = d - new V3(0, 0, 1);
        if (d.Len < 0.01) return;
        view.Eye = view.Eye + d.Unit * sp;
        pic.Invalidate();
    }

    // ---- the mouse and the keys on the picture ----
    void PicDown(object s, MouseEventArgs e) { downAt = e.Location; moved = false; looking = e.Button == MouseButtons.Right || e.Button == MouseButtons.Middle; }
    void PicMove(object s, MouseEventArgs e) {
        if (world == null) return;
        if (Math.Abs(e.X - downAt.X) + Math.Abs(e.Y - downAt.Y) > 4) moved = true;
        if (looking && (e.Button == MouseButtons.Right || e.Button == MouseButtons.Middle)) {
            view.Yaw += (e.X - downAt.X) * Rules.LOOK_DEG_PER_PIXEL;
            view.Pitch = Math.Max(-89.5, Math.Min(89.5, view.Pitch - (e.Y - downAt.Y) * Rules.LOOK_DEG_PER_PIXEL));
            downAt = e.Location;
            pic.Invalidate();
            return;
        }
        if (e.Button != MouseButtons.None || flyClock.ElapsedTicks == 0) return;
        long now = Environment.TickCount;
        if (now - hoverAt < 60) return;
        hoverAt = now;
        Thing t; Mark m;
        double d = view.Hit(view.Eye, view.RayThrough(e.X, e.Y), out t, out m, null);
        hint.ForeColor = Term.Dim;
        hint.Text = d < 0 ? HINT : "Under the pointer: " + (m != null ? m.Title : Describe(t)) + "   (" + (d / 100).ToString("0.0") + " m away)";
    }
    static string Describe(Thing t) {
        var h = t.Box.H;
        bool madeLive = t.Actor.Contains("_21474");                                // a name numbered from the top: made while the game ran (by the game, or by our mod's places list)
        return t.Plain + "  ·  " + (t.Sort == Sort.Spawn && madeLive ? "an enemy spot made while the game ran (the game's or our mod's)" : SortWords(t.Sort)) + (t.Point ? "" : "  ·  " + (h.X * 2).ToString("0") + " x " + (h.Y * 2).ToString("0") + " x " + (h.Z * 2).ToString("0") + " cm") + (View.Scatter(t) ? "  ·  scattered bits, an outline only" : "");
    }
    static string SortWords(Sort s) {
        switch (s) {
            case Sort.Small: return "small thing"; case Sort.Spawn: return "the makers' enemy spot"; case Sort.Save: return "save point"; case Sort.Logic: return "unseen helper";
            default: return s.ToString().ToLowerInvariant();
        }
    }
    void PicUp(object s, MouseEventArgs e) {
        bool wasLooking = looking; looking = false;
        if (world == null || wasLooking || moved || e.Button != MouseButtons.Left) return;
        var ray = view.RayThrough(e.X, e.Y);
        Thing t; Mark m;
        bool put = (ModifierKeys & Keys.Control) != 0 && view.PickedMark != null && view.PickedMark.HasBody;
        double d = view.Hit(view.Eye, ray, out t, out m, put ? view.PickedMark : null);
        if (put) {
            if (d < 0) { Tell("Nothing there to put it on."); return; }
            book.Remember();
            string said = Placing.PutAt(view, view.PickedMark, view.Eye + ray * d, ray);
            FillPicked(); Changed(view.PickedMark.Id + ": " + said + ".");
            return;
        }
        Pick(t, m);
    }
    void PicWheel(object s, MouseEventArgs e) { if (world == null) return; view.Eye = view.Eye + view.Ahead * (e.Delta / 120.0 * Rules.WHEEL_CM * ((ModifierKeys & Keys.Shift) != 0 ? Rules.FLY_SLOW : 1)); pic.Invalidate(); }
    void PicKeyDown(object s, KeyEventArgs e) {
        held.Add(e.KeyCode);
        if (world == null) return;
        if (e.KeyCode == Keys.Delete) { DeleteMark(); return; }
        var m = view.PickedMark;
        if (m == null || !m.HasBody) return;
        double step = e.Shift ? 0.1 : e.Control ? 10 : 1;
        V3 d;
        switch (e.KeyCode) {
            case Keys.Left: d = view.Right * -step; break;
            case Keys.Right: d = view.Right * step; break;
            case Keys.Up: d = view.FlatAhead * step; break;
            case Keys.Down: d = view.FlatAhead * -step; break;
            case Keys.PageUp: d = new V3(0, 0, step); break;
            case Keys.PageDown: d = new V3(0, 0, -step); break;
            default: return;
        }
        book.Remember();
        string hit = Placing.MoveTo(view, m, m.Where + d);
        FillPicked(); Changed(hit == null ? m.Id + " moved " + step.ToString("0.#") + " cm." : m.Id + " stopped by " + hit + ". Untick STOPS ON THINGS to put it in there on purpose.");
        e.Handled = true;
    }

    // ---- picking ----
    public void Pick(Thing t, Mark m) {
        view.PickedThing = m == null ? t : null; view.PickedMark = m;
        wordsRemembered = false;
        FillPicked();
        if (book != null) RefreshList();
        pic.Invalidate();
    }
    class AfterItem { public string Id, Words; public override string ToString() { return Words; } }
    void FillPicked() {
        filling = true;
        var m = view.PickedMark; var t = view.PickedThing;
        bool body = m != null && m.HasBody;
        if (m != null) {
            pickedTitle.ForeColor = Term.Good; pickedTitle.Text = m.Title;
            var b = m.HasBody ? m.Box : view.TargetBox(m);
            pickedFacts.Text = body ? "middle " + m.Where + "   underside at " + b.Bottom.ToString("0.0") + " cm\nblock " + (b.H.X * 2).ToString("0.#") + " x " + (b.H.Y * 2).ToString("0.#") + " x " + (b.H.Z * 2).ToString("0.#") + " cm"
                : m.Target != "" ? "on the game's " + m.TargetName : "a spot at " + m.Where;
        } else if (t != null) {
            pickedTitle.ForeColor = Term.Ink; pickedTitle.Text = t.Plain;
            pickedFacts.Text = Describe(t).Substring(t.Plain.Length).TrimStart(' ', '·') + "\nthe game's own: MOVE IT, REMOVE IT, or COPY it";
        } else {
            pickedTitle.ForeColor = Term.Warn; pickedTitle.Text = "Nothing is picked. Click a thing in the picture.";
            pickedFacts.Text = "";
        }
        moveButton.Enabled = t != null && !t.Point; removeButton.Enabled = t != null; eventButton.Enabled = t != null || (m != null && m.HasBody); noteButton.Enabled = world != null;
        copyButton.Enabled = t != null; placeButton.Enabled = world != null;
        foreach (var r in sliders) { r.Slider.Enabled = body; r.Name.ForeColor = body ? Term.Ink : Term.Off; }
        stopBox.Enabled = dropButton.Enabled = hereButton.Enabled = body;
        deleteButton.Enabled = m != null; goButton.Enabled = m != null || t != null;
        sLeft.Slider.Value = 0; sAhead.Slider.Value = 0; sUp.Slider.Value = 0;
        sLeft.Number.Text = sAhead.Number.Text = sUp.Number.Text = "";
        sTurn.Slider.Value = body ? Wrap(m.Yaw) : 0; sTip.Slider.Value = body ? Wrap(m.Pitch) : 0; sRoll.Slider.Value = body ? Wrap(m.Roll) : 0;
        sSize.Slider.Value = body ? (int)Math.Round(Math.Max(10, Math.Min(400, m.Size))) : 100;
        sTurn.Number.Text = body ? m.Yaw.ToString("0") + " deg" : ""; sTip.Number.Text = body ? m.Pitch.ToString("0") + " deg" : ""; sRoll.Number.Text = body ? m.Roll.ToString("0") + " deg" : "";
        sSize.Number.Text = body ? m.Size.ToString("0") + " %" : "";
        stopBox.Checked = m == null || m.Stop;
        poseBox.Text = m != null ? m.Pose : ""; whenBox.Text = m != null ? m.When : ""; noteBox.Text = m != null ? m.Note : "";
        afterBox.Items.Clear();
        afterBox.Items.Add(new AfterItem { Id = "", Words = "(nothing: from the start)" });
        afterBox.SelectedIndex = 0;
        if (book != null) foreach (var o in book.All) {
            if (o == m) continue;
            var item = new AfterItem { Id = o.Id, Words = o.Title + (o.When != "" ? ": " + o.When : "") };
            afterBox.Items.Add(item);
            if (m != null && m.After == o.Id) afterBox.SelectedItem = item;
        }
        filling = false;
    }
    static int Wrap(double deg) { double d = deg % 360; if (d > 180) d -= 360; if (d < -180) d += 360; return (int)Math.Round(d); }

    // ---- the sliders ----
    void SliderTaken(SliderRow r) {
        var m = view.PickedMark; if (m == null) return;
        book.Remember();
        slideBase = m.Where; slideRight = view.Right; slideAhead = view.FlatAhead;
    }
    void SliderMoved(SliderRow r) {
        var m = view.PickedMark; if (m == null || !m.HasBody) return;
        string hit = null; double v = r.Slider.Value * r.Per;
        if (r == sLeft || r == sAhead || r == sUp) {
            var axis = r == sLeft ? slideRight : r == sAhead ? slideAhead : new V3(0, 0, 1);
            hit = Placing.MoveTo(view, m, slideBase + axis * v);
            r.Number.Text = v.ToString("+0.0;-0.0;0") + " cm";
        } else {
            var before = m.Copy();
            if (r == sTurn) m.Yaw = v; else if (r == sTip) m.Pitch = v; else if (r == sRoll) m.Roll = v; else m.Size = v;
            hit = Placing.Reshape(view, m, before);
            r.Number.Text = v.ToString("0") + " " + r.Unit;
        }
        var b = m.Box;
        pickedFacts.Text = "middle " + m.Where + "   underside at " + b.Bottom.ToString("0.0") + " cm\nblock " + (b.H.X * 2).ToString("0.#") + " x " + (b.H.Y * 2).ToString("0.#") + " x " + (b.H.Z * 2).ToString("0.#") + " cm";
        Tell(hit == null ? m.Id + ": " + r.Name.Text + "." : m.Id + " stopped by " + hit + ". Untick STOPS ON THINGS to go in there on purpose.");
        pic.Invalidate();
    }
    void SliderLetGo(SliderRow r) {
        if (view.PickedMark == null) return;
        FillPicked();
        Changed(lastSaid);
    }
    void StopChanged() {
        var m = view.PickedMark; if (m == null) return;
        book.Remember();
        m.Stop = stopBox.Checked;
        Changed(m.Stop ? m.Id + " stops on things again (DROP stands it on what is below)." : m.Id + " may now sit inside things or float: the list says it is on purpose.");
    }
    void WordsChanged() {
        var m = view.PickedMark; if (m == null) return;
        if (!wordsRemembered) { book.Remember(); wordsRemembered = true; }
        m.Pose = poseBox.Text.Trim(); m.When = whenBox.Text.Trim(); m.Note = noteBox.Text.Trim();
        var a = afterBox.SelectedItem as AfterItem;
        m.After = a != null ? a.Id : "";
        string err = book.Save();
        filling = true;
        int at = book.All.IndexOf(m);
        if (at >= 0 && at < markList.Items.Count) markList.Items[at] = m.Title + (m.After != "" ? "   after " + m.After : "");
        filling = false;
        Tell(err != "" ? "NOT SAVED: " + err : m.Id + ": words kept.");
        pic.Invalidate();
    }

    // ---- making marks ----
    void Place(string kind, V3 half, bool enemy, double yaw, double pitch, double roll) {
        if (world == null) return;
        V3 spot; Thing t; Mark hitMark;
        bool met = LookSpot(out spot, out t, out hitMark, null);
        book.Remember();
        var m = book.New("place");
        m.Kind = kind; m.Half = half; m.Enemy = enemy; m.Yaw = yaw; m.Pitch = pitch; m.Roll = roll;
        if (enemy) m.Yaw = Wrap(view.Yaw + 180);                                 // a new enemy faces the camera: turn it from there
        string said = met ? Placing.PutAt(view, m, spot, view.Ahead) : "the cross pointed at nothing: it floats 2 m ahead, press PUT IT WHERE I LOOK on a surface";
        if (!met) m.Where = spot;
        Pick(null, m);
        Changed(m.Id + " " + kind + ": " + said + ".");
    }
    void PlaceKind() {
        if (kindList.SelectedIndex < 0) return;
        var k = Kinds.All[kindList.SelectedIndex];
        Place(k.Name, k.Half, k.Enemy, 0, 0, 0);
    }
    static void Angles(Box b, out double yaw, out double pitch, out double roll) {
        pitch = Math.Asin(Math.Max(-1, Math.Min(1, b.A[0].Z))) / Geo.RAD;
        yaw = Math.Atan2(b.A[0].Y, b.A[0].X) / Geo.RAD;
        roll = Math.Atan2(-b.A[1].Z, b.A[2].Z) / Geo.RAD;
    }
    void CopyPicked() {
        var t = view.PickedThing; if (t == null) return;
        double yaw, pitch, roll; Angles(t.Box, out yaw, out pitch, out roll);
        bool enemy = t.Sort == Sort.Enemy || t.Sort == Sort.Spawn;
        Place("copy of " + World.Words(t.Shape != "" ? t.Shape : t.Cls), t.Box.H, enemy, yaw, pitch, roll);
        if (view.PickedMark != null) { view.PickedMark.Actor = t.Actor; book.Save(); }
    }
    Mark OnThing(string what, Thing t) {
        var m = book.New(what);
        m.Target = t.Id; m.TargetName = t.Plain; m.Actor = t.Actor;
        m.Was = t.Point ? t.Place : t.Box.C; m.WasYaw = t.Point ? t.Yaw : Geo.YawOf(t.Box);
        m.Where = t.Box.C; m.Half = t.Box.H;
        return m;
    }
    void MovePicked() {
        var t = view.PickedThing; if (t == null || t.Point) return;
        var old = book.OnTarget(t.Id, "move");
        if (old != null) { Pick(null, old); Tell(old.Id + " already moves this thing."); return; }
        book.Remember();
        var m = OnThing("move", t);
        double yaw, pitch, roll; Angles(t.Box, out yaw, out pitch, out roll);
        m.Yaw = yaw; m.Pitch = pitch; m.Roll = roll;
        Pick(null, m);
        Changed(m.Id + ": the game's " + t.Plain + " can now be moved, turned and resized. Its own place stays drawn.");
    }
    void RemovePicked() {
        var t = view.PickedThing; if (t == null) return;
        var old = book.OnTarget(t.Id, "remove");
        if (old != null) { Pick(null, old); Tell(old.Id + " already removes this thing."); return; }
        book.Remember();
        var m = OnThing("remove", t);
        Pick(null, m);
        Changed(m.Id + ": the game's " + t.Plain + " is marked as taken away.");
    }
    void EventPicked() {
        if (world == null) return;
        var t = view.PickedThing; var pm = view.PickedMark;
        if (t == null && (pm == null || !pm.HasBody)) return;
        book.Remember();
        Mark m;
        if (t != null) { m = OnThing("event", t); m.When = t.Sort == Sort.Item ? "picked up" : t.Sort == Sort.Door ? "opened" : "the player comes near"; }
        else { m = book.New("event"); m.Target = pm.Id; m.TargetName = pm.Id + " " + pm.Kind; m.Where = pm.Where; m.When = pm.Enemy ? "it is hurt" : "picked up"; }
        Pick(null, m);
        Changed(m.Id + ": a step here. Choose what happens under WHEN; other marks can wait for it under AFTER.");
    }
    void NotePicked() {
        if (world == null) return;
        book.Remember();
        Mark m;
        var t = view.PickedThing;
        if (t != null) m = OnThing("note", t);
        else {
            V3 spot; Thing ht; Mark hm;
            LookSpot(out spot, out ht, out hm, null);
            m = book.New("note"); m.Where = spot; m.TargetName = "a spot";
        }
        Pick(null, m);
        noteBox.Focus();
        Changed(m.Id + ": a note. Write its words under NOTE.");
    }
    void DropPicked() {
        var m = view.PickedMark; if (m == null || !m.HasBody) return;
        book.Remember();
        bool stop = m.Stop; m.Stop = true;
        string said = Placing.Drop(view, m);
        m.Stop = stop;
        FillPicked(); Changed(m.Id + ": " + said + ".");
    }
    void PutPickedHere() {
        var m = view.PickedMark; if (m == null || !m.HasBody) return;
        V3 spot; Thing t; Mark hm;
        if (!LookSpot(out spot, out t, out hm, m)) { Tell("The white cross points at nothing."); return; }
        book.Remember();
        string said = Placing.PutAt(view, m, spot, view.Ahead);
        FillPicked(); Changed(m.Id + ": " + said + ".");
    }
    void DeleteMark() {
        var m = view.PickedMark; if (m == null) return;
        book.Remember();
        book.Delete(m);
        Pick(null, null);
        Changed(m.Id + " deleted. Its number is not used again. UNDO brings it back.");
    }
    void Undo() {
        if (book == null) return;
        string id = view.PickedMark != null ? view.PickedMark.Id : "";
        if (!book.Undo()) { Tell("Nothing to undo."); return; }
        Pick(null, book.Find(id));
        Changed("Undone.");
    }
    void GoToPicked() {
        if (world == null) return;
        Box b = view.PickedMark != null ? (view.PickedMark.HasBody ? view.PickedMark.Box : view.TargetBox(view.PickedMark)) : view.PickedThing != null ? view.PickedThing.Box : null;
        V3 c = b != null ? b.C : view.PickedMark != null ? view.PickedMark.Where : view.Eye;
        if (b == null && view.PickedMark == null) return;
        view.LookAt(c, Math.Max(180, (b != null ? b.Radius : 20) * 3), -25);
        pic.Invalidate();
    }
    void OpenList() {
        if (book == null) return;
        book.Save();
        try { Process.Start("notepad.exe", "\"" + book.ListFile + "\""); } catch (Exception e) { Tell("The list could not be opened: " + e.Message); }
    }
}
