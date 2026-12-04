#pragma once

#include "JucePluginShell.h"
#include "VectorWidgets.h"

//==============================================================================
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (JuceShell&);
    ~PluginEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    JuceShell& processorRef;
    dcs::ui::DcsPanel testPanel;
    juce::ComboBox materialSelector;

    void applyTestMaterial(int presetIndex);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
