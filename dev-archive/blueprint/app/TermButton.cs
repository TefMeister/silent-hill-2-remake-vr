// TermButton.cs -- Enhanced VR Presence (2026-12-06): a button that is greyed out keeps readable words. Tefa, 2026-12-06:
// "cannot see the grayed out button texts, please make them a sligtly dareker green than the selectable ones". The stock
// flat button draws a disabled button's words in the system's grey, which all but vanishes on this black; here a disabled
// button is drawn by the app itself: the same box, a darker edge, the words in Term.Off. An enabled button is left to the
// kit (kit\Skin.cs SkinButton, a copy that is not edited here).
using System.Drawing;
using System.Windows.Forms;

class TermButton : SkinButton {
    // 2026-12-18 (RE8-188): every button's words with capitals (Term.Title), however they are set
    public override string Text { get { return hideText ? "" : base.Text; } set { string t = Term.Title(value); if (t != base.Text) base.Text = t; } }
    // 2026-12-18 (RE8-190, kept with Chakra Petch): a font's line taller than Consolas's, and the stock button pushed it below the middle of the
    // short buttons (the spot list's 20 pixels) and cut it. The kit paints the box with no words; the words are drawn here, on
    // one line, centred in the whole button.
    bool hideText;
    protected override void OnPaint(PaintEventArgs e) {
        if (Enabled) {
            hideText = true;
            try { base.OnPaint(e); } finally { hideText = false; }
            Words(e.Graphics, ForeColor);
            return;
        }
        var g = e.Graphics;
        var r = ClientRectangle;
        using (var back = new SolidBrush(BackColor)) g.FillRectangle(back, r);
        using (var edge = new Pen(Term.OffEdge)) g.DrawRectangle(edge, 0, 0, r.Width - 1, r.Height - 1);
        Words(g, Term.Off);
    }
    void Words(Graphics g, Color ink) {
        var r = ClientRectangle;
        var across = TextAlign == ContentAlignment.MiddleLeft || TextAlign == ContentAlignment.TopLeft || TextAlign == ContentAlignment.BottomLeft ? TextFormatFlags.Left
                   : TextAlign == ContentAlignment.MiddleRight || TextAlign == ContentAlignment.TopRight || TextAlign == ContentAlignment.BottomRight ? TextFormatFlags.Right : TextFormatFlags.HorizontalCenter;
        var inner = new Rectangle(r.X + Padding.Left + 3, r.Y, r.Width - Padding.Horizontal - 6, r.Height);
        TextRenderer.DrawText(g, base.Text, Font, inner, ink, across | TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPadding);
    }
    protected override void OnEnabledChanged(System.EventArgs e) { Invalidate(); base.OnEnabledChanged(e); }
}
