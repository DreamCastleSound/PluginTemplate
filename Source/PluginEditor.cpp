#include "JucePluginShell.h"
#include "PluginEditor.h"

//==============================================================================
PluginEditor::PluginEditor (JuceShell& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    juce::ignoreUnused (processorRef);
    addAndMakeVisible(testPanel);

    materialSelector.addItemList({
        "1. Brushed Metal + Dual Spotlights",
        "2. Glass Horizon + Dot Grid",
        "3. Recessed Well + Vignette",
        "4. Dented Gear Shape (8 Flutes)"
    }, 1);

    materialSelector.onChange = [this] {
        applyTestMaterial(materialSelector.getSelectedId() - 1);
    };
    addAndMakeVisible(materialSelector);
    materialSelector.setSelectedId(1, juce::sendNotificationSync);

    setResizable(true, true);
    setResizeLimits(360, 280, 1200, 900);
    setSize(480, 420);
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
   
}

PluginEditor::~PluginEditor()
{
}

void PluginEditor::applyTestMaterial(int presetIndex)
{
    
    dcs::ui::LayerStyle s;

    if (presetIndex == 0) // Brushed Metal + Dual Spotlights
    {
        s.gradient      = dcs::ui::GradientMode::LinearDiagonal;
        s.colorTop      = juce::Colour(0xff3a424e);
        s.colorBottom   = juce::Colour(0xff1e232a);
        s.texture       = dcs::ui::TextureMode::BrushedMetal;
        s.textureAmount = 0.08f;
        s.light1        = { true, 0.20f, 0.15f, 0.65f, 0.22f, juce::Colour(0xffffffff) };
        s.light2        = { true, 0.85f, 0.85f, 0.55f, 0.28f, juce::Colour(0xff4ea8de) };
    }
    else if (presetIndex == 1) // Glass Horizon + Dot Grid
    {
        s.gradient      = dcs::ui::GradientMode::GlassHorizon;
        s.colorTop      = juce::Colour(0xff385273);
        s.colorBottom   = juce::Colour(0xff1e2d40);
        s.bevelTop      = juce::Colour(0x14ffffff);
        s.texture       = dcs::ui::TextureMode::DotGrid;
        s.textureAmount = 0.10f;
        s.mask.cornerRadius  = 12.0f;
    }
    else if (presetIndex == 2) // Recessed Well + Vignette
    {
        s.gradient         = dcs::ui::GradientMode::Radial;
        s.colorTop         = juce::Colour(0xff232730);
        s.colorBottom      = juce::Colour(0xff121419);
        s.dropShadowBlur   = 0.0f;
        s.innerShadowDepth = 4.0f;
        s.vignetteAmount   = 0.45f;
        s.texture          = dcs::ui::TextureMode::FineNoise;
        s.textureAmount    = 0.07f;
    }
    else if (presetIndex == 3) // Dented Gear Shape (8 Flutes)
    {
        s.mask          = { dcs::ui::ShapeType::GearDented, 0.92f, 0.0f, 8, -0.05f, 0.10f };
        s.gradient      = dcs::ui::GradientMode::ConicChrome;
        s.colorTop      = juce::Colour(0xffcbd5e1);
        s.colorBottom   = juce::Colour(0xff475569);
        s.borderColor   = juce::Colour(0xff94a3b8);
    }

    testPanel.setStyle(s);
}
    

//==============================================================================
void PluginEditor::paint (juce::Graphics& g)
{
   g.fillAll(juce::Colour(0xff14161a));

}

void PluginEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    auto area = getLocalBounds().reduced(20);
    materialSelector.setBounds(area.removeFromTop(30));
    area.removeFromTop(16);
    testPanel.setBounds(area);
}
