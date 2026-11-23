#include "PluginEditor.h"
using juce::Colour; using juce::Graphics; using juce::Rectangle;

static juce::Font serif (float h, int style = juce::Font::plain)
{ return juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), h, style)); }

VerbEditor::VerbEditor (VerbProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setSize (kPlateW, kPlateH);
    startTimerHz (30);
}

void VerbEditor::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 2; ++i)
        if (nameRect[i].contains (e.getPosition()))
            if (auto* prm = proc.apvts.getParameter ("ir")) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); prm->endChangeGesture(); }
}

void VerbEditor::timerCallback()
{
    const auto D = plateInfo (proc.currentIR());
    const float sig = proc.inLevel.load();
    if (ringCd > 0) ringCd--;
    if (sig > 0.04f && ringCd == 0)
        for (auto& r : rings) if (! r.alive) { r.alive = true; r.r = D.r + 6.f; r.life = 1.f; ringCd = 20; break; }
    for (auto& r : rings)
    {
        if (! r.alive) continue;
        r.r += 1.0f; r.life -= 1.f / 90.f;
        if (r.life <= 0.f || r.r > 200.f) r.alive = false;
    }
    repaint();
}

void VerbEditor::paint (Graphics& g)
{
    const int which = proc.currentIR();
    float ds = 1.f;
    if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) ds = (float) d->scale;
    if (which != plateIR || ds != plateScale || ! plate.isValid())
    {
        plate = juce::Image (juce::Image::ARGB, juce::roundToInt (kPlateW * ds), juce::roundToInt (kPlateH * ds), true);
        Graphics pg (plate);
        pg.addTransform (juce::AffineTransform::scale (ds));
        drawPlate (pg, which);
        plateIR = which; plateScale = ds;
    }
    g.drawImage (plate, 0, 0, kPlateW, kPlateH, 0, 0, plate.getWidth(), plate.getHeight());

    // sound rings out of the dome (input level), dashed, only above the ground line
    const auto D = plateInfo (which);
    g.saveState();
    g.reduceClipRegion (Rectangle<int> (22, 56, kPlateW - 44, (int) D.gy - 56));
    for (auto& r : rings)
    {
        if (! r.alive) continue;
        juce::Path c; c.addCentredArc (D.cx, D.cy, r.r, r.r, 0.f, 0.f, juce::MathConstants<float>::twoPi, true);
        juce::Path d; const float dl[] = { 6.f, 4.f }; juce::PathStrokeType (1.1f).createDashedStroke (d, c, dl, 2);
        g.setColour (Colour (0xff1d1b18).withAlpha (r.life * 0.7f)); g.fillPath (d);
    }
    g.restoreState();

    // selector, top left: both names, the chosen one underlined with a small red star
    const char* nm[2] = { "Дубна", "Наро-Фоминск" };
    float x = 16.f;
    g.setFont (serif (19.f, juce::Font::bold));
    for (int i = 0; i < 2; ++i)
    {
        const auto txt = juce::String::fromUTF8 (nm[i]);
        const int w = (int) juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), txt) + 6;
        nameRect[i] = { (int) x - 4, 8, w + 8, 28 };
        g.setColour (i == which ? Colour (0xff1d1b18) : Colour (0xff8f8878));
        g.drawText (txt, (int) x, 10, w, 22, juce::Justification::centredLeft);
        if (i == which)
        {
            g.fillRect (x, 32.f, (float) w, 1.4f);
            juce::Path star; star.addStar ({ x + (float) w + 10.f, 21.f }, 5, 3.6f, 7.f, -juce::MathConstants<float>::halfPi);
            g.setColour (Colour (0xffc8372d)); g.fillPath (star);
        }
        x += (float) w + 34.f;
    }
}
