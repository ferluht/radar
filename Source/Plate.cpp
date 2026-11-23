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
    g.drawText (txt, Rectangle<float> ((x1 + x2) / 2 - 34, y - 12, 68, 11), Justification::centred);
}
void dimV (Graphics& g, float x, float y1, float y2, const String& txt)
{
    ln (g, x, y1, x, y2, 0.7f); arrow (g, x, y1, 0, -1); arrow (g, x, y2, 0, 1);
    g.saveState(); g.addTransform (AffineTransform::rotation (-PI / 2, x - 2, (y1 + y2) / 2));
    g.setColour (ink); g.setFont (serif (9.5f));
    g.drawText (txt, Rectangle<float> (x - 2 - 34, (y1 + y2) / 2 - 11, 68, 11), Justification::centred);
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

// the dome shell cut by the plane y = cutY (centre cy, outer radius R, thickness t): hatched ring + inner sphere lines
void domeSection (Graphics& g, float cx, float cy, float R, float t, float cutY)
{
    const float ph = std::asin (juce::jlimit (-1.f, 1.f, (cutY - cy) / R));
    const float Ri = R - t;
    // inside: far shell lines (meridians and latitudes) in thin grey
    g.saveState();
    g.reduceClipRegion (Rectangle<int> (0, 0, kPlateW, (int) cutY));
    Path circ; circ.addEllipse (cx - Ri, cy - Ri, 2 * Ri, 2 * Ri); g.reduceClipRegion (circ);
    g.setColour (pale);
    for (int k = 1; k < 8; ++k) { const float rx = Ri * std::cos (k * PI / 8.f); g.drawEllipse (cx - std::abs (rx), cy - Ri, 2 * std::abs (rx), 2 * Ri, 0.5f); }
    for (int k = -3; k <= 3; ++k) { const float a = k * PI / 8.f, rx = Ri * std::cos (a), yy = cy - Ri * std::sin (a); Path e; e.addCentredArc (cx, yy, rx, rx * 0.14f, 0.f, PI, 2 * PI, true); g.strokePath (e, PathStrokeType (0.5f)); }
    g.restoreState();
    // the cut shell
    Path ring;
    for (int i = 0; i <= 90; ++i) { const float th = -ph + (PI + 2 * ph) * i / 90.f; const float x = cx + R * std::cos (th), y = cy - R * std::sin (th); if (i == 0) ring.startNewSubPath (x, y); else ring.lineTo (x, y); }
    for (int i = 90; i >= 0; --i) { const float th = -ph + (PI + 2 * ph) * i / 90.f; ring.lineTo (cx + Ri * std::cos (th), cy - Ri * std::sin (th)); }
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
        domeSection (g, cx, cy, R, 3.4f, top - 6);
    }
    else
    {
        // the ball half sunk in the ground: cavity below the ground line, shell continues down
        Path inner; inner.addEllipse (cx - (R - 3.4f), cy - (R - 3.4f), 2 * (R - 3.4f), 2 * (R - 3.4f));
        g.setColour (paper); g.fillPath (inner);                                  // the cavity hides the forest behind it
        // far lines inside the buried part
        g.saveState(); g.reduceClipRegion (Rectangle<int> (0, (int) GY, kPlateW, 60)); g.reduceClipRegion (inner); g.setColour (pale);
        for (int k = 1; k < 8; ++k) { const float rx = (R - 3.4f) * std::cos (k * PI / 8.f); g.drawEllipse (cx - std::abs (rx), cy - (R - 3.4f), 2 * std::abs (rx), 2 * (R - 3.4f), 0.5f); }
        g.restoreState();
        domeSection (g, cx, cy, R, 3.4f, GY);
        // lower shell, buried
        Path low; const float ph = std::asin ((GY - cy) / R), Ri = R - 3.4f;
        for (int i = 0; i <= 60; ++i) { const float th = -ph - (PI - 2 * ph) * i / 60.f; const float x = cx + R * std::cos (th), y = cy - R * std::sin (th); if (i == 0) low.startNewSubPath (x, y); else low.lineTo (x, y); }
        for (int i = 60; i >= 0; --i) { const float th = -ph - (PI - 2 * ph) * i / 60.f; low.lineTo (cx + Ri * std::cos (th), cy - Ri * std::sin (th)); }
        low.closeSubPath();
        g.setColour (paper); g.fillPath (low); hatch (g, low, 2.2f, 0.6f, ink); g.setColour (ink); g.strokePath (low, PathStrokeType (1.2f));
        // moss tufts at the ground line
        for (float x = cx - R - 26; x < cx + R + 26; x += 7.f) { if (x > cx - R * 0.98f && x < cx + R * 0.98f) continue; const float h = 3.f + (float) (hsh ((uint32) x * 5u) % 5u); ln (g, x, GY, x - 2, GY - h, 0.8f); ln (g, x, GY, x + 1, GY - h - 1, 0.8f); }
        // a few trees in front of the ball: it lies in the forest
        spruce (g, cx - R + 6, GY + 2, 58, ink); spruce (g, cx + R - 8, GY + 2, 66, ink); leafy (g, cx + R + 26, GY + 2, 48, ink); spruce (g, cx - R - 30, GY + 2, 60, ink);
    }

    // axis and dimensions
    dashdot (g, cx, 66.f, cx, naro ? 252.f : 258.f);
    const float scale = naro ? 18000.0 / (2.0 * 62.9) : 18000.0 / (2.0 * R);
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
        ln (g, cx + R + 4, gb, 540, gb, 0.5f, pale); ln (g, cx + R + 4, GY, 540, GY, 0.5f, pale);
        dimV (g, 536, GY, cy + R, num ((cy + R - GY) * scale));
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

static void fig3 (Graphics& g, float cx, float cy)
{
    figTitle (g, cx, 270, 3);
    const float R = 44.f, Ri = 40.f;
    Path ring; ring.addCentredArc (cx, cy + 8, R, R, 0.f, -PI / 2, PI / 2, true); ring.lineTo (cx, cy + 8 + Ri);
    ring.clear();
    for (int i = 0; i <= 60; ++i) { const float th = PI * i / 60.f; const float x = cx + R * std::cos (th), y = cy + 8 - R * std::sin (th); if (i == 0) ring.startNewSubPath (x, y); else ring.lineTo (x, y); }
    for (int i = 60; i >= 0; --i) { const float th = PI * i / 60.f; ring.lineTo (cx + Ri * std::cos (th), cy + 8 - Ri * std::sin (th)); }
    ring.closeSubPath();
    g.setColour (paper); g.fillPath (ring); hatch (g, ring, 2.2f, 0.6f, ink); g.setColour (ink); g.strokePath (ring, PathStrokeType (1.2f));
    for (int k = 1; k < 6; ++k)                                               // ribs on the inside
    {
        const float th = PI * k / 6.f, x = cx + Ri * std::cos (th), y = cy + 8 - Ri * std::sin (th);
        Path rb; rb.addRectangle (-1.8f, 0.f, 3.6f, 6.f); rb.applyTransform (AffineTransform::rotation (PI / 2 - th).translated (x, y));
        g.setColour (paper); g.fillPath (rb); hatch (g, rb, 1.8f, 0.5f, grey); g.setColour (ink); g.strokePath (rb, PathStrokeType (0.8f));
    }
    ln (g, cx - R - 8, cy + 8, cx + R + 8, cy + 8, 0.8f);
    dashdot (g, cx, cy - 46, cx, cy + 30);
    g.setColour (ink); g.setFont (serif (11.f, Font::italic));
    g.drawText ("a b", Rectangle<float> (cx - 20, cy + 14, 40, 13), Justification::centred);
}

static void fig4 (Graphics& g, float cx, float cy)
{
    figTitle (g, cx, 270, 4);
    const float y0 = cy + 22.f;                                               // underside of the roof slab
    cutRect (g, cx - 56, y0 - 14, 112, 14, 2.8f);                              // slab
    cutRect (g, cx - 40, y0 - 24, 80, 10, 2.4f);                               // flange ring
    for (int s = -1; s <= 1; s += 2)
    {
        const float bx = cx + s * 28;
        g.setColour (paper); g.fillRect (bx - 2.5f, y0 - 24 - 7, 5.f, 38.f);
        g.setColour (ink); g.drawRect (bx - 2.5f, y0 - 24 - 7, 5.f, 38.f, 0.9f);
        g.drawRect (bx - 6.f, y0 - 24 - 12, 12.f, 5.f, 0.9f);                  // bolt head
        g.drawRect (bx - 6.f, y0 + 6, 12.f, 5.f, 0.9f);                        // nut
        dashdot (g, bx, y0 - 44, bx, y0 + 18);
    }
    Path wall; wall.startNewSubPath (cx - 4, y0 - 24); wall.lineTo (cx + 3, y0 - 24); wall.lineTo (cx + 10, y0 - 70); wall.lineTo (cx + 3, y0 - 70); wall.closeSubPath();
    g.setColour (paper); g.fillPath (wall); hatch (g, wall, 2.f, 0.55f, ink); g.setColour (ink); g.strokePath (wall, PathStrokeType (1.1f));
    ln (g, cx + 2, y0 - 72, cx + 11, y0 - 72, 0.8f); ln (g, cx + 4, y0 - 76, cx + 13, y0 - 66, 0.8f);     // break line
    dimV (g, cx - 66, y0 - 14, y0, "60");
    dimH (g, cx - 28, cx + 28, y0 + 22, "420");
}

static void fig5 (Graphics& g, float cx, float cy)
{
    figTitle (g, cx, 270, 5);
    const float R = 44.f;
    Point<float> v[6], w[6];
    for (int i = 0; i < 6; ++i) { const float a = i * PI / 3.f; v[i] = { cx + R * std::cos (a), cy + R * std::sin (a) }; w[i] = { cx + R * 0.5f * std::cos (a + PI / 6), cy + R * 0.5f * std::sin (a + PI / 6) }; }
    g.setColour (ink);
    for (int i = 0; i < 6; ++i) { const int j = (i + 1) % 6; ln (g, v[i].x, v[i].y, v[j].x, v[j].y, 1.2f); ln (g, cx, cy, v[i].x, v[i].y, 0.6f, grey); ln (g, w[i].x, w[i].y, v[i].x, v[i].y, 0.5f, grey); ln (g, w[i].x, w[i].y, v[j].x, v[j].y, 0.5f, grey); ln (g, w[i].x, w[i].y, w[j].x, w[j].y, 0.5f, grey); }
    Path t; t.startNewSubPath (cx, cy); t.lineTo (v[0]); t.lineTo (w[0]); t.closeSubPath(); hatch (g, t, 2.f, 0.5f, ink);
    dimH (g, v[3].x, v[0].x, cy + R * 0.866f + 10, "1 800");
}

static void fig6 (Graphics& g, int which, float cx, float cy)
{
    figTitle (g, cx, 270, 6);
    const float gy = cy + 18.f;
    ln (g, cx - 46, gy, cx + 46, gy, 1.4f);
    auto soil = rectPath (cx - 46, gy, 92.f, which == 1 ? 24.f : 36.f); hatch (g, soil, 3.5f, 0.5f, pale);
    if (which == 1)
    {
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
        const float rc = 30.f, ccy = gy + 4.f;
        Path inner; inner.addEllipse (cx - rc, ccy - rc, 2 * rc, 2 * rc);
        g.setColour (paper); g.fillPath (inner);
        Path ring; ring.setUsingNonZeroWinding (false); ring.addEllipse (cx - rc - 3.4f, ccy - rc - 3.4f, 2 * rc + 6.8f, 2 * rc + 6.8f); ring.addEllipse (cx - rc, ccy - rc, 2 * rc, 2 * rc);
        hatch (g, ring, 2.f, 0.6f, ink); g.setColour (ink); g.strokePath (ring, PathStrokeType (1.1f));
        ln (g, cx - 46, gy, cx - rc - 3.4f, gy, 1.4f); ln (g, cx + rc + 3.4f, gy, cx + 46, gy, 1.4f);
        for (float x = cx - 44; x < cx + 44; x += 8) { if (std::abs (x - cx) < 28.f) continue; ln (g, x, gy, x - 2, gy - 6, 0.8f); }
        dimV (g, cx - 44, gy, gy + 34, "2 800");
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
    fig2 (g, which, 88.f, cy); fig3 (g, 224.f, cy); fig4 (g, 360.f, cy); fig5 (g, 496.f, cy); fig6 (g, which, 632.f, cy);

    // caption
    const String cap = naro
        ? String::fromUTF8 ("Фиг. 1. Продольный разрез купола на здании. Фиг. 2. Вид сверху с кольцом фланца. Фиг. 3. Сечение по ab. Фиг. 4. Узел крепления купола к фланцу в увеличенном масштабе. Фиг. 5. Схема панелей оболочки. Фиг. 6. Ограждение на столбах.")
        : String::fromUTF8 ("Фиг. 1. Продольный разрез шара, заглублённого в грунт. Фиг. 2. Вид сверху. Фиг. 3. Сечение по ab. Фиг. 4. Узел стыка оболочки в увеличенном масштабе. Фиг. 5. Схема панелей оболочки. Фиг. 6. Заглубление шара в грунт.");
    g.setColour (ink); g.setFont (serif (12.5f, Font::bold));
    g.drawFittedText (cap, Rectangle<int> (34, 398, kPlateW - 68, 52), Justification::centred, 3, 1.f);
    g.setFont (serif (13.5f, Font::bold | Font::italic));
    g.drawText (String::fromUTF8 ("Свёрточный ревербератор на основе импульсной характеристики системы ПРО А-35."), Rectangle<int> (20, 460, kPlateW - 40, 20), Justification::centred);
}
