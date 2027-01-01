// GL.cs -- Gameworld Blueprint: a picture panel drawn by the graphics card (Windows' own OpenGL, nothing to install).
// The panel draws ONLY when something changed (Invalidate): nothing moves by itself (the family rule for helper windows).
using System;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;

static class GL {
    const string O = "opengl32.dll";
    public const uint COLOR_BUFFER_BIT = 0x4000, DEPTH_BUFFER_BIT = 0x100, DEPTH_TEST = 0x0B71, LINES = 1, LINE_LOOP = 2, QUADS = 7, PROJECTION = 0x1701, MODELVIEW = 0x1700,
        COMPILE = 0x1300, BLEND = 0x0BE2, SRC_ALPHA = 0x0302, ONE_MINUS_SRC_ALPHA = 0x0303, POLYGON_OFFSET_FILL = 0x8037, CLIP_PLANE0 = 0x3000, LEQUAL = 0x0203,
        UNSIGNED_BYTE = 0x1401, CULL_FACE = 0x0B44;
    [DllImport(O)] public static extern void glClear(uint mask);
    [DllImport(O)] public static extern void glClearColor(float r, float g, float b, float a);
    [DllImport(O)] public static extern void glEnable(uint cap);
    [DllImport(O)] public static extern void glDisable(uint cap);
    [DllImport(O)] public static extern void glViewport(int x, int y, int w, int h);
    [DllImport(O)] public static extern void glMatrixMode(uint mode);
    [DllImport(O)] public static extern void glLoadIdentity();
    [DllImport(O)] public static extern void glLoadMatrixd(double[] m);
    [DllImport(O)] public static extern void glBegin(uint mode);
    [DllImport(O)] public static extern void glEnd();
    [DllImport(O)] public static extern void glVertex3d(double x, double y, double z);
    [DllImport(O)] public static extern void glColor4f(float r, float g, float b, float a);
    [DllImport(O)] public static extern uint glGenLists(int range);
    [DllImport(O)] public static extern void glNewList(uint list, uint mode);
    [DllImport(O)] public static extern void glEndList();
    [DllImport(O)] public static extern void glCallList(uint list);
    [DllImport(O)] public static extern void glDeleteLists(uint list, int range);
    [DllImport(O)] public static extern void glBlendFunc(uint s, uint d);
    [DllImport(O)] public static extern void glPolygonOffset(float factor, float units);
    [DllImport(O)] public static extern void glLineWidth(float w);
    [DllImport(O)] public static extern void glClipPlane(uint plane, double[] eq);
    [DllImport(O)] public static extern void glDepthFunc(uint f);
    [DllImport(O)] public static extern void glDepthMask(byte on);
    [DllImport(O)] public static extern void glRasterPos3d(double x, double y, double z);
    [DllImport(O)] public static extern void glListBase(uint b);
    [DllImport(O)] public static extern void glCallLists(int n, uint type, byte[] lists);
    [DllImport(O)] public static extern void glFinish();
    [DllImport(O)] public static extern void glReadPixels(int x, int y, int w, int h, uint format, uint type, byte[] data);
    [DllImport(O)] public static extern IntPtr wglCreateContext(IntPtr hdc);
    [DllImport(O)] public static extern bool wglMakeCurrent(IntPtr hdc, IntPtr rc);
    [DllImport(O)] public static extern bool wglDeleteContext(IntPtr rc);
    [DllImport(O)] public static extern bool wglUseFontBitmapsA(IntPtr hdc, uint first, uint count, uint listBase);
    [DllImport("gdi32.dll")] public static extern int ChoosePixelFormat(IntPtr hdc, ref PFD p);
    [DllImport("gdi32.dll")] public static extern bool SetPixelFormat(IntPtr hdc, int format, ref PFD p);
    [DllImport("gdi32.dll")] public static extern bool SwapBuffers(IntPtr hdc);
    [DllImport("gdi32.dll")] public static extern IntPtr SelectObject(IntPtr hdc, IntPtr obj);
    [DllImport("gdi32.dll")] public static extern bool DeleteObject(IntPtr obj);
    [DllImport("user32.dll")] public static extern IntPtr GetDC(IntPtr wnd);

    [StructLayout(LayoutKind.Sequential)]
    public struct PFD {
        public ushort nSize, nVersion; public uint dwFlags;
        public byte iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits, cBlueShift, cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits,
            cAccumBlueBits, cAccumAlphaBits, cDepthBits, cStencilBits, cAuxBuffers, iLayerType, bReserved;
        public uint dwLayerMask, dwVisibleMask, dwDamageMask;
    }
}

class GLPanel : Control {
    IntPtr dc, rc;
    public uint FontBase;               // the letters, as lists (Words)
    public bool Ready { get { return rc != IntPtr.Zero; } }
    public event Action Draw;           // the owner draws; the panel has made its picture current and set the size
    public string Failure = "";

    public GLPanel() {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.Opaque | ControlStyles.Selectable, true);
        TabStop = true;
    }
    protected override CreateParams CreateParams { get { var cp = base.CreateParams; cp.ClassStyle |= 0x20 | 0x1 | 0x2; return cp; } }   // its own drawing surface; redraw on resize
    protected override bool IsInputKey(Keys k) { return true; }                    // the arrow keys are ours, not the window's
    protected override void OnHandleCreated(EventArgs e) {
        base.OnHandleCreated(e);
        try {
            dc = GL.GetDC(Handle);
            var p = new GL.PFD { nSize = 40, nVersion = 1, dwFlags = 4 | 0x20 | 1, iPixelType = 0, cColorBits = 32, cDepthBits = 24 };
            int f = GL.ChoosePixelFormat(dc, ref p);
            if (f == 0 || !GL.SetPixelFormat(dc, f, ref p)) { Failure = "no picture format"; return; }
            rc = GL.wglCreateContext(dc);
            if (rc == IntPtr.Zero || !GL.wglMakeCurrent(dc, rc)) { Failure = "no drawing context"; rc = IntPtr.Zero; return; }
            using (var font = new Font("Consolas", 10f, FontStyle.Bold)) {
                IntPtr hf = font.ToHfont();
                GL.SelectObject(dc, hf);
                FontBase = GL.glGenLists(256);
                GL.wglUseFontBitmapsA(dc, 0, 256, FontBase);
                GL.DeleteObject(hf);
            }
        } catch (Exception ex) { Failure = ex.Message; rc = IntPtr.Zero; }
    }
    public void Current() { if (Ready) GL.wglMakeCurrent(dc, rc); }
    protected override void OnPaint(PaintEventArgs e) {
        if (!Ready) { e.Graphics.Clear(Color.Black); TextRenderer.DrawText(e.Graphics, "The 3D picture could not start: " + Failure, Font, new Point(10, 10), Color.Orange); return; }
        GL.wglMakeCurrent(dc, rc);
        GL.glViewport(0, 0, Math.Max(1, ClientSize.Width), Math.Max(1, ClientSize.Height));
        if (Draw != null) Draw();
        GL.SwapBuffers(dc);
    }
    protected override void OnPaintBackground(PaintEventArgs e) { }
    protected override void OnMouseDown(MouseEventArgs e) { Focus(); base.OnMouseDown(e); }
    public void Words(string s, double x, double y, double z) {
        if (string.IsNullOrEmpty(s)) return;
        var bytes = System.Text.Encoding.ASCII.GetBytes(s);
        GL.glRasterPos3d(x, y, z);
        GL.glListBase(FontBase);
        GL.glCallLists(bytes.Length, GL.UNSIGNED_BYTE, bytes);
    }
    // the picture as it stands, for the self test and for a snapshot
    public Bitmap Snapshot() {
        if (!Ready) return null;
        GL.wglMakeCurrent(dc, rc);
        int w = ClientSize.Width, h = ClientSize.Height;
        if (Draw != null) { GL.glViewport(0, 0, w, h); Draw(); GL.glFinish(); }
        var data = new byte[w * h * 4];
        GL.glReadPixels(0, 0, w, h, 0x80E1, GL.UNSIGNED_BYTE, data);                // BGRA, bottom row first, from the back picture
        var bmp = new Bitmap(w, h, System.Drawing.Imaging.PixelFormat.Format32bppRgb);
        var bits = bmp.LockBits(new Rectangle(0, 0, w, h), System.Drawing.Imaging.ImageLockMode.WriteOnly, bmp.PixelFormat);
        for (int y = 0; y < h; y++) Marshal.Copy(data, (h - 1 - y) * w * 4, new IntPtr(bits.Scan0.ToInt64() + (long)y * bits.Stride), w * 4);
        bmp.UnlockBits(bits);
        GL.SwapBuffers(dc);
        return bmp;
    }
}
