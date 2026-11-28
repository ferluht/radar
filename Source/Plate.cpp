#include "Plate.h"
using namespace juce;

namespace {
const Colour paper (0xffece6d2), ink (0xff1d1b18), grey (0xff5f5a50), pale (0xff8f8878);
constexpr float PI = MathConstants<float>::pi;
constexpr float GY = 226.f;                       // ground line of Fig. 1

Font serif (float h, int style = Font::plain) { return Font (FontOptions (Font::getDefaultSerifFontName(), h, style)); }
uint32 hsh (uint32 i) { i *= 2654435761u; i ^= i >> 15; i *= 2246822519u; i ^= i >> 13; return i; }

void ln (Graphics& g, float x1, float y1, float x2, float y2, float w = 0.8f, Colour c = ink) { g.setColour (c); g.drawLine (x1, y1, x2, y2, w); }

void dashdot (Graphics& g, float x1, float y1, float x2, float y2, Colour c = grey)
{
    Path p; p.startNewSubPath (x1, y1); p.lineTo (x2, y2);
    Path d; const float dl[] = { 9.f, 2.f, 1.5f, 2.f };
    PathStrokeType (0.6f).createDashedStroke (d, p, dl, 4);
    g.setColour (c); g.fillPath (d);
}

void hatch (Graphics& g, const Path& clip, float sp = 3.f, float w = 0.5f, Colour c = grey, bool flip = false)
{
    g.saveState(); g.reduceClipRegion (clip);
    auto b = clip.getBounds(); g.setColour (c);
    for (float t = -b.getHeight(); t < b.getWidth(); t += sp)
        if (! flip) g.drawLine (b.getX() + t, b.getBottom(), b.getX() + t + b.getHeight(), b.getY(), w);
        else        g.drawLine (b.getX() + t, b.getY(), b.getX() + t + b.getHeight(), b.getBottom(), w);
    g.restoreState();
}
Path rectPath (float x, float y, float w, float h) { Path p; p.addRectangle (x, y, w, h); return p; }
void cutRect (Graphics& g, float x, float y, float w, float h, float sp = 2.6f)
{
    auto p = rectPath (x, y, w, h); g.setColour (paper); g.fillPath (p); hatch (g, p, sp, 0.55f, grey);
    g.setColour (ink); g.strokePath (p, PathStrokeType (1.f));
}

void arrow (Graphics& g, float tx, float ty, float dx, float dy)       // tip at (tx,ty), pointing along (dx,dy)
{
    Path t; t.startNewSubPath (tx, ty); t.lineTo (tx - dx * 7 - dy * 1.9f, ty - dy * 7 + dx * 1.9f); t.lineTo (tx - dx * 7 + dy * 1.9f, ty - dy * 7 - dx * 1.9f); t.closeSubPath();
    g.setColour (ink); g.fillPath (t);
}
void dimH (Graphics& g, float x1, float x2, float y, const String& txt)
{
    ln (g, x1, y, x2, y, 0.7f); arrow (g, x1, y, -1, 0); arrow (g, x2, y, 1, 0);
    g.setColour (ink); g.setFont (serif (9.5f));
    g.drawText ("~" + txt, Rectangle<float> ((x1 + x2) / 2 - 34, y - 12, 68, 11), Justification::centred);
}
void dimV (Graphics& g, float x, float y1, float y2, const String& txt)
{
    ln (g, x, y1, x, y2, 0.7f); arrow (g, x, y1, 0, -1); arrow (g, x, y2, 0, 1);
    g.saveState(); g.addTransform (AffineTransform::rotation (-PI / 2, x - 2, (y1 + y2) / 2));
    g.setColour (ink); g.setFont (serif (9.5f));
    g.drawText ("~" + txt, Rectangle<float> (x - 2 - 34, (y1 + y2) / 2 - 11, 68, 11), Justification::centred);
    g.restoreState();
}
String num (double v)
{
    const int n = roundToInt (v / 50.0) * 50;
    return n >= 1000 ? String (n / 1000) + " " + String (n % 1000).paddedLeft ('0', 3) : String (n);
}
void figTitle (Graphics& g, float cx, float y, int n)
{
    g.setColour (ink); g.setFont (serif (11.5f, Font::bold));
    g.drawText (String::fromUTF8 ("Фиг. ") + String (n) + ".", Rectangle<float> (cx - 40, y, 80, 14), Justification::centred);
}

void spruce (Graphics& g, float x, float base, float h, Colour line)
{
    const int T = h > 50 ? 5 : 4; const float hw = h * 0.27f;
    Path p; p.startNewSubPath (x, base - h);
    for (int t = 0; t < T; ++t) { const float yb = base - h + (t + 1) * h * 0.9f / T, w = hw * (t + 1) / T + 1.f; p.lineTo (x + w, yb); p.lineTo (x + w * 0.42f, yb); }
    p.lineTo (x + 1, base); p.lineTo (x - 1, base);
    for (int t = T - 1; t >= 0; --t) { const float yb = base - h + (t + 1) * h * 0.9f / T, w = hw * (t + 1) / T + 1.f; p.lineTo (x - w * 0.42f, yb); p.lineTo (x - w, yb); }
    p.closeSubPath();
    g.setColour (paper); g.fillPath (p); g.setColour (line); g.strokePath (p, PathStrokeType (0.8f));
}
void leafy (Graphics& g, float x, float base, float h, Colour line)
{
    const float cy = base - h * 0.66f, rx = h * 0.2f + 2.f, ry = h * 0.34f;
    ln (g, x, base, x, cy, 0.9f, line);
    g.setColour (paper); g.fillEllipse (x - rx, cy - ry, 2 * rx, 2 * ry);
    g.setColour (line); g.drawEllipse (x - rx, cy - ry, 2 * rx, 2 * ry, 0.8f);
}
void forest (Graphics& g, float x0, float x1, int seed, float density, float hmin, float hmax, Colour line)
{
    for (float x = x0; x < x1; x += 11.f / density)
    {
        const uint32 h = hsh ((uint32) (x * 3.f) + (uint32) seed);
        const float xx = x + (float) (h % 7), ht = hmin + (float) ((h >> 5) % 100) / 100.f * (hmax - hmin);
        if (((h >> 12) % 5) < 3) spruce (g, xx, GY - 1.f, ht, line); else leafy (g, xx, GY - 1.f, ht * 0.8f, line);
    }
}
void fencePost (Graphics& g, float x)
{
    ln (g, x, GY, x, GY - 24, 1.2f); ln (g, x, GY - 24, x + 6, GY - 30, 1.f); ln (g, x, GY - 24, x - 6, GY - 30, 1.f);
}
void wire (Graphics& g, float x1, float x2, float y)
{
    Path p; p.startNewSubPath (x1, y); p.quadraticTo ((x1 + x2) / 2, y + 5, x2, y);
    g.setColour (grey); g.strokePath (p, PathStrokeType (0.6f));
    for (float x = x1 + 6; x < x2 - 3; x += 7) { const float yy = y + 5.f * (1.f - std::pow ((x - (x1 + x2) / 2) / ((x2 - x1) / 2), 2.f)) * 0.5f + 0.2f; ln (g, x - 1.5f, yy - 1.5f, x + 1.5f, yy + 1.5f, 0.5f, grey); ln (g, x - 1.5f, yy + 1.5f, x + 1.5f, yy - 1.5f, 0.5f, grey); }
}

// honeycomb of hexagonal cells (pointy-top, circumradius r) filling the clip region `p`; the grid is rotated by ang around (px,py)
void honeycomb (Graphics& g, const Path& p, float r, float ang, float px, float py, float w = 0.45f, Colour c = grey)
{
    const auto b = p.getBounds();
    g.saveState(); g.reduceClipRegion (p);
    g.addTransform (AffineTransform::rotation (ang, px, py));
    Path cells;
    const float dx = std::sqrt (3.f) * r, dy = 1.5f * r, ext = std::hypot (b.getWidth(), b.getHeight()) + 2 * r, x0 = px - ext, y0 = py - ext;
    for (int row = 0; row * dy < 2 * ext; ++row)
        for (int col = 0; col * dx < 2 * ext; ++col)
        {
            const float hx = x0 + col * dx + ((row & 1) ? dx / 2 : 0.f), hy = y0 + row * dy;
            for (int k = 0; k < 6; ++k) { const float a = PI / 6.f + k * PI / 3.f - PI / 3.f, X = hx + r * std::cos (a), Y = hy + r * std::sin (a); if (k == 0) cells.startNewSubPath (X, Y); else cells.lineTo (X, Y); }
            cells.closeSubPath();
        }
    g.setColour (c); g.strokePath (cells, PathStrokeType (w));
    g.restoreState();
}

constexpr float DUB_CUT = GY - 10.f;              // where the Dubna sphere stands on its foundation ring

// shell of a sphere (centre cx,cy, outer radius R, thickness t) cut by the horizontal plane y = cutY; both ends are horizontal
void domeSection (Graphics& g, float cx, float cy, float R, float t, float cutY, bool lines = true, bool fill = true)
{
    const float Ri = R - t, d = cutY - cy;
    const float po = std::asin (jlimit (-1.f, 1.f, d / R)), pin = std::asin (jlimit (-1.f, 1.f, d / Ri));
    if (lines || fill)
    {
        g.saveState();
        g.reduceClipRegion (rectPath (0.f, 0.f, (float) kPlateW, cutY));
        Path circ; circ.addEllipse (cx - Ri, cy - Ri, 2 * Ri, 2 * Ri); g.reduceClipRegion (circ);
        if (fill) { g.setColour (paper); g.fillAll(); }
        if (lines)
        {
            g.setColour (pale);
            for (int k = 1; k < 8; ++k) { const float rx = Ri * std::cos (k * PI / 8.f); g.drawEllipse (cx - std::abs (rx), cy - Ri, 2 * std::abs (rx), 2 * Ri, 0.5f); }
            for (int k = -3; k <= 3; ++k) { const float a = k * PI / 8.f, rx = Ri * std::cos (a), yy = cy - Ri * std::sin (a); Path e; e.addCentredArc (cx, yy, rx, rx * 0.14f, 0.f, PI, 2 * PI, true); g.strokePath (e, PathStrokeType (0.5f)); }
        }
        g.restoreState();
    }
    Path ring; const int N = 90;
    for (int i = 0; i <= N; ++i) { const float th = -po + (PI + 2 * po) * i / (float) N; const float x = cx + R * std::cos (th), y = cy - R * std::sin (th); if (i == 0) ring.startNewSubPath (x, y); else ring.lineTo (x, y); }
    for (int i = N; i >= 0; --i) { const float th = -pin + (PI + 2 * pin) * i / (float) N; ring.lineTo (cx + Ri * std::cos (th), cy - Ri * std::sin (th)); }
    ring.closeSubPath();
    g.setColour (paper); g.fillPath (ring); hatch (g, ring, 2.2f, 0.6f, ink);
    g.setColour (ink); g.strokePath (ring, PathStrokeType (1.2f));
}
}

DomeInfo plateInfo (int which) { return which ? DomeInfo { 360.f, 144.f, 66.f, GY } : DomeInfo { 360.f, 174.f, 76.f, GY }; }

// ---------------------------------------------------------------------------------------------------------------------------
static void fig1 (Graphics& g, int which)
{
    const bool naro = which == 1;
    const auto D = plateInfo (which);
    const float cx = D.cx, cy = D.cy, R = D.r;
    figTitle (g, 360, 38, 1);

    // forest behind everything
    if (naro) { forest (g, 24.f, 206.f, 3, 1.f, 38.f, 64.f, pale); forest (g, 500.f, 696.f, 9, 1.f, 38.f, 64.f, pale); }
    else      { forest (g, 24.f, 696.f, 5, 1.3f, 40.f, 74.f, pale); }

    // ground: section hatch
    const float gb = naro ? 244.f : 250.f;
    { auto p = rectPath (22.f, GY, 676.f, gb - GY); hatch (g, p, 4.f, 0.5f, pale); }
    ln (g, 22, GY, 698, GY, 1.5f);
    ln (g, 22, gb, 698, gb, 0.5f, pale);

    if (naro)
    {
        // fence on posts, both sides
        for (float x : { 40.f, 68.f, 96.f, 624.f, 652.f, 680.f }) fencePost (g, x);
        for (float y : { GY - 20.f, GY - 11.f }) { wire (g, 40, 68, y); wire (g, 68, 96, y); wire (g, 624, 652, y); wire (g, 652, 680, y); }

        // the building in longitudinal section
        const float bx0 = 270.f, bx1 = 450.f, top = 170.f;
        cutRect (g, 266, GY, 188, 12, 3.f);                                     // foundation strip
        g.setColour (paper); g.fillRect (bx0, top, bx1 - bx0, GY - top);
        for (float x = bx0 + 18; x < bx1 - 12; x += 26)                         // windows of the far wall
        { g.setColour (grey); g.drawRect (x, top + 14, 11.f, 14.f, 0.7f); }
        g.setColour (grey); g.drawRect (bx0 + 6 + 74.f, GY - 24, 8.f, 24.f, 0.7f);   // door
        ln (g, bx0 + 6, 198, bx1 - 6, 198, 0.6f, grey);                          // intermediate floor
        cutRect (g, bx0, top - 6, bx1 - bx0, 6);                                 // roof slab
        cutRect (g, bx0, top, 6, GY - top); cutRect (g, bx1 - 6, top, 6, GY - top);
        cutRect (g, 332, 198, 4, GY - 198); cutRect (g, 402, 198, 4, GY - 198);
        // annexes
        cutRect (g, 214, 192, 56, 4); cutRect (g, 214, 192, 5, GY - 192);
        g.setColour (paper); g.fillRect (219.f, 196.f, 51.f, GY - 196.f);
        g.setColour (grey); g.drawRect (232.f, GY - 20, 8.f, 12.f, 0.7f);
        ln (g, 270, 192, 270, GY, 1.f);
        cutRect (g, 450, 200, 42, 4); cutRect (g, 487, 200, 5, GY - 200);
        g.setColour (paper); g.fillRect (450.f, 204.f, 37.f, GY - 204.f);
        ln (g, 450, 204, 450, GY, 1.f);
        // flange ring the dome stands on
        cutRect (g, cx - 63 - 8, top - 6 - 5, 16, 5, 2.f); cutRect (g, cx + 63 - 8, top - 6 - 5, 16, 5, 2.f);
        domeSection (g, cx, cy, R, 3.4f, top - 6, true, false);
    }
    else
    {
        // the sphere stands on a ring foundation; nothing of it is buried
        const float Rd = R - 3.4f, d = DUB_CUT - cy, ao = R * std::cos (std::asin (d / R)), ai = Rd * std::cos (std::asin (d / Rd));
        const float fb = GY + 14.f;                                               // bottom of the footing
        domeSection (g, cx, cy, R, 3.4f, DUB_CUT, true, true);
        g.setColour (paper); g.fillRect (cx - ai, DUB_CUT - 0.5f, 2 * ai, GY - DUB_CUT + 0.5f);   // the hall behind the section hides the forest
        for (int sg = -1; sg <= 1; sg += 2)
        {
            const float x0 = sg < 0 ? cx - ao - 4.f : cx + ai - 5.f;
            cutRect (g, x0, DUB_CUT, ao - ai + 9.f, fb - DUB_CUT, 2.4f);
        }
        cutRect (g, cx - ai + 5.f, GY, 2 * (ai - 5.f), 5.f, 2.4f);                 // floor slab between the footings
    }

    // axis and dimensions
    dashdot (g, cx, 66.f, cx, naro ? 252.f : 258.f);
    const float scale = naro ? 30000.0 / (2.0 * R) : 18000.0 / (2.0 * R);
    const float xl = cx - R, xr = cx + R;
    ln (g, xl, cy, xl, 63, 0.5f, pale); ln (g, xr, cy, xr, 63, 0.5f, pale);
    dimH (g, xl, xr, 66, num (2.0 * R * scale));
    const float topY = cy - R;
    ln (g, cx + 10, topY, 524, topY, 0.5f, pale);
    dimV (g, 520, topY, GY, num ((GY - topY) * scale));
    if (naro)
    {
        const float xs[4] = { 214.f, 270.f, 450.f, 492.f };
        for (float x : xs) ln (g, x, GY + 18, x, 258, 0.5f, pale);
        for (int i = 0; i < 3; ++i) dimH (g, xs[i], xs[i + 1], 256, num ((xs[i + 1] - xs[i]) * scale));
    }
    else
    {
        const float d = DUB_CUT - cy, ao = R * std::cos (std::asin (d / R)), xl2 = cx - ao - 4.f, xr2 = cx + ao + 4.f;
        ln (g, xl2, GY + 16, xl2, 258, 0.5f, pale); ln (g, xr2, GY + 16, xr2, 258, 0.5f, pale);
        dimH (g, xl2, xr2, 256, num ((xr2 - xl2) * scale));
    }
}

static void fig2 (Graphics& g, int which, float cx, float cy)
{
    const bool naro = which == 1;
    figTitle (g, cx, 270, 2);
    g.setColour (ink);
    const float r = 41.f;
    for (int k = 0; k < 12; ++k) { const float a = k * PI / 6.f; ln (g, cx, cy, cx + (r - 3) * std::cos (a), cy + (r - 3) * std::sin (a), 0.4f, pale); }
    for (float rr : { 13.f, 26.f }) { g.setColour (pale); g.drawEllipse (cx - rr, cy - rr, 2 * rr, 2 * rr, 0.5f); }
    g.setColour (ink); g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, 1.2f); g.drawEllipse (cx - r + 3.4f, cy - r + 3.4f, 2 * (r - 3.4f), 2 * (r - 3.4f), 0.8f);
    if (naro)
    {
        const float rf = 45.f;
        g.drawEllipse (cx - rf - 4, cy - rf - 4, 2 * (rf + 4), 2 * (rf + 4), 1.2f);
        for (int k = 0; k < 16; ++k) { const float a = k * PI / 8.f; const float bx = cx + rf * std::cos (a), by = cy + rf * std::sin (a); g.setColour (paper); g.fillEllipse (bx - 1.9f, by - 1.9f, 3.8f, 3.8f); g.setColour (ink); g.drawEllipse (bx - 1.9f, by - 1.9f, 3.8f, 3.8f, 0.8f); }
    }
    dashdot (g, cx - 60, cy, cx + 60, cy); dashdot (g, cx, cy - 56, cx, cy + 56);
    g.setColour (ink); g.setFont (serif (11.f, Font::italic));
    g.drawText ("a", Rectangle<float> (cx - 72, cy - 16, 12, 12), Justification::centred); g.drawText ("b", Rectangle<float> (cx + 60, cy - 16, 12, 12), Justification::centred);
}

static void fig3 (Graphics& g, int which, float cx, float cy)                // section ab: the same truncated sphere as Fig. 1, smaller
{
    figTitle (g, cx, 270, 3);
    const float R = 41.f, yb = cy + 14.f;
    const float dN = (which == 1 ? (170.f - 6.f - 144.f) / 66.f : (DUB_CUT - 174.f) / 76.f) * R;      // the centre sits dN above the cut plane
    const float c3 = yb - dN;
    domeSection (g, cx, c3, R, 2.6f, yb, false, false);
    const float ao = R * std::cos (std::asin (dN / R));
    cutRect (g, cx - ao - 4.f, yb, 12.f, 5.f, 2.f); cutRect (g, cx + ao - 8.f, yb, 12.f, 5.f, 2.f);
    ln (g, cx - R - 10, yb + 5, cx + R + 10, yb + 5, 0.8f);
    dashdot (g, cx, c3 - R - 6, cx, yb + 14);
    g.setColour (ink); g.setFont (serif (11.f, Font::italic));
    g.drawText ("a", Rectangle<float> (cx - R - 23, yb - 2, 12, 13), Justification::centred); g.drawText ("b", Rectangle<float> (cx + R + 11, yb - 2, 12, 13), Justification::centred);
}

static void fig4 (Graphics& g, float cx, float cy)                           // joint of the shell with its ring, enlarged
{
    figTitle (g, cx, 270, 4);
    const float y0 = cy + 26.f;
    cutRect (g, cx - 58, y0 - 14, 116, 14, 2.8f);                              // concrete ring beam
    cutRect (g, cx - 34, y0 - 20, 68, 6, 2.2f);                                // ring flange
    cutRect (g, cx - 34, y0 - 26, 68, 6, 2.2f);                                // flange of the shell
    Path wall; wall.startNewSubPath (cx - 6, y0 - 26); wall.lineTo (cx - 6, y0 - 70); wall.lineTo (cx - 2, y0 - 73); wall.lineTo (cx + 2, y0 - 67); wall.lineTo (cx + 6, y0 - 70); wall.lineTo (cx + 6, y0 - 26); wall.closeSubPath();
    g.setColour (paper); g.fillPath (wall); honeycomb (g, wall, 2.1f, 0.f, cx, y0 - 50, 0.5f, ink);        // honeycomb core between two skins
    ln (g, cx - 5, y0 - 26, cx - 5, y0 - 70.5f, 2.f); ln (g, cx + 5, y0 - 26, cx + 5, y0 - 70.5f, 2.f);   // the two glass-fibre skins
    g.setColour (ink); g.strokePath (wall, PathStrokeType (0.9f));
    for (int s = -1; s <= 1; s += 2)                                           // welds
    { Path w; w.startNewSubPath (cx + s * 6.f, y0 - 26); w.lineTo (cx + s * 6.f, y0 - 38); w.lineTo (cx + s * 13.f, y0 - 26); w.closeSubPath(); g.setColour (ink); g.fillPath (w); }
    for (int s = -1; s <= 1; s += 2)                                           // bolts
    {
        const float bx = cx + s * 22;
        g.setColour (paper); g.fillRect (bx - 2.2f, y0 - 31, 4.4f, 36.f); g.fillRect (bx - 5.5f, y0 - 35, 11.f, 4.f); g.fillRect (bx - 5.5f, y0 + 5, 11.f, 4.f);
        g.setColour (ink); g.drawRect (bx - 2.2f, y0 - 31, 4.4f, 36.f, 0.9f); g.drawRect (bx - 5.5f, y0 - 35, 11.f, 4.f, 0.9f); g.drawRect (bx - 5.5f, y0 + 5, 11.f, 4.f, 0.9f);
        dashdot (g, bx, y0 - 42, bx, y0 + 15);
    }
    dashdot (g, cx, y0 - 82, cx, y0 + 15);
    dimV (g, cx + 72, y0 - 14, y0, "60");
    dimH (g, cx - 22, cx + 22, y0 + 22, "420");
}

static void fig5 (Graphics& g, float cx, float cy)    // a panel is a sector of the sphere: trapezoid with arched sides; two skins + honeycomb core (upper skin cut away)
{
    figTitle (g, cx, 270, 5);
    const float topY = cy - 26, botY = cy + 26, tw = 16, bw = 36;
    Path P;
    P.startNewSubPath (cx - tw, topY); P.quadraticTo (cx, topY - 4, cx + tw, topY);
    P.quadraticTo (cx + (tw + bw) / 2 + 6, (topY + botY) / 2, cx + bw, botY);
    P.quadraticTo (cx, botY + 6, cx - bw, botY);
    P.quadraticTo (cx - (tw + bw) / 2 - 6, (topY + botY) / 2, cx - tw, topY); P.closeSubPath();
    g.setColour (paper); g.fillPath (P);
    honeycomb (g, P, 3.4f, 0.f, cx, cy);
    // the upper skin covers the top part: hatched, with a torn edge
    Point<float> tear[13];
    for (int i = 0; i <= 12; ++i) { const float x = cx - 44 + i * 88.f / 12.f; tear[i] = { x, cy + 1 - (x - (cx - 44)) * 0.12f + ((i & 1) ? 2.5f : -2.5f) }; }
    Path skin; skin.startNewSubPath (cx - 44, topY - 12); skin.lineTo (cx + 44, topY - 12); for (int i = 12; i >= 0; --i) skin.lineTo (tear[i]); skin.closeSubPath();
    g.saveState(); g.reduceClipRegion (P); g.setColour (paper); g.fillPath (skin); hatch (g, skin, 2.6f, 0.4f, grey, true); g.restoreState();
    Path edge; for (int i = 0; i <= 12; ++i) { if (i == 0) edge.startNewSubPath (tear[i]); else edge.lineTo (tear[i]); }
    g.saveState(); g.reduceClipRegion (P); g.setColour (ink); g.strokePath (edge, PathStrokeType (0.9f)); g.restoreState();
    g.setColour (ink); g.strokePath (P, PathStrokeType (1.3f));
    dashdot (g, cx, topY - 10, cx, botY + 12);
    dimH (g, cx - bw, cx + bw, botY + 14, "1 800"); dimV (g, cx + 54, topY, botY, "3 200");
}

static void fig6 (Graphics& g, int which, float cx, float cy)                // fence post (Naro-Fominsk) / footing of the sphere (Dubna)
{
    figTitle (g, cx, 270, 6);
    const float gy = cy + 18.f;
    if (which == 1)
    {
        ln (g, cx - 46, gy, cx + 46, gy, 1.4f);
        hatch (g, rectPath (cx - 46, gy, 92.f, 24.f), 3.5f, 0.5f, pale);
        for (float x : { cx - 30.f, cx + 30.f })
        {
            cutRect (g, x - 7, gy, 14, 20, 2.2f);
            g.setColour (paper); g.fillRect (x - 2.5f, gy - 52, 5.f, 52.f); g.setColour (ink); g.drawRect (x - 2.5f, gy - 52, 5.f, 52.f, 1.f);
            ln (g, x, gy - 52, x + 7, gy - 59, 1.f); ln (g, x, gy - 52, x - 7, gy - 59, 1.f);
        }
        for (float y : { gy - 44.f, gy - 34.f, gy - 24.f }) wire (g, cx - 30, cx + 30, y);
        dimV (g, cx - 40, gy - 52, gy, "2 400");
    }
    else
    {
        ln (g, cx - 50, gy, cx + 50, gy, 1.4f);
        hatch (g, rectPath (cx - 50, gy, 100.f, 36.f), 3.5f, 0.5f, pale);
        ln (g, cx - 50, gy + 36, cx + 50, gy + 36, 0.5f, pale);
        cutRect (g, cx - 24, gy - 8, 34, 30, 2.4f);                            // footing ring with its plinth
        cutRect (g, cx + 10, gy, 40, 6, 2.4f);                                 // floor slab
        const float tilt = 33.5f * PI / 180.f, L = 46.f, x0 = cx - 12, yw = gy - 8, th = 10.f;      // shell wall: the tangent of the sphere at its foot
        const float tx = x0 + L * std::sin (tilt), ty = yw - L * std::cos (tilt);
        Path w; w.startNewSubPath (x0, yw); w.lineTo (tx, ty); w.lineTo (tx + th * 0.3f, ty + 3); w.lineTo (tx + th * 0.65f, ty - 2); w.lineTo (tx + th, ty); w.lineTo (x0 + th, yw); w.closeSubPath();
        g.setColour (paper); g.fillPath (w); honeycomb (g, w, 1.9f, tilt, x0 + th / 2, yw, 0.5f, ink);
        ln (g, x0 + 0.9f, yw, tx + 0.9f, ty + 0.5f, 1.8f); ln (g, x0 + th - 0.9f, yw, tx + th - 0.9f, ty + 0.5f, 1.8f);
        g.setColour (ink); g.strokePath (w, PathStrokeType (0.9f));
        dimV (g, cx - 38, gy - 8, gy + 22, "2 100");
    }
}

void drawPlate (Graphics& g, int which)
{
    const bool naro = which == 1;
    g.fillAll (paper);
    Random rnd (77);                                                            // paper grain
    for (int i = 0; i < 2200; ++i) { g.setColour (Colour (0xff6b5d3a).withAlpha (0.02f + rnd.nextFloat() * 0.05f)); g.fillRect (rnd.nextFloat() * kPlateW, rnd.nextFloat() * kPlateH, 1.2f, 1.2f); }
    g.setGradientFill (ColourGradient (Colours::transparentBlack, kPlateW / 2.f, kPlateH / 2.f, Colour (0x30604a20), 0.f, 0.f, true));
    g.fillRect (0, 0, kPlateW, kPlateH);

    g.setColour (ink); g.setFont (serif (11.5f, Font::italic));
    g.drawText (String::fromUTF8 (naro ? "Лист 2. (Наро-Фоминск.)" : "Лист 1. (Дубна.)"), Rectangle<float> (kPlateW - 220.f, 14.f, 204.f, 16.f), Justification::centredRight);

    fig1 (g, which);
    const float cy = 340.f;
    fig2 (g, which, 88.f, cy); fig3 (g, which, 224.f, cy); fig4 (g, 360.f, cy); fig5 (g, 496.f, cy); fig6 (g, which, 632.f, cy);

    // caption
    const String cap = naro
        ? String::fromUTF8 ("Фиг. 1 — продольный разрез купола на здании; 2 — вид сверху с кольцом фланца; 3 — сечение по ab; 4 — узел крепления купола к фланцу (увеличено); 5 — сотовая панель оболочки; 6 — ограждение.")
        : String::fromUTF8 ("Фиг. 1 — продольный разрез шара на фундаментном кольце; 2 — вид сверху; 3 — сечение по ab; 4 — узел крепления оболочки к кольцу (увеличено); 5 — сотовая панель оболочки; 6 — фундаментное кольцо.");
    g.setColour (grey); g.setFont (serif (10.5f));
    g.drawFittedText (cap, Rectangle<int> (45, 402, kPlateW - 90, 34), Justification::centred, 3, 1.f);
    g.setColour (ink);
    g.setFont (serif (13.5f, Font::bold | Font::italic));
    g.drawText (String::fromUTF8 ("Свёрточный ревербератор на основе импульсной характеристики системы ПРО А-35."), Rectangle<int> (20, 460, kPlateW - 40, 20), Justification::centred);
}
