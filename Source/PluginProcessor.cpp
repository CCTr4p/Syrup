#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout SyrupProcessor::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& m : syrup::modules()) {
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { juce::String(m.id) + "_on", 1 }, juce::String(m.name) + " On", m.defOn));
        for (auto& k : m.knobs)
            layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { juce::String(m.id) + "_" + k.key, 1 },
                       juce::String(m.name) + " " + k.label, juce::NormalisableRange<float>(k.mn, k.mx), k.def));
    }
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "tune_key", 1 },   "Tune Key",   syrup::keyNames(),   0));
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "tune_scale", 1 }, "Tune Scale", syrup::scaleNames(), 2));
    return layout;
}

SyrupProcessor::SyrupProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SYRUP", createLayout()) {}

void SyrupProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    chain.prepare(sampleRate);
    scratch.assign((size_t) std::max(samplesPerBlock, 1), 0.f);
    setLatencySamples(chain.latency());
}

bool SyrupProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono()) return false;
    return !(in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono());
}

void SyrupProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), nCh = buffer.getNumChannels(), nIn = getTotalNumInputChannels();
    if (nCh < 1 || n < 1) return;

    auto v = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    syrup::ChainParams p;
    p.tuneOn = v("tune_on") > .5f; p.key = (int) v("tune_key"); p.scale = (int) v("tune_scale"); p.tuneSpeed = v("tune_speed"); p.tuneAmt = v("tune_amt");
    p.gateOn = v("gate_on") > .5f; p.gateThr = v("gate_thr");
    p.eqOn = v("eq_on") > .5f; p.eqLow = v("eq_low"); p.eqMid = v("eq_mid"); p.eqAir = v("eq_air");
    p.compOn = v("comp_on") > .5f; p.compAmt = v("comp_amt");
    p.dsOn = v("deess_on") > .5f; p.dsAmt = v("deess_amt"); p.dsFreq = v("deess_freq");
    p.drvOn = v("drive_on") > .5f; p.drv = v("drive_drv"); p.drvMix = v("drive_mix");
    p.dblOn = v("double_on") > .5f; p.dblMix = v("double_mix"); p.dblW = v("double_w");
    p.choOn = v("chorus_on") > .5f; p.choRate = v("chorus_rate"); p.choDep = v("chorus_dep"); p.choMix = v("chorus_mix");
    p.dlyOn = v("delay_on") > .5f; p.dlyMix = v("delay_mix"); p.dlyFb = v("delay_fb"); p.bpm = v("delay_bpm");
    p.verbOn = v("verb_on") > .5f; p.verbMix = v("verb_mix"); p.verbSize = v("verb_size");
    p.hazeOn = v("haze_on") > .5f; p.hazeMix = v("haze_mix"); p.hazeDark = v("haze_dark");
    p.limOn = v("limit_on") > .5f; p.limGain = v("limit_gain"); p.limCeil = v("limit_ceil");
    if (auto* ph = getPlayHead())                                   // tempo-sync the delay when the host gives a BPM
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) p.bpm = juce::jlimit(40.f, 300.f, (float) *bpm);

    float* L = buffer.getWritePointer(0); float* R = nullptr;
    if (nCh >= 2) { R = buffer.getWritePointer(1); if (nIn < 2) std::copy(L, L + n, R); }
    else { if ((int) scratch.size() < n) scratch.resize((size_t) n); std::copy(L, L + n, scratch.begin()); R = scratch.data(); }

    chain.process(L, R, n, p);
    if (nCh < 2) for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
    outLevel.store(chain.level);
}

juce::AudioProcessorEditor* SyrupProcessor::createEditor() { return new SyrupEditor(*this); }

void SyrupProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, destData);
}
void SyrupProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SyrupProcessor(); }
