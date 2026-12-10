/*
 ==============================================================================
 
 TextElement.cpp
 Created: 2 Sep 2016 12:16:25pm
 Author:  Armando Montanez
 
 ==============================================================================
 */

#include "TextElement.h"
void TextElement::paint(Graphics& g)
{
    g.setColour(juce::Colour(0xffe6edf3));
    
    // was 12pt in a 30x12 box; now 13pt in a 52x18 box (see PluginEditor.cpp)
    g.setFont(Font(Font::getDefaultMonospacedFontName(), 13.0f, Font::plain));
    
    // keep the number short enough for the box: fewer decimals for bigger values
    const float a = fabsf(value);
    String s;
    if (a >= 1000.0f)      s = String::formatted("%.0f", value);
    else if (a >= 100.0f)  s = String::formatted("%.1f", value);
    else if (a >= 10.0f)   s = String::formatted("%.2f", value);
    else if (a >= 0.01f)   s = String::formatted("%.3f", value);
    else                   s = String::formatted("%.4f", value);
    
    g.drawText(s, getLocalBounds(), Justification::centred, false);
}
