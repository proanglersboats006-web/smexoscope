// CustomVU.cpp: implementation of the CCustomVU class.
//
//////////////////////////////////////////////////////////////////////

#include "WaveDisplay.h"
#include "math.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../JuceLibraryCode/JuceHeader.h"

//////////////////////////////////////////////////////////////////////
// Appearance: all colours and sizes of the display live here.
//////////////////////////////////////////////////////////////////////
namespace
{
    const juce::Colour kScreenBg      (0xff12171c);   // oscilloscope screen
    const juce::Colour kGridLine      (0x16ffffff);   // faint grid
    const juce::Colour kZeroLine      (0x44ffffff);   // zero level
    const juce::Colour kTriggerLine   (0xb0ffb347);   // trigger level
    const juce::Colour kWaveInterp    (0xff4fd1f0);   // waveform, zoomed in
    const juce::Colour kWaveDense     (0xffc8d0d8);   // waveform, dense
    const juce::Colour kCrosshair     (0x99ffffff);   // mouse crosshair
    const juce::Colour kBrandText     (0x30ffffff);   // faint credits text

    const juce::Colour kReadoutBg     (0xe8161c22);   // readout panel
    const juce::Colour kReadoutBorder (0x44ffffff);
    const juce::Colour kReadoutLabel  (0xff8fa3b3);   // "x ms", "y dB" ...
    const juce::Colour kReadoutValue  (0xfff2f6f9);   // numbers

    const float kReadoutFontSize = 15.0f;   // was 10.0f
    const int   kReadoutLineHeight = 22;    // was 10
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------
// CVuMeter
//------------------------------------------------------------------------
CWaveDisplay::CWaveDisplay(Rectangle<int>& size, CSmartelectronixDisplay* effect, juce::Image back, juce::Image heads, juce::Image readout, double sampleRate)
: size(size)
, effect(effect)
, back(back)
, heads(heads)
, readout(readout)
, sampleRate(sampleRate)
{
    // this is the magic that selects which smartelectronix head to display in the corner of the wave display.
    srand((unsigned)time(NULL));
    display = rand() % 4;
    
    // link this display to our data block so we can communicate and get data
    effect->linkDisplay(this);
    
    // set saved mouse position to something invalid so crosshairs don't appear by default.
    where.x = -1;
}

//------------------------------------------------------------------------
CWaveDisplay::~CWaveDisplay()
{
    
}

//inline because we'd like to avoid the switching overhead
void inline CWaveDisplay::drawAliasedLine(Graphics& g, int x1, int y1, int x2, int y2)
{
    if (y2 > y1)
        g.fillRect(x1, y1, 1, y2-y1);
    else if (y1 > y2)
        g.fillRect(x1, y2, 1, y1-y2);
    else
        g.setPixel(x1, y1);
}

// basic setter to change saved parameter values from UI elements.
void CWaveDisplay::setEffectParameter(int index, float value)
{
    effect->setParameter(index, value);
}

// handle mouse clicking waveform display
void CWaveDisplay::mouseDown(const MouseEvent &event)
{
    if (event.mods.isLeftButtonDown() && event.originalComponent == this)
        this->where = event.getPosition();
}

// handle mouse draging over waveform display
void CWaveDisplay::mouseDrag(const MouseEvent &event)
{
    if (event.mods.isLeftButtonDown() && event.originalComponent == this)
    {
        // set position
        this->where = event.getPosition();
        
        // update such that position is limited to plugin bounds
        if (event.getPosition().x < 0)
            this->where.setX(0);
        else if(event.getPosition().x > size.getWidth())
            this->where.setX(size.getWidth()-1);
        if(event.getPosition().y < 0)
            this->where.setY(0);
        else if (event.getPosition().y > size.getHeight())
            this->where.setY(size.getHeight()-1);
    }
}

// handle mouse release over waveform display
void CWaveDisplay::mouseUp(const MouseEvent &event)
{
    // crosshairs "stick" until you right click
    if (event.mods.isRightButtonDown() && event.originalComponent == this)
        this->where.x = -1;
}

// this is a quick little helper function needed for text readout.
inline float cf_lin2db(float lin)
{
    if (lin < 9e-51)
        return -1000.f; /* prevent invalid operation */
    return 20.f * log10f(lin);
}

//------------------------------------------------------------------------
void CWaveDisplay::paint(Graphics& g)
{
    ///////////////////////////////////////////////////////
    // these are all the draw calls for the wave display //
    ///////////////////////////////////////////////////////
    //  offset of the waveform display should be 38, 16  //
    
    const float w = (float)size.getWidth();
    const float h = (float)size.getHeight();
    
    // dark screen (the orange body bitmap stays visible around it as a bezel)
    g.setColour(kScreenBg);
    g.fillRoundedRectangle(0.0f, 0.0f, w, h, 10.0f);
    
    // faint grid: 10 columns, 8 rows (the middle row is the zero line, drawn below)
    g.setColour(kGridLine);
    for (int i = 1; i < 10; ++i)
        g.drawVerticalLine(juce::roundToInt(w * i / 10.0f), 0.0f, h);
    for (int i = 1; i < 8; ++i)
        if (i != 4)
            g.drawHorizontalLine(juce::roundToInt(h * i / 8.0f), 0.0f, w);
    
    // credits, formerly baked into the background bitmap
    g.setColour(kBrandText);
    g.setFont(Font(14.0f, Font::bold));
    g.drawText("BRAM AND SEAN @ SMARTELECTRONIX", Rectangle<int>(250, 244, 320, 20), Justification::centredRight, false);
    
    // draw a random face because why not
    g.drawImage(heads, 579, 224, 46, 45, 0, display*(heads.getHeight()/4), 46, 45);
    
    // just in case somebody was messing with opacity
    g.setOpacity(1.0f);
    
    // trig-line
    long triggerType = (long)(effect->getParameter(CSmartelectronixDisplay::kTriggerType) * CSmartelectronixDisplay::kNumTriggerTypes + 0.0001);
    
    if (triggerType == CSmartelectronixDisplay::kTriggerRising || triggerType == CSmartelectronixDisplay::kTriggerFalling) {
        long y = 1 + (long)((1.f - effect->getParameter(CSmartelectronixDisplay::kTriggerLevel)) * (size.getHeight() - 2));
        
        g.setColour(kTriggerLine);
        g.drawHorizontalLine((int)y, 0.0f, w - 1.0f);
    }
    
    // zero-line
    g.setColour(kZeroLine);
    g.drawLine(0.0f, h * 0.5f - 1.0f, w - 1.0f, h * 0.5f - 1.0f);
    
    
    const std::vector<Point<int>>& points = (effect->getParameter(CSmartelectronixDisplay::kSyncDraw) > 0.5f) ? effect->getCopy() : effect->getPeaks();
    double counterSpeedInverse = pow(10.f, effect->getParameter(CSmartelectronixDisplay::kTimeWindow) * 5.f - 1.5);
    // waveform
    if (counterSpeedInverse < 1.0) //draw interpolated lines!
    {
        g.setColour(kWaveInterp);
        
        double phase = counterSpeedInverse;
        double dphase = counterSpeedInverse;
        
        double prevxi = points[0].x;
        double prevyi = points[0].y;
        
        for (long i = 1; i < size.getWidth() - 1; i++) {
            long index = (long)phase;
            double alpha = phase - (double)index;
            
            double xi = i;
            double yi = (1.0 - alpha) * points[index * 2].y + alpha * points[(index + 1) * 2].y;
            
            // this line is renderd with AA, so it looks different (arguably better?) from the original s(M)exoscope.
            g.drawLine((float)prevxi, (float)prevyi, (float)xi, (float)yi, 1.5f);
            prevxi = xi;
            prevyi = yi;
            
            phase += dphase;
        }
    } else {
        g.setColour(kWaveDense);
        
        Point<int> p1, p2;
        for (unsigned int i=0; i<points.size()-1; i++)
        {
            p1 = points[i];
            p2 = points[i+1];
            // we use drawAliasedLine because if we draw lines with AA we get nasty semi-transparent
            // blocks instead of solid color when the waveform is dense.
            drawAliasedLine(g, p1.x, p1.y, p2.x, p2.y);
        }
    }
    
    // if we have a valid mouse location for displaying crosshairs and more info...
    if (where.x != -1) {
        
        g.setColour(kCrosshair);
        
        // draw crosshairs for mouse
        g.drawHorizontalLine(where.y, 0.0f, w - 1.0f);
        g.drawVerticalLine(where.x, 0.0f, h - 1.0f);
        
        // get x and y coordinates scaled for measurement purposes.
        float gain = powf(10.f, effect->getParameter(CSmartelectronixDisplay::kAmpWindow) * 6.f - 3.f);
        float y = (-2.f * ((float)where.y + 1.f) / (float)OSC_HEIGHT + 1.f) / gain;
        float x = (float)where.x * (float)counterSpeedInverse;
        
        // readout rows: label on the left, value on the right
        StringArray labels, values;
        labels.add("y");         values.add(String::formatted("%.5f", y));
        labels.add("y dB");      values.add(String::formatted("%.5f", cf_lin2db(fabsf(y))));
        labels.add("x samples"); values.add(String::formatted("%.2f", x));
        labels.add("x sec");     values.add(String::formatted("%.5f", x / sampleRate));
        labels.add("x ms");      values.add(String::formatted("%.5f", 1000.f * x / sampleRate));
        labels.add("x Hz");      values.add(x == 0 ? String("infinite") : String::formatted("%.3f", sampleRate / x));
        
        const Font font(Font::getDefaultMonospacedFontName(), kReadoutFontSize, Font::plain);
        
        // size the panel to the text; a minimum value width keeps it from jittering while numbers change
        int labelW = 0;
        int valueW = font.getStringWidth("-0000000.00000");
        for (int i = 0; i < labels.size(); ++i)
        {
            labelW = jmax(labelW, font.getStringWidth(labels[i]));
            valueW = jmax(valueW, font.getStringWidth(values[i]));
        }
        labelW += 2;
        valueW += 2;
        
        const int pad = 12, gap = 18, margin = 10, groupGap = 8;
        const int panelW = pad * 2 + labelW + gap + valueW;
        const int panelH = pad * 2 + kReadoutLineHeight * labels.size() + groupGap;
        
        // top-right corner; hop to the left corner if the cursor gets near it
        Rectangle<int> panel(size.getWidth() - panelW - margin, margin, panelW, panelH);
        if (panel.expanded(16).contains(where))
            panel.setX(margin);
        
        g.setColour(kReadoutBg);
        g.fillRoundedRectangle(panel.toFloat(), 8.0f);
        g.setColour(kReadoutBorder);
        g.drawRoundedRectangle(panel.toFloat().reduced(0.5f), 8.0f, 1.0f);
        
        g.setFont(font);
        for (int i = 0; i < labels.size(); ++i)
        {
            // small extra gap between the y rows and the x rows
            const int ry = panel.getY() + pad + i * kReadoutLineHeight + (i >= 2 ? groupGap : 0);
            
            g.setColour(kReadoutLabel);
            g.drawText(labels[i], panel.getX() + pad, ry, labelW, kReadoutLineHeight, Justification::centredLeft, false);
            
            g.setColour(kReadoutValue);
            g.drawText(values[i], panel.getRight() - pad - valueW, ry, valueW, kReadoutLineHeight, Justification::centredRight, false);
        }
    }
    
}
