#include "PluginEditor.h"
using juce::Colour; using juce::Graphics; using juce::Rectangle;

static juce::Font mono (float h, bool bold = false)
{ return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, bold ? juce::Font::bold : juce::Font::plain)); }
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

// ---- ported 1:1 from LOOPA's RADAR screen (effects_audio/ConvReverb/ConvReverb.cpp) ----
namespace {
inline uint32_t hsh(uint32_t i) { i = i * 2654435761u; i ^= i >> 15; i *= 2246822519u; i ^= i >> 13; return i; }

void cloud(Canvas * s, float x, int base, float sc, int kind, uint32_t line, uint32_t bg) {
    // bumps: centre offset (in radii of the first bump), radius, for three shapes
    static const float shapes[3][5][2] = {
        {{0.0f, 0.9f}, {1.5f, 1.5f}, {3.1f, 1.1f}, {4.3f, 0.7f}, {-1.2f, 0.6f}},
        {{0.0f, 1.2f}, {1.7f, 0.9f}, {3.0f, 1.4f}, {-1.6f, 0.7f}, {4.4f, 0.6f}},
        {{0.0f, 0.8f}, {1.3f, 1.3f}, {2.7f, 1.0f}, {3.8f, 0.6f}, {-1.0f, 0.5f}}};
    const float u = 8.f * sc;
    float cx[5], r[5];
    for (int i = 0; i < 5; i++) { cx[i] = x + shapes[kind][i][0] * u; r[i] = shapes[kind][i][1] * u; }
    float left = 1e9f, right = -1e9f;
    for (int i = 0; i < 5; i++) { left = std::min(left, cx[i] - r[i]); right = std::max(right, cx[i] + r[i]); }
    for (int i = 0; i < 5; i++) s->fillCircle((int)cx[i], base, (int)r[i], bg);                 // the cloud hides what is behind it
    s->fillRect((int)left, base - 1, (int)(right - left) + 1, 3, bg);
    for (int i = 0; i < 5; i++) {                                                                // outline: upper arc of each bump, only where outside the others
        float px = 0, py = 0; bool pv = false;
        for (int a = 180; a <= 360; a += 6) {
            const float rad = a * 0.0174533f, X = cx[i] + cosf(rad) * r[i], Y = base + sinf(rad) * r[i];
            bool inside = false;
            for (int j = 0; j < 5 && !inside; j++) if (j != i) { const float dx = X - cx[j], dy = Y - base; inside = dx * dx + dy * dy < r[j] * r[j] - 1.f; }
            if (!inside && pv) s->drawLine((int)px, (int)py, (int)X, (int)Y, line);
            px = X; py = Y; pv = !inside;
        }
    }
    s->drawFastHLine((int)left, base, (int)(right - left), line);                               // flat base
}
// A spruce as a layered silhouette (tiers with notches), filled with the background so nearer trees hide farther ones.
// sway = displacement of the tip in px; the foot stays put, the shift grows with the square of the height above it.
void spruce(Canvas * s, int x, int base, int h, uint32_t line, uint32_t bg, float sway) {
    const int T = h > 50 ? 5 : 4;
    int16_t px[32], py[32]; int n = 0;
    auto sx = [&](float yy) { const float f = ((float)base - yy) / (float)h; return sway * f * f; };
    px[n] = (int16_t)(x + sx(base - h)); py[n] = (int16_t)(base - h); n++;
    const float hw = h * 0.27f;
    for (int t = 0; t < T; t++) {
        const float yb = base - h + (t + 1) * (h * 0.90f) / T, w = hw * (t + 1) / T + 1.f, o = sx(yb);
        px[n] = (int16_t)(x + o + w);         py[n] = (int16_t)yb; n++;
        px[n] = (int16_t)(x + o + w * 0.42f); py[n] = (int16_t)yb; n++;
    }
    px[n] = (int16_t)(x + 1); py[n] = (int16_t)base; n++;
    px[n] = (int16_t)(x - 1); py[n] = (int16_t)base; n++;
    for (int t = T - 1; t >= 0; t--) {
        const float yb = base - h + (t + 1) * (h * 0.90f) / T, w = hw * (t + 1) / T + 1.f, o = sx(yb);
        px[n] = (int16_t)(x + o - w * 0.42f); py[n] = (int16_t)yb; n++;
        px[n] = (int16_t)(x + o - w);         py[n] = (int16_t)yb; n++;
    }
    s->fillPolygon(px, py, (uint8_t)n, bg);
    px[n] = px[0]; py[n] = py[0];
    s->drawPolyline(px, py, n + 1, line);
}

// A deciduous tree (birch / maple): trunk and a wobbly crown.
void leafy(Canvas * s, int x, int base, int h, uint32_t seed, uint32_t line, uint32_t bg, float sway) {
    const float cy = base - h * 0.66f, rx = h * 0.17f + 2.f, ry = h * 0.33f, o = sway * 0.44f;   // the crown moves, the trunk bends
    s->drawLine(x, base, x + (int)o, (int)cy, line);
    s->drawLine(x + 1, base, x + 1 + (int)o, (int)cy, line);
    int16_t px[16], py[16];
    for (int i = 0; i < 13; i++) {
        const float a = i * 6.2832f / 13.f, j = 0.80f + 0.30f * ((hsh(seed * 13 + i) >> 3) % 100) / 100.f;
        px[i] = (int16_t)(x + o + cosf(a) * rx * j); py[i] = (int16_t)(cy + sinf(a) * ry * j);
    }
    s->fillPolygon(px, py, 13, bg);
    px[13] = px[0]; py[13] = py[0];
    s->drawPolyline(px, py, 14, line);
}

// A bomber in side view, nose to the right for dir = +1 (mirrored for -1), about 30 px long. type 0 = B-52 (very tall fin, drooping wing, twin
// engine pods hanging on pylons), type 1 = Tu-95 (cigar fuselage, swept wing, four turboprop nacelles with spinning prop discs). Line art in the
// drawing's two inks, filled with the background so it hides what is behind it; a faint dotted contrail follows.
void warplane(Canvas * s, int x, int y, int dir, int type, int frame, float sc, uint32_t ink, uint32_t dim, uint32_t bg) {
    // sc = size: a plane flying higher is farther away, so smaller (0.7 .. 1)
    auto X = [&](int dx) { return (int16_t)(x + dir * (int)lroundf(dx * sc)); };
    auto Y = [&](int dy) { return (int16_t)(y + (int)lroundf(dy * sc)); };
    auto poly = [&](const int (*p)[2], int n, uint32_t fillc, uint32_t line) {
        int16_t px[8], py[8];
        for (int i = 0; i < n; i++) { px[i] = X(p[i][0]); py[i] = Y(p[i][1]); }
        s->fillPolygon(px, py, (uint8_t)n, fillc);
        px[n] = px[0]; py[n] = py[0];
        s->drawPolyline(px, py, n + 1, line);
    };
    // contrail: dotted, fading, behind the tail
    for (int i = 0; i < 18; i++) {
        const int dx = -19 - i * 3;
        s->drawPixel(X(dx), Y(1 + (type ? 0 : 1)), Canvas::lerpColor(dim, bg, i / 18.f));
    }
    // long slender wings (nuclear bombers: a huge span on a thin body): far wing peeks up behind the fuselage, the near one droops towards the viewer
    s->drawLine(X(4), Y(-1), X(-12), Y(-9), dim);
    s->drawLine(X(1), Y(-1), X(-12), Y(-9), dim);
    static const int fin[4][2] = {{-15, -1}, {-17, -9}, {-12, -9}, {-9, -2}};
    poly(fin, 4, bg, ink);
    if (type == 0) {   // B-52: needle fuselage, very tall fin, drooping wing with pods on pylons
        static const int fus[5][2] = {{-16, 0}, {9, -1}, {16, 0}, {9, 1}, {-14, 1}};
        poly(fus, 5, bg, ink);
    } else {           // Tu-95: thin cigar fuselage with a pointed nose
        static const int fus[6][2] = {{-16, 0}, {-10, -1}, {9, -1}, {17, 0}, {9, 1}, {-10, 1}};
        poly(fus, 6, bg, ink);
    }
    s->drawLine(X(-14), Y(-1), X(-18), Y(-3), ink);                      // tailplane
    s->drawLine(X(5), Y(1), X(-15), Y(12), ink);                         // near wing: leading edge ...
    s->drawLine(X(1), Y(1), X(-15), Y(12), dim);                         // ... and trailing edge
    const int nx[2] = {-2, -7}, ny[2] = {4, 8};                           // two engines on the near wing (two more on the far one, not drawn)
    if (type == 0) {   // B-52 pods hang below the wing
        for (int i = 0; i < 2; i++) { s->fillRect(std::min(X(nx[i] - 1), X(nx[i] + 1)), Y(ny[i] + 1), 3, 2, ink); s->drawPixel(X(nx[i]), Y(ny[i]), dim); }
    } else {           // Tu-95 nacelles ahead of the wing, a prop disc each (it flickers between two lengths)
        const bool f = (frame / 2) & 1;
        for (int i = 0; i < 2; i++) {
            s->fillRect(std::min(X(nx[i] - 2), X(nx[i] + 4)), Y(ny[i]), 7, 2, ink);
            s->drawLine(X(nx[i] + 5), Y(ny[i] - (f ? 3 : 2)), X(nx[i] + 5), Y(ny[i] + (f ? 4 : 3)), dim);
        }
    }
}

// A military UAZ-469 jeep in side view, nose to the right for dir = +1 (mirrored for -1). x = centre, y0 = the ground the wheels stand on.
// Boxy body, flat roof, a window. Line art in the two inks, filled with the background (no markings: they read as digits / stains at this size).
void uaz(Canvas * s, int x, int y0, int dir, int frame, uint32_t ink, uint32_t dim, uint32_t bg) {
    // plain boxy SUV in profile, all straight lines: long low body with a flat bonnet, a square cabin on top, round wheels, spare on the tailgate
    auto X = [&](int dx) { return (int16_t)(x + dir * dx); };
    auto Y = [&](int dy) { return (int16_t)(y0 + dy); };
    s->fillCircle(X(-17), Y(-9), 3, bg); s->drawCircle(X(-17), Y(-9), 3, ink); s->drawPixel(X(-17), Y(-9), dim);   // spare wheel
    static const int sil[9][2] = {{-15, -5}, {-15, -11}, {-12, -11}, {-12, -17}, {5, -17}, {5, -11}, {15, -11}, {15, -5}, {-15, -5}};
    int16_t px[9], py[9];
    for (int i = 0; i < 9; i++) { px[i] = X(sil[i][0]); py[i] = Y(sil[i][1]); }
    s->fillPolygon(px, py, 8, bg);
    s->drawPolyline(px, py, 9, ink);
    s->drawRect(std::min(X(-10), X(-5)), Y(-15), 6, 4, dim);               // rear window
    s->drawRect(std::min(X(-3), X(3)), Y(-15), 7, 4, dim);                 // front window
    s->drawFastVLine(X(15), Y(-10), 4, dim);                               // grille
    s->drawPixel(X(14), Y(-9), ink);                                       // headlight
    s->drawFastHLine(std::min(X(15), X(17)), Y(-5), 3, ink);               // bumper
    for (int wx : {-9, 9}) {                                               // round wheels, tyre + hub
        s->fillCircle(X(wx), Y(-4), 4, bg); s->drawCircle(X(wx), Y(-4), 4, ink);
        s->drawCircle(X(wx), Y(-4), 1, dim);
    }
    (void)frame;
}

// A soldier on foot, walking in direction dir (step toggles the legs): helmet, body, rifle over the shoulder. Feet at (x, y).
void soldier(Canvas * s, int x, int y, int dir, int step, uint32_t ink, uint32_t dim, uint32_t bg) {
    s->fillRect(x - 1, y - 9, 3, 2, ink);                                  // helmet
    s->fillRect(x - 1, y - 7, 3, 4, dim);                                  // body
    s->drawRect(x - 1, y - 7, 3, 4, ink);
    s->drawLine(x - dir, y - 8, x + dir * 3, y - 4, ink);                  // rifle
    if (step & 1) { s->drawFastVLine(x - 1, y - 3, 3, ink); s->drawFastVLine(x + 1, y - 3, 2, ink); }
    else          { s->drawFastVLine(x - 1, y - 3, 2, ink); s->drawFastVLine(x + 1, y - 3, 3, ink); }
    (void)bg;
}
}

void BlueprintLnF::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    g.setColour (Colour (196, 224, 247)); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.2f);
    g.setColour (Colour (206, 54, 46));
    g.drawLine (c.x + std::sin (ang) * r * 0.35f, c.y - std::cos (ang) * r * 0.35f, c.x + std::sin (ang) * r, c.y - std::cos (ang) * r, 1.8f);
}

VerbEditor::VerbEditor (VerbProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    setSize (kW * kScale, kH * kScale + kStrip);
    const char* ids[1]   = { "mix" };
    const char* names[1] = { "MIX" };
    for (int i = 0; i < 1; ++i)
    {
        auto& k = knobs[i]; k.name = names[i];
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.s.setPopupDisplayEnabled (true, true, this);
        addAndMakeVisible (k.s);
        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.s);
    }
    startTimerHz (30);
}

void VerbEditor::resized()
{
    knobs[0].s.setBounds ((getWidth() - 36) / 2, kH * kScale + 8, 36, 36);
}

void VerbEditor::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 2; ++i)
        if (nameRect[i].contains (e.getPosition()))
            if (auto* prm = proc.apvts.getParameter ("ir")) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); prm->endChangeGesture(); }
}

void VerbEditor::timerCallback()
{
    cv.begin(); drawPicture (proc.currentIR()); cv.end();
    repaint();
}

void VerbEditor::paint (Graphics& g)
{
    g.fillAll (Colour (10, 28, 58));

    // nearest-neighbour upscale by an integer that makes one canvas pixel an exact block of real screen pixels
    float ds = 1.f;
    if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) ds = (float) d->scale;
    const int f = juce::jmax (1, juce::roundToInt (ds * kScale));
    if (f != upFactor || ! up.isValid()) { up = juce::Image (juce::Image::ARGB, kW * f, kH * f, false); upFactor = f; }
    {
        juce::Image::BitmapData src (cv.img, juce::Image::BitmapData::readOnly), dst (up, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < kH * f; ++y)
        {
            auto* sp = (const uint32_t*) src.getLinePointer (y / f);
            auto* dp = (uint32_t*) dst.getLinePointer (y);
            for (int x = 0; x < kW * f; ++x) dp[x] = sp[x / f];
        }
    }
    g.setImageResamplingQuality (Graphics::lowResamplingQuality);
    g.drawImage (up, 0, 0, kW * kScale, kH * kScale, 0, 0, up.getWidth(), up.getHeight());

    const int which = proc.currentIR();
    // title: both names, the chosen one bright with a rule and the red star (as the name in RADAR)
    const char* nm[2] = { "ДУБНА", "НАРО-ФОМИНСК" };
    const float k = (float) kScale;
    float x = 26.f * k;
    g.setFont (mono (5.6f * k, true));
    for (int i = 0; i < 2; ++i)
    {
        const int w = (int) juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), U (nm[i])) + 4;
        nameRect[i] = { (int) x - 4, (int) (28 * k) - 6, w + 8, 22 };
        g.setColour (i == which ? Colour (196, 224, 247) : Colour (84, 124, 168));
        g.drawText (U (nm[i]), (int) x, (int) (28 * k) - 1, w, 14, juce::Justification::centredLeft);
        if (i == which)
        {
            g.fillRect (x, 28 * k + 16.f, (float) w, 1.f);
            juce::Path star; star.addStar ({ x + (float) w + 9.f * k * 0.6f, 28.f * k + 7.f }, 5, 2.2f * k, 3.9f * k, -juce::MathConstants<float>::halfPi);
            g.setColour (Colour (206, 54, 46)); g.fillPath (star);
        }
        x += (float) w + 20.f * k;
    }
    g.setColour (Colour (84, 124, 168)); g.setFont (mono (9.f));
    for (int i = 0; i < 1; ++i)
        g.drawText (knobs[i].name, knobs[i].s.getBounds().withSizeKeepingCentre (80, 12).withY (knobs[i].s.getBottom() + 2), juce::Justification::centred);
}

void VerbEditor::drawPicture (int which)
{
    Canvas* s = &cv;
    const bool naro = which == 1;
    auto C = [] (int r, int g, int b) { return Canvas::rgb (r, g, b); };
    const uint32_t bg = C(10, 28, 58), ink = C(196, 224, 247), dim = C(84, 124, 168);
    const int W = kW, OFF = 32, HOR = 124 + OFF;
    int DOORX = 153, R = 40, CX = 160, RF = 100 + OFF, EY = RF - 10, RB = EY - 8, ERX = 31, ERY = 4, CUT = 25, CY = EY - CUT;
    const float spin = 0.26f;
    const float dec = 0.5f;
    if (! naro) { R = 52; CX = 168; CUT = R - 16; CY = HOR - CUT; }

    s->fillScreen (bg);

    // radar arcs (dashed) out of the dome on every input burst
    {
        const float sig = proc.inLevel.load();
        if (ring_cd > 0) ring_cd--;
        if (sig > 0.04f && ring_cd == 0)
            for (auto& r : rings) if (! r.alive) { r.alive = true; r.r = (float) R + 4.f; r.life = 1.f; ring_cd = 20; break; }
        const float lifeStep = 1.f / (36.f + dec * 160.f);
        for (auto& r : rings)
        {
            if (! r.alive) continue;
            r.r += 0.7f; r.life -= lifeStep;
            if (r.life <= 0.f || r.r > 150.f) { r.alive = false; continue; }
            const uint32_t col = Canvas::lerpColor (bg, dim, r.life);
            for (int a = 188; a < 352; a += 16) s->drawArc (CX, CY, (int) r.r, a, a + 8, col);
        }
    }

    // clouds drift slowly across the sky, behind the forest and the dome (parallax: the higher, the smaller and slower)
    cloud_frame++;
    {
        struct Cl { float x0, speed, sc; int base, kind; };
        static const Cl cl[5] = {{ 20.f, 0.10f, 1.00f, 88, 0}, {210.f, 0.07f, 0.75f, 72, 1}, {120.f, 0.05f, 0.60f, 62, 2}, {280.f, 0.12f, 1.15f, 100, 1}, {60.f, 0.04f, 0.50f, 18, 0}};
        const uint32_t cloudCol = Canvas::lerpColor(bg, dim, 0.65f);
        for (const Cl & k : cl) {
            const float span = (float)W + 90.f * k.sc;
            float x = std::fmod(k.x0 + k.speed * (float)cloud_frame, span) - 45.f * k.sc;
            cloud(s, x, k.base, k.sc, k.kind, cloudCol, bg);
        }
    }

    // a B-52 or a Tu-95 crosses the sky above the clouds now and then, in either direction (frame counted like the clouds)
    {
        if (!plane_alive) {
            if (--plane_cd <= 0) {
                const uint32_t h = hsh(++plane_seed * 977u + (uint32_t)cloud_frame);
                plane_type = (int)((h >> 16) & 1); plane_dir = ((h >> 17) & 1) ? 1 : -1;       // the high bits: the low ones barely change from one spawn to the next
                plane_y = 8.f + (float)((h >> 18) % 36);                                       // any altitude 8..43; higher = smaller and slower
                plane_sc = 0.7f + 0.3f * (plane_y - 8.f) / 35.f;
                plane_speed = (0.5f + (float)((h >> 21) % 35) / 100.f) * plane_sc;
                plane_x = plane_dir > 0 ? -36.f : (float)W + 36.f; plane_alive = true;
            }
        } else {
            plane_x += plane_dir * plane_speed;
            if (plane_x < -40.f || plane_x > (float)W + 40.f) { plane_alive = false; plane_cd = 500 + (int)((hsh(plane_seed * 31u + 7u) >> 12) % 900u); }
            else warplane(s, (int)plane_x, (int)plane_y, plane_dir, plane_type, cloud_frame, plane_sc, ink, dim, bg);
        }
    }

    // forest in the background: two rows, the farther one first, mixed spruces and leafy trees; building and dome stand in front of it
    for (int row = 0; row < 2; row++) {
        for (int i = 0; i < 34; i++) {
            if ((i & 1) != row) continue;
            const uint32_t h = hsh(i * 7 + 3);
            const int x = -6 + i * 10 + (int)(h % 6), base = HOR - (row == 0 ? 9 : 1);
            const bool fir = ((h >> 3) % 5) < 3;
            const int ht = (fir ? 40 : 30) + (int)((h >> 7) % 22) + (row == 0 ? 6 : 0);
            if (fir) spruce(s, x, base, ht, dim, bg, 0.f); else leafy(s, x, base, ht, i, dim, bg, 0.f);   // the trees stand still
        }
    }


    if (naro)
    {
    // blank the dome area (hides the forest behind it)
    s->fillCircle(CX, CY, R - 1, bg);

    // ground line with hatching
    s->fillRect(0, HOR + 1, W, 9, bg);
    s->drawFastHLine(0, HOR, W, ink);
    for (int x = -8; x < W; x += 5) s->drawLine(x + 7, HOR + 1, x, HOR + 8, dim);

    // the building: front face, roof in perspective, a row of openings, a lower annex on each side
    {
        const int16_t rx[4] = {(int16_t)(CX - 62), (int16_t)(CX - 52), (int16_t)(CX + 52), (int16_t)(CX + 62)}, ry[4] = {(int16_t)RF, (int16_t)RB, (int16_t)RB, (int16_t)RF};
        s->fillPolygon(rx, ry, 4, bg);
        s->drawLine(rx[0], ry[0], rx[1], ry[1], ink); s->drawLine(rx[2], ry[2], rx[3], ry[3], ink);
        {   // the back edge of the roof, hidden where the dome stands in front of it
            const int hw = (int)sqrtf((float)(R * R - (RB - CY) * (RB - CY)));
            s->drawLine(rx[1], RB, CX - hw, RB, ink); s->drawLine(CX + hw, RB, rx[2], RB, ink);
        }
        s->fillRect(CX - 62, RF, 125, HOR - RF, bg);
        s->drawRect(CX - 62, RF, 125, HOR - RF + 1, ink);                           // front face
        s->drawFastHLine(CX - 62, RF + 5, 125, dim);                                // parapet
        for (int i = 0; i < 6; i++) s->drawRect(CX - 52 + i * 18, RF + 10, 7, 11, ink);   // openings
        s->drawRect(DOORX, HOR - 13, 7, 14, ink); s->drawPixel(DOORX + 5, HOR - 6, dim);         // the door, between the 3rd and 4th opening
        if (door_open > 0) { s->fillRect(DOORX + 1, HOR - 12, 5, 12, dim); door_open--; }          // open while a soldier goes in
        {   // left annex with its roof
            const int16_t ax[4] = {(int16_t)(CX - 96), (int16_t)(CX - 90), (int16_t)(CX - 62), (int16_t)(CX - 62)}, ay[4] = {(int16_t)(HOR - 18), (int16_t)(HOR - 22), (int16_t)(HOR - 22), (int16_t)(HOR - 18)};
            s->fillPolygon(ax, ay, 4, bg);
            s->drawLine(ax[0], ay[0], ax[1], ay[1], ink); s->drawLine(ax[1], ay[1], ax[2], ay[2], ink);
            s->fillRect(CX - 96, HOR - 18, 35, 19, bg);
            s->drawRect(CX - 96, HOR - 18, 35, 19, ink);
            s->drawRect(CX - 90, HOR - 12, 6, 8, ink);
        }
        {   // right annex
            const int16_t ax[4] = {(int16_t)(CX + 62), (int16_t)(CX + 62), (int16_t)(CX + 80), (int16_t)(CX + 84)}, ay[4] = {(int16_t)(HOR - 12), (int16_t)(HOR - 15), (int16_t)(HOR - 15), (int16_t)(HOR - 12)};
            s->fillPolygon(ax, ay, 4, bg);
            s->drawLine(ax[1], ay[1], ax[2], ay[2], ink); s->drawLine(ax[2], ay[2], ax[3], ay[3], ink);
            s->fillRect(CX + 62, HOR - 12, 22, 13, bg);
            s->drawRect(CX + 62, HOR - 12, 22, 13, ink);
        }
    }

    // flange ring the dome stands on: an ellipse on the roof; its front arc is where the dome meets it
    auto ellY = [&](int x) { float d = (float)(x - CX) / (float)ERX; return d * d >= 1.f ? (float)EY : (float)EY + ERY * sqrtf(1.f - d * d); };

    // meridians and latitudes of the dome, visible half only, clipped by the flange
    const float tilt = 0.30f, ct = cosf(tilt), st = sinf(tilt);
    auto plot = [&](float lon, float lat, bool & vis, int & px, int & py) {
        float x = cosf(lat) * sinf(lon), z = cosf(lat) * cosf(lon), y = sinf(lat);
        float y2 = y * ct - z * st, z2 = y * st + z * ct;
        vis = z2 > 0.05f; px = CX + (int)(x * (R - 1)); py = CY - (int)(y2 * (R - 1));
        if ((float)py > ellY(px)) vis = false;
    };
    for (int m = 0; m < 6; m++) {
        float lon0 = spin + m * (float)M_PI / 6.f;
        for (int side = 0; side < 2; side++) {
            int lpx = 0, lpy = 0; bool lv = false;
            for (int k = 0; k <= 24; k++) {
                float lat = -(float)M_PI / 2.f + k * (float)M_PI / 24.f;
                bool v; int px, py;
                plot(lon0 + side * (float)M_PI, lat, v, px, py);
                if (k && v && lv) s->drawLine(lpx, lpy, px, py, dim);
                lpx = px; lpy = py; lv = v;
            }
        }
    }
    for (int a = -2; a <= 2; a++) {
        if (a == 0) continue;
        float lat = a * 0.40f;
        int lpx = 0, lpy = 0; bool lv = false;
        for (int k = 0; k <= 36; k++) {
            float lon = -(float)M_PI + k * (float)M_PI / 18.f;
            bool v; int px, py;
            plot(lon, lat, v, px, py);
            if (k && v && lv) s->drawLine(lpx, lpy, px, py, dim);
            lpx = px; lpy = py; lv = v;
        }
    }
    {   // dome outline above the flange plane, then the flange: front arc of the contact ellipse and the ring's side below it
        const float th = asinf((float)CUT / (float)R) * 57.29578f;
        s->drawArc(CX, CY, R, (int)(180.f - th), 360, ink);
        s->drawArc(CX, CY, R, 0, (int)th, ink);
        int lx = 0, ly = 0, lx2 = 0, ly2 = 0;
        for (int k = 0; k <= 24; k++) {
            const float a = k * (float)M_PI / 24.f;
            const int x = CX + (int)(ERX * cosf(a)), y = EY + (int)(ERY * sinf(a)), x2 = CX + (int)((ERX + 3) * cosf(a)), y2 = EY + 2 + (int)((ERY + 1) * sinf(a));
            if (k) { s->drawLine(lx, ly, x, y, ink); s->drawLine(lx2, ly2, x2, y2, ink); }
            lx = x; ly = y; lx2 = x2; ly2 = y2;
        }
        s->drawLine(CX - ERX - 3, EY, CX - ERX - 3, EY + 2, ink);
        s->drawLine(CX + ERX + 3, EY, CX + ERX + 3, EY + 2, ink);
    }

    // barbed-wire fence on posts, both sides of the building
    const int fx[6] = {14, 34, 54, 266, 286, 306};
    for (int i = 0; i < 6; i++) {
        s->drawFastVLine(fx[i], HOR - 20, 20, ink);
        s->drawLine(fx[i], HOR - 20, fx[i] + 6, HOR - 26, ink);
        s->drawLine(fx[i], HOR - 20, fx[i] - 6, HOR - 26, ink);
    }
    for (int i = 0; i < 5; i++) {
        if (i == 2) continue;                                     // the gap where the building stands
        for (int k = 0; k < 2; k++) {
            int y = HOR - 17 + k * 9;
            s->drawQuadBezier(fx[i], y, (fx[i] + fx[i + 1]) / 2, y + 4, fx[i + 1], y, dim);
        }
    }

    // now and then a military UAZ drives up to the door, three soldiers get out and walk into the building, the UAZ drives on (frame counted)
    {
        const int y0 = HOR + 7;                                              // the wheels stand a little in front of the building
        const int stopL = DOORX - 24, stopR = DOORX + 7 + 24;                // where it stops when it comes from the left / the right
        if (uaz_phase == 0) {
            if (--uaz_cd <= 0) {
                const uint32_t h = hsh(++uaz_seed * 1237u + (uint32_t)cloud_frame) >> 14;
                uaz_dir = (h & 1) ? 1 : -1; uaz_x = uaz_dir > 0 ? -20.f : (float)W + 20.f; uaz_v = 1.3f; uaz_phase = 1; uaz_t = 0; uaz_in = 0; uaz_out = 0;
                for (auto & q : sol) q.alive = false;
            }
        } else {
            const float stopX = uaz_dir > 0 ? (float)stopL : (float)stopR;
            if (uaz_phase == 1) {                                             // arriving: brakes over the last 40 px
                const float dist = (stopX - uaz_x) * uaz_dir;
                uaz_v = std::min(1.3f, 0.15f + dist * 0.03f);
                uaz_x += uaz_dir * uaz_v;
                if (dist <= 0.5f) { uaz_x = stopX; uaz_phase = 2; uaz_t = 0; }
            } else if (uaz_phase == 2) {                                      // unloading: one soldier every 16 frames after a short pause
                uaz_t++;
                if (uaz_out < 3 && uaz_t >= 20 + uaz_out * 16) { sol[uaz_out].alive = true; sol[uaz_out].x = uaz_x + uaz_dir * 0.f; sol[uaz_out].t = 0; uaz_out++; }
                if (uaz_in == 3) { uaz_phase = 3; uaz_t = 0; uaz_v = 0.f; }
            } else {                                                          // leaves the way it was going
                uaz_t++;
                if (uaz_t > 30) { uaz_v = std::min(1.3f, uaz_v + 0.04f); uaz_x += uaz_dir * uaz_v; }
                if (uaz_x < -30.f || uaz_x > (float)W + 30.f) { uaz_phase = 0; uaz_cd = 1800 + (int)((hsh(uaz_seed * 53u + 5u) >> 12) % 1800u); }
            }
            // soldiers walk from the UAZ to the door and go in
            for (auto & q : sol) {
                if (!q.alive) continue;
                const float doorC = (float)DOORX + 3.f;
                const int wd = q.x < doorC ? 1 : -1;
                q.x += wd * 0.5f; q.t++;
                if (std::fabs(q.x - doorC) < 1.2f) { q.alive = false; uaz_in++; door_open = 16; continue; }
                soldier(s, (int)q.x, HOR + 4, wd, q.t / 4, ink, dim, bg);
            }
            if (uaz_phase != 0) uaz(s, (int)uaz_x, y0, uaz_dir, cloud_frame, ink, dim, bg);
        }
    }

    }
    else
        drawSphereDubna (HOR);
}

// Dubna: no base, the ball just lies in the forest, sunk into the moss. Same drawing language as the base scene.
void VerbEditor::drawSphereDubna (int HOR)
{
    Canvas* s = &cv;
    auto C = [] (int r, int g, int b) { return Canvas::rgb (r, g, b); };
    const uint32_t bg = C(10, 28, 58), ink = C(196, 224, 247), dim = C(84, 124, 168);
    const int W = kW, R = 52, CX = 168, CUT = R - 16, CY = HOR - CUT;
    const float spin = 0.26f;
    s->fillCircle (CX, CY, R - 1, bg);
    s->fillRect (0, HOR + 1, W, 9, bg);
    s->drawFastHLine (0, HOR, W, ink);
    for (int x = -8; x < W; x += 5) s->drawLine (x + 7, HOR + 1, x, HOR + 8, dim);

    const float tilt = 0.30f, ct = std::cos (tilt), st = std::sin (tilt);
    auto plot = [&] (float lon, float lat, bool& vis, int& px, int& py)
    {
        float x = std::cos (lat) * std::sin (lon), z = std::cos (lat) * std::cos (lon), y = std::sin (lat);
        float y2 = y * ct - z * st, z2 = y * st + z * ct;
        vis = z2 > 0.05f; px = CX + (int) (x * (R - 1)); py = CY - (int) (y2 * (R - 1));
        if (py > HOR) vis = false;
    };
    for (int m = 0; m < 6; m++)
    {
        float lon0 = spin + m * (float) M_PI / 6.f;
        for (int side = 0; side < 2; side++)
        {
            int lpx = 0, lpy = 0; bool lv = false;
            for (int k = 0; k <= 24; k++)
            {
                float lat = -(float) M_PI / 2.f + k * (float) M_PI / 24.f;
                bool v; int px, py; plot (lon0 + side * (float) M_PI, lat, v, px, py);
                if (k && v && lv) s->drawLine (lpx, lpy, px, py, dim);
                lpx = px; lpy = py; lv = v;
            }
        }
    }
    for (int a = -2; a <= 2; a++)
    {
        if (a == 0) continue;
        float lat = a * 0.40f; int lpx = 0, lpy = 0; bool lv = false;
        for (int k = 0; k <= 36; k++)
        {
            float lon = -(float) M_PI + k * (float) M_PI / 18.f;
            bool v; int px, py; plot (lon, lat, v, px, py);
            if (k && v && lv) s->drawLine (lpx, lpy, px, py, dim);
            lpx = px; lpy = py; lv = v;
        }
    }
    const float th = std::asin ((float) CUT / (float) R) * 57.29578f;
    s->drawArc (CX, CY, R, (int) (180.f - th), 360, ink);
    s->drawArc (CX, CY, R, 0, (int) th, ink);
    // moss / grass tufts where the ball sinks into the ground
    for (int x = CX - R - 6; x <= CX + R + 6; x += 7)
    {
        const int h = 3 + (int) (hsh ((uint32_t) x * 5u) % 5u);
        s->drawLine (x, HOR, x - 2, HOR - h, ink); s->drawLine (x, HOR, x + 1, HOR - h - 1, ink);
    }
    // a few trees in front, overlapping the ball's edges: it lies IN the forest
    spruce (s, CX - R + 4, HOR + 3, 46, ink, bg, 0.f);
    spruce (s, CX + R - 6, HOR + 4, 54, ink, bg, 0.f);
    leafy (s, CX + R + 22, HOR + 3, 40, 7, ink, bg, 0.f);
    spruce (s, CX - R - 26, HOR + 3, 50, ink, bg, 0.f);
}
