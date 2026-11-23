#pragma once
#include <juce_graphics/juce_graphics.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

// Tiny software canvas with the drawing calls of the device's GFXcanvas16, so the picture can be ported 1:1.
struct Canvas
{
    int W, H;
    juce::Image img;
    Canvas (int w, int h) : W (w), H (h), img (juce::Image::ARGB, w, h, true) {}

    static uint32_t rgb (int r, int g, int b) { return 0xff000000u | (uint32_t) (r << 16) | (uint32_t) (g << 8) | (uint32_t) b; }
    static uint32_t lerpColor (uint32_t a, uint32_t b, float t)
    {
        t = std::max (0.f, std::min (1.f, t));
        auto ch = [&] (int sh) { return (uint32_t) std::lround (((a >> sh) & 255) * (1.f - t) + ((b >> sh) & 255) * t); };
        return 0xff000000u | (ch (16) << 16) | (ch (8) << 8) | ch (0);
    }

    juce::Image::BitmapData* bd = nullptr;
    void begin() { bd = new juce::Image::BitmapData (img, juce::Image::BitmapData::readWrite); }
    void end()   { delete bd; bd = nullptr; }

    void drawPixel (int x, int y, uint32_t c) { if ((unsigned) x < (unsigned) W && (unsigned) y < (unsigned) H) bd->setPixelColour (x, y, juce::Colour (c)); }
    void fillScreen (uint32_t c) { for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) bd->setPixelColour (x, y, juce::Colour (c)); }
    void drawFastHLine (int x, int y, int w, uint32_t c) { for (int i = 0; i < w; ++i) drawPixel (x + i, y, c); }
    void drawFastVLine (int x, int y, int h, uint32_t c) { for (int i = 0; i < h; ++i) drawPixel (x, y + i, c); }
    void fillRect (int x, int y, int w, int h, uint32_t c) { for (int j = 0; j < h; ++j) drawFastHLine (x, y + j, w, c); }
    void drawRect (int x, int y, int w, int h, uint32_t c)
    { drawFastHLine (x, y, w, c); drawFastHLine (x, y + h - 1, w, c); drawFastVLine (x, y, h, c); drawFastVLine (x + w - 1, y, h, c); }
    void drawLine (int x0, int y0, int x1, int y1, uint32_t c)
    {
        int dx = std::abs (x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -std::abs (y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
        for (;;) { drawPixel (x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
    }
    void drawCircle (int cx, int cy, int r, uint32_t c)
    {
        int x = r, y = 0, e = 1 - r;
        while (x >= y)
        {
            for (int s = 0; s < 8; ++s) { int a = (s & 1) ? y : x, b = (s & 1) ? x : y; drawPixel (cx + ((s & 2) ? -a : a), cy + ((s & 4) ? -b : b), c); }
            ++y; if (e < 0) e += 2 * y + 1; else { --x; e += 2 * (y - x) + 1; }
        }
    }
    void fillCircle (int cx, int cy, int r, uint32_t c)
    { for (int y = -r; y <= r; ++y) { int w = (int) std::sqrt ((float) (r * r - y * y) + 0.25f); drawFastHLine (cx - w, cy + y, 2 * w + 1, c); } }
    void drawArc (int cx, int cy, int r, int a0, int a1, uint32_t c)
    { for (float a = (float) a0; a <= (float) a1; a += 0.5f) { float rad = a * 0.0174533f; drawPixel (cx + (int) std::lround (std::cos (rad) * r), cy + (int) std::lround (std::sin (rad) * r), c); } }
    void drawPolyline (const int16_t* px, const int16_t* py, int n, uint32_t c) { for (int i = 1; i < n; ++i) drawLine (px[i - 1], py[i - 1], px[i], py[i], c); }
    void fillPolygon (const int16_t* px, const int16_t* py, int n, uint32_t c)
    {
        int y0 = 1 << 30, y1 = -(1 << 30);
        for (int i = 0; i < n; ++i) { y0 = std::min<int> (y0, py[i]); y1 = std::max<int> (y1, py[i]); }
        for (int y = y0; y <= y1; ++y)
        {
            float xs[40]; int k = 0;
            for (int i = 0; i < n && k < 38; ++i)
            {
                int j = (i + 1) % n; float ya = py[i], yb = py[j];
                if ((ya <= y && yb > y) || (yb <= y && ya > y)) xs[k++] = px[i] + (y - ya) * (px[j] - px[i]) / (yb - ya);
            }
            std::sort (xs, xs + k);
            for (int i = 0; i + 1 < k; i += 2) drawFastHLine ((int) std::lround (xs[i]), y, (int) std::lround (xs[i + 1]) - (int) std::lround (xs[i]) + 1, c);
        }
    }
    void drawQuadBezier (int x0, int y0, int cx, int cy, int x1, int y1, uint32_t c)
    {
        int px = x0, py = y0;
        for (int i = 1; i <= 16; ++i) { float t = i / 16.f, u = 1 - t; int x = (int) std::lround (u * u * x0 + 2 * u * t * cx + t * t * x1), y = (int) std::lround (u * u * y0 + 2 * u * t * cy + t * t * y1); drawLine (px, py, x, y, c); px = x; py = y; }
    }
};
