#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
static juce::String dbs (float v, int) { return juce::String (v, 1) + " dB"; }

APVTS::ParameterLayout LaMusicaEsDeRuzVocalProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto toggle = [&] (const char* id, const char* name, bool def)
    { p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };
    auto amount = [&] (const char* id, const char* name, float def)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    };
    auto db = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (lo, hi, 0.1f), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbs)));
    };
    auto plain = [&] (const char* id, const char* name, juce::NormalisableRange<float> r, float def, const char* unit)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    toggle ("cla_on", "Push activado", true);        amount ("cla_amt", "Push cantidad", 1.0f);
    amount ("clean", "Corte de medios (CLEAN)", 0.0f);
    amount ("ott", "Cuerpo y brillo", 1.0f);
    toggle ("vc_on", "Compresor 4:1 activado", true); amount ("vc_amt", "Compresor 4:1 cantidad", 1.0f);
    toggle ("space_on", "Espacio activado", true);
    db ("space_mix", "Espacio mezcla", -30.0f, 0.0f, -11.5f);
    plain ("space_decay", "Espacio decaimiento", juce::NormalisableRange<float> (1.0f, 30.0f, 0.1f, 0.6f), 14.0f, " s");
    plain ("space_delay", "Espacio eco", juce::NormalisableRange<float> (80.0f, 800.0f, 1.0f), 300.0f, " ms");
    amount ("space_fb", "Espacio repeticiones", 0.45f);
    amount ("space_shimmer", "Espacio shimmer", 0.25f);
    toggle ("c6_on", "Control de graves", true);
    toggle ("hpf_on", "Pasa-altos activado", true);
    plain ("hpf_hz", "Pasa-altos", juce::NormalisableRange<float> (20.0f, 300.0f, 1.0f, 0.5f), 75.0f, " Hz");
    toggle ("lpf_on", "Pasa-bajos activado", true);
    plain ("lpf_hz", "Pasa-bajos", juce::NormalisableRange<float> (5000.0f, 20000.0f, 10.0f, 0.5f), 15170.0f, " Hz");
    toggle ("mb_on", "Multibanda activada", true);  amount ("mb_amt", "Multibanda cantidad", 1.0f);
    db ("bass", "Refuerzo de graves", -6.0f, 6.0f, 2.4f);
    db ("out", "Salida", -24.0f, 12.0f, 0.0f);
    db ("ceiling", "Techo", -12.0f, 0.0f, 0.0f);
    toggle ("limiter_on", "Limitador activado", true);

    return { p.begin(), p.end() };
}

LaMusicaEsDeRuzVocalProcessor::LaMusicaEsDeRuzVocalProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Entrada", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Salida",  juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ESTADO", createLayout())
{
}

const juce::StringArray& LaMusicaEsDeRuzVocalProcessor::programNames()
{
    static const juce::StringArray n { "Mi cadena", "Mi cadena (salida -1.6 dB)", "Sin espacio", "Medios cortados (CLEAN)", "Solo limpieza" };
    return n;
}
int LaMusicaEsDeRuzVocalProcessor::getNumPrograms() { return programNames().size(); }
const juce::String LaMusicaEsDeRuzVocalProcessor::getProgramName (int i) { return programNames()[juce::jlimit (0, programNames().size() - 1, i)]; }

void LaMusicaEsDeRuzVocalProcessor::setParam (const char* id, float v)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}
float LaMusicaEsDeRuzVocalProcessor::get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

void LaMusicaEsDeRuzVocalProcessor::setCurrentProgram (int index)
{
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, index);
    // Base: tu cadena completa con salida a 0 dB
    setParam ("cla_on", 1); setParam ("cla_amt", 1); setParam ("clean", 0); setParam ("ott", 1);
    setParam ("vc_on", 1); setParam ("vc_amt", 1); setParam ("space_on", 1); setParam ("space_mix", -11.5f);
    setParam ("space_decay", 14); setParam ("space_delay", 300); setParam ("space_fb", 0.45f); setParam ("space_shimmer", 0.25f);
    setParam ("c6_on", 1); setParam ("hpf_on", 1); setParam ("hpf_hz", 75); setParam ("lpf_on", 1); setParam ("lpf_hz", 15170);
    setParam ("mb_on", 1); setParam ("mb_amt", 1); setParam ("bass", 2.4f); setParam ("out", 0); setParam ("ceiling", 0); setParam ("limiter_on", 1);
    switch (currentProgram)
    {
        case 1: setParam ("out", -1.6f); setParam ("ceiling", -2.5f); break;      // nivel final igual al de tu cadena
        case 2: setParam ("space_on", 0); break;
        case 3: setParam ("clean", 1.0f); break;
        case 4: setParam ("cla_on", 0); setParam ("ott", 0); setParam ("vc_on", 0); setParam ("space_on", 0);
                setParam ("c6_on", 0); setParam ("mb_on", 0); setParam ("bass", 0); break;
        default: break;
    }
}

void LaMusicaEsDeRuzVocalProcessor::prepareToPlay (double sampleRate, int)
{
    chain.prepare (sampleRate);
    setLatencySamples (chain.getLatencySamples());
}

bool LaMusicaEsDeRuzVocalProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainInputChannelSet() == juce::AudioChannelSet::mono();
}

double LaMusicaEsDeRuzVocalProcessor::getTailLengthSeconds() const
{
    return get ("space_on") > 0.5f ? (double) get ("space_decay") : 0.0;
}

vc::Params LaMusicaEsDeRuzVocalProcessor::readParams() const
{
    vc::Params p;
    p.claOn = get ("cla_on") > 0.5f;  p.claAmount = get ("cla_amt");
    p.cleanAmount = get ("clean");    p.ottAmount = get ("ott");
    p.vcOn = get ("vc_on") > 0.5f;    p.vcAmount = get ("vc_amt");
    p.spaceOn = get ("space_on") > 0.5f; p.spaceMixDb = get ("space_mix"); p.spaceDecay = get ("space_decay");
    p.delayMs = get ("space_delay");  p.feedback = juce::jmin (0.85f, get ("space_fb")); p.shimmer = get ("space_shimmer");
    p.c6On = get ("c6_on") > 0.5f;
    p.hpfOn = get ("hpf_on") > 0.5f;  p.hpfHz = get ("hpf_hz");
    p.lpfOn = get ("lpf_on") > 0.5f;  p.lpfHz = get ("lpf_hz");
    p.mbOn = get ("mb_on") > 0.5f;    p.mbAmount = get ("mb_amt");
    p.bassPunchDb = get ("bass");
    p.outDb = get ("out");            p.ceilingDb = get ("ceiling"); p.limiterOn = get ("limiter_on") > 0.5f;
    return p;
}

void LaMusicaEsDeRuzVocalProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    for (int ch = numIn; ch < getTotalNumOutputChannels(); ++ch)
    {
        if (ch == 1 && numIn == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);   // mono -> estereo
        else buffer.clear (ch, 0, n);
    }
    if (buffer.getNumChannels() < 2) return;

    chain.setParams (readParams());
    chain.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n);

    double acc = 0.0;
    const float* l = buffer.getReadPointer (0); const float* r = buffer.getReadPointer (1);
    for (int i = 0; i < n; ++i) acc += (double) l[i] * l[i] + (double) r[i] * r[i];
    const float rms = n > 0 ? (float) std::sqrt (acc / (2.0 * n)) : 0.0f;
    vuDb.store (juce::Decibels::gainToDecibels (rms, -90.0f));
}

juce::AudioProcessorEditor* LaMusicaEsDeRuzVocalProcessor::createEditor() { return new LaMusicaEsDeRuzVocalEditor (*this); }

void LaMusicaEsDeRuzVocalProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("programa", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}
void LaMusicaEsDeRuzVocalProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("programa", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LaMusicaEsDeRuzVocalProcessor(); }
