// Geo.cs -- Gameworld Blueprint: the small geometry everything else stands on. [ID SH2-185]
// All numbers are the GAME's own: centimetres, x ahead, y to the right, z up (Unreal's axes). Only the drawing turns them
// into the picture's axes (View.cs). A Box is a block that may stand turned: a middle, three directions, three half sizes.
using System;

struct V3 {
    public double X, Y, Z;
    public V3(double x, double y, double z) { X = x; Y = y; Z = z; }
    public static V3 operator +(V3 a, V3 b) { return new V3(a.X + b.X, a.Y + b.Y, a.Z + b.Z); }
    public static V3 operator -(V3 a, V3 b) { return new V3(a.X - b.X, a.Y - b.Y, a.Z - b.Z); }
    public static V3 operator *(V3 a, double k) { return new V3(a.X * k, a.Y * k, a.Z * k); }
    public static double Dot(V3 a, V3 b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }
    public static V3 Cross(V3 a, V3 b) { return new V3(a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X); }
    public double Len { get { return Math.Sqrt(X * X + Y * Y + Z * Z); } }
    public V3 Unit { get { double l = Len; return l < 1e-12 ? new V3(1, 0, 0) : new V3(X / l, Y / l, Z / l); } }
    public double this[int i] { get { return i == 0 ? X : i == 1 ? Y : Z; } }
    public override string ToString() { return X.ToString("0.#", Geo.Inv) + "," + Y.ToString("0.#", Geo.Inv) + "," + Z.ToString("0.#", Geo.Inv); }
}

class Box {
    public V3 C;                       // the middle
    public V3[] A = { new V3(1, 0, 0), new V3(0, 1, 0), new V3(0, 0, 1) };   // its three directions, each one long
    public V3 H;                       // half its size along each
    public Box() { }
    public Box(V3 c, V3 h) { C = c; H = h; }
    public Box Copy() { return new Box { C = C, H = H, A = new[] { A[0], A[1], A[2] } }; }
    public double Radius { get { return H.Len; } }
    public V3 Corner(int i) {
        return C + A[0] * ((i & 1) != 0 ? H.X : -H.X) + A[1] * ((i & 2) != 0 ? H.Y : -H.Y) + A[2] * ((i & 4) != 0 ? H.Z : -H.Z);
    }
    // the lowest and the highest point of the block (game z)
    public double Bottom { get { return C.Z - Reach(new V3(0, 0, 1)); } }
    public double Top { get { return C.Z + Reach(new V3(0, 0, 1)); } }
    public double Reach(V3 dir) { return Math.Abs(V3.Dot(A[0], dir)) * H.X + Math.Abs(V3.Dot(A[1], dir)) * H.Y + Math.Abs(V3.Dot(A[2], dir)) * H.Z; }
}

static class Geo {
    public static readonly System.Globalization.CultureInfo Inv = System.Globalization.CultureInfo.InvariantCulture;
    public const double RAD = Math.PI / 180.0;

    // a vector turned by the game's own turn (x y z w)
    public static V3 Turn(double qx, double qy, double qz, double qw, V3 v) {
        var q = new V3(qx, qy, qz);
        var t = V3.Cross(q, v) * 2.0;
        return v + t * qw + V3.Cross(q, t);
    }

    // the three directions of a thing turned left / right (yaw), tipped (pitch) and rolled, in degrees, the game's way
    public static V3[] Axes(double yaw, double pitch, double roll) {
        double cy = Math.Cos(yaw * RAD), sy = Math.Sin(yaw * RAD), cp = Math.Cos(pitch * RAD), sp = Math.Sin(pitch * RAD), cr = Math.Cos(roll * RAD), sr = Math.Sin(roll * RAD);
        var x = new V3(cp * cy, cp * sy, sp);
        var y = new V3(sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp);
        var z = new V3(-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp);
        return new[] { x, y, z };
    }
    // which way a block faces, left / right, in degrees (from its first direction)
    public static double YawOf(Box b) { return Math.Atan2(b.A[0].Y, b.A[0].X) / RAD; }

    // do two blocks overlap by more than `slack` cm? (the separating-direction test: 15 directions)
    public static bool Overlap(Box a, Box b, double slack) {
        var d = b.C - a.C;
        if (d.Len > a.Radius + b.Radius) return false;
        for (int i = 0; i < 3; i++) if (Apart(a, b, d, a.A[i], slack)) return false;
        for (int i = 0; i < 3; i++) if (Apart(a, b, d, b.A[i], slack)) return false;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
            var n = V3.Cross(a.A[i], b.A[j]);
            if (n.Len < 1e-6) continue;
            if (Apart(a, b, d, n.Unit, slack)) return false;
        }
        return true;
    }
    static bool Apart(Box a, Box b, V3 d, V3 n, double slack) { return Math.Abs(V3.Dot(d, n)) > a.Reach(n) + b.Reach(n) - slack; }

    // where a line from `from` along `dir` (one long) first meets a block: the distance, or -1
    public static double Hit(Box b, V3 from, V3 dir) {
        var p = from - b.C;
        double tmin = -1e30, tmax = 1e30;
        for (int i = 0; i < 3; i++) {
            double e = V3.Dot(b.A[i], p), f = V3.Dot(b.A[i], dir), h = b.H[i];
            if (Math.Abs(f) < 1e-9) { if (e < -h || e > h) return -1; continue; }
            double t1 = (-h - e) / f, t2 = (h - e) / f;
            if (t1 > t2) { double s = t1; t1 = t2; t2 = s; }
            if (t1 > tmin) tmin = t1;
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) return -1;
        }
        if (tmax < 0) return -1;
        return tmin >= 0 ? tmin : 0;
    }
}
