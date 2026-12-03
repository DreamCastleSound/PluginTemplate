#include "JucePluginShell.h"
#include "PluginEditor.h"

// this is here to make the initializer in the Pluginshell constructor more readable. 
JuceShell::BusesProperties JuceShell::createBusesProperties()
{
    BusesProperties buses;
#if !JucePlugin_IsMidiEffect
    #if !JucePlugin_IsSynth
    buses = buses.withInput("Input", juce::AudioChannelSet::stereo(), true);
    #endif
    buses = buses.withOutput("Output", juce::AudioChannelSet::stereo(), true);
#endif
    return buses;
}

//==============================================================================
JuceShell::JuceShell()
    : AudioProcessor(createBusesProperties())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& info = kParamInfo[i];
        juce::ParameterID paramId{juce::String(info.id.data(), info.id.size()), 1};
        juce::String paramName(info.name.data(), info.name.size());
        juce::String paramUnit(info.unit.data(), info.unit.size());

        if (info.type == ParamType::Toggle)
        {
            juceParams[i] =
                new juce::AudioParameterBool(paramId, paramName, info.defaultVal >= 0.5f);
        }
        else if (info.type == ParamType::Stepped || info.type == ParamType::Choice)
        {
            juceParams[i] = new juce::AudioParameterInt(
                paramId, paramName, static_cast<int>(info.minVal), static_cast<int>(info.maxVal),
                static_cast<int>(info.defaultVal));
        }
        else // ParamType::Continuous
        {
            juce::NormalisableRange<float> range(info.minVal, info.maxVal, 0.0f, info.skew);
            juceParams[i] = new juce::AudioParameterFloat(
                paramId, paramName, range, info.defaultVal,
                juce::AudioParameterFloatAttributes().withLabel(paramUnit));
        }

        addParameter(juceParams[i]);
    }
}

JuceShell::~JuceShell() {}

//==============================================================================
const juce::String JuceShell::getName() const
{
    return JucePlugin_Name;
}

bool JuceShell::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool JuceShell::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool JuceShell::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double JuceShell::getTailLengthSeconds() const
{
    return 0.0;
}

int JuceShell::getNumPrograms()
{
    return 1; // NB: some hosts don't cope very well if you tell them there are 0 programs,
              // so this should be at least 1, even if you're not really implementing programs.
}

int JuceShell::getCurrentProgram()
{
    return 0;
}

void JuceShell::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String JuceShell::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void JuceShell::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void JuceShell::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
    juce::ignoreUnused(samplesPerBlock);
    DspCore.prepare(sampleRate);
}

void JuceShell::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool JuceShell::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    const auto& outSet = layouts.getMainOutputChannelSet();
    if (outSet.isDisabled())
        return false;

#if JucePlugin_IsSynth
    const int inChannels = 0;
#else
    const auto& inSet = layouts.getMainInputChannelSet();
    if (inSet.isDisabled())
        return false;
    const int inChannels = inSet.size();
    if (inChannels == 0)
        return false;
#endif

    if (!PluginCore::isBusLayoutSupported(inChannels, outSet.size()))
        return false;

    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo() &&
        outSet.isDiscreteLayout())
    {
        return false;
    }

    return true;
#endif

    /*#if JucePlugin_IsMidiEffect
      juce::ignoreUnused (layouts);
      return true;
    #else
      // This is the place where you check if the layout is supported.
      // In this template code we only support mono or stereo.
      // Some plugin hosts, such as certain GarageBand versions, will only
      // load plugins that support stereo bus layouts.
      if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
       && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
          return false;

      // This checks if the input layout matches the output layout
     #if ! JucePlugin_IsSynth
      if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
          return false;
     #endif

      return DspCore.isChannelCountSupported(layouts.getMainOutputChannelSet());
    #endif*/
}

void JuceShell::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    // 1. JUCE's default channel-clearing safety net (keep this!)
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // 2. Sync latest DAW knob values into PluginCore
    for (int i = 0; i < kNumParams; ++i)
        DspCore.params[i] = juceParams[i]->convertFrom0to1(juceParams[i]->getValue());

    // 3. Hand the raw audio pointers straight to your pure C++ engine
    DspCore.processBlock(buffer.getArrayOfWritePointers(), buffer.getNumChannels(),
                         buffer.getNumSamples());
}

//==============================================================================
bool JuceShell::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* JuceShell::createEditor()
{
    return new PluginEditor(*this);
}

//==============================================================================
void JuceShell::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    for (int i = 0; i < kNumParams; ++i)
        stream.writeFloat(juceParams[i]->convertTo0to1(DspCore.params[i]));
}

void JuceShell::setStateInformation(const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    for (int i = 0; i < kNumParams; ++i)
    {
        if (!stream.isExhausted())
        {
            const float val = stream.readFloat();
            juceParams[i]->setValueNotifyingHost(juceParams[i]->convertTo0to1(val));
        }
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JuceShell();
}
