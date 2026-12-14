#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    inline float polyBlep (float t, float dt)
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    inline float midiToHz (int note)
    {
        return 440.0f * std::exp2 (((float) note - 69.0f) / 12.0f);
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout TriMoogProcessor::createLayout()
{
    using PID = juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addF = [&] (const juce::String& id, const juce::String& name,
                     float lo, float hi, float def, float skew = 1.0f)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            PID (id, 1), name, juce::NormalisableRange<float> (lo, hi, 0.0f, skew), def));
    };
    auto addC = [&] (const juce::String& id, const juce::String& name,
                     const juce::StringArray& items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (PID (id, 1), name, items, def));
    };

    const juce::StringArray waves { "Saw", "Triangle", "Pulse" };
    const juce::StringArray feet { "32'", "16'", "8'", "4'", "2'" };

    for (int i = 1; i <= 3; ++i)
    {
        addC ("wave" + juce::String (i), "Osc " + juce::String (i) + " Wave", waves, 0);
        addC ("oct" + juce::String (i), "Osc " + juce::String (i) + " Range", feet, 2);
        addF ("lvl" + juce::String (i), "Osc " + juce::String (i) + " Level", 0.0f, 1.0f, i == 1 ? 0.8f : 0.7f);
    }
    addF ("fine2", "Osc 2 Fine", -50.0f, 50.0f, 5.0f);
    addF ("fine3", "Osc 3 Fine", -50.0f, 50.0f, -7.0f);
    addF ("pw", "Pulse Width", 0.05f, 0.95f, 0.5f);
    addF ("noise", "Noise", 0.0f, 1.0f, 0.0f);

    addF ("cutoff", "Cutoff", 20.0f, 20000.0f, 3000.0f, 0.3f);
    addF ("res", "Resonance", 0.0f, 1.0f, 0.2f);
    addF ("fltamt", "Filter Env Amount", -1.0f, 1.0f, 0.4f);
    addF ("keytrack", "Keytrack", 0.0f, 1.0f, 0.5f);

    addF ("fA", "Filter Attack", 0.001f, 8.0f, 0.01f, 0.35f);
    addF ("fD", "Filter Decay", 0.001f, 8.0f, 0.4f, 0.35f);
    addF ("fS", "Filter Sustain", 0.0f, 1.0f, 0.3f);
    addF ("fR", "Filter Release", 0.001f, 8.0f, 0.3f, 0.35f);
    addF ("aA", "Amp Attack", 0.001f, 8.0f, 0.01f, 0.35f);
    addF ("aD", "Amp Decay", 0.001f, 8.0f, 0.3f, 0.35f);
    addF ("aS", "Amp Sustain", 0.0f, 1.0f, 0.8f);
    addF ("aR", "Amp Release", 0.001f, 8.0f, 0.4f, 0.35f);

    addF ("lfoRate", "LFO Rate", 0.1f, 20.0f, 5.0f, 0.5f);
    addF ("lfoPitch", "LFO > Pitch", 0.0f, 1.0f, 0.0f);
    addF ("lfoFilt", "LFO > Filter", 0.0f, 1.0f, 0.0f);
    addF ("glide", "Glide", 0.0f, 2.0f, 0.0f, 0.5f);

    addF ("drift", "Drift", 0.0f, 1.0f, 0.4f);
    addF ("chorus", "Chorus", 0.0f, 1.0f, 0.3f);
    addF ("master", "Master", 0.0f, 1.0f, 0.7f);

    return layout;
}

TriMoogProcessor::TriMoogProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    auto ptr = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };

    for (int i = 0; i < 3; ++i)
    {
        P.wave[i] = ptr ("wave" + juce::String (i + 1));
        P.oct[i]  = ptr ("oct"  + juce::String (i + 1));
        P.lvl[i]  = ptr ("lvl"  + juce::String (i + 1));
    }
    P.fine2 = ptr ("fine2");   P.fine3 = ptr ("fine3");
    P.pw = ptr ("pw");         P.noise = ptr ("noise");
    P.cutoff = ptr ("cutoff"); P.res = ptr ("res");
    P.fltAmt = ptr ("fltamt"); P.key = ptr ("keytrack");
    P.fA = ptr ("fA"); P.fD = ptr ("fD"); P.fS = ptr ("fS"); P.fR = ptr ("fR");
    P.aA = ptr ("aA"); P.aD = ptr ("aD"); P.aS = ptr ("aS"); P.aR = ptr ("aR");
    P.lfoRate = ptr ("lfoRate"); P.lfoPitch = ptr ("lfoPitch"); P.lfoFilt = ptr ("lfoFilt");
    P.glide = ptr ("glide");     P.drift = ptr ("drift");
    P.chorus = ptr ("chorus");   P.master = ptr ("master");

    for (int i = 0; i < numVoices; ++i)
    {
        const float pan = ((float) i - 2.5f) / 2.5f * 0.35f;
        const float angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        panL[i] = std::cos (angle);
        panR[i] = std::sin (angle);
    }
}

//==============================================================================
void TriMoogProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;

    for (auto& v : voices)
    {
        v.amp.setSampleRate (sr);
        v.flt.setSampleRate (sr);
        v.hardReset();
    }

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    chorus.prepare (spec);
    chorus.reset();
    chorus.setRate (0.9f);
    chorus.setDepth (0.3f);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.0f);

    lfoPhase = 0.0f;
    bend = 0.0f;
    modWheel = 0.0f;
    lastFreq = 0.0f;
}

bool TriMoogProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void TriMoogProcessor::updateBlockParams()
{
    const float semiOct[3] = { (P.oct[0]->load() - 2.0f) * 12.0f,
                               (P.oct[1]->load() - 2.0f) * 12.0f,
                               (P.oct[2]->load() - 2.0f) * 12.0f };
    for (int i = 0; i < 3; ++i)
    {
        c.wave[i]  = (int) P.wave[i]->load();
        c.level[i] = P.lvl[i]->load();
    }
    c.semi[0] = semiOct[0];
    c.semi[1] = semiOct[1] + P.fine2->load() / 100.0f;
    c.semi[2] = semiOct[2] + P.fine3->load() / 100.0f;

    c.pw = P.pw->load();       c.noise = P.noise->load();
    c.cutoff = P.cutoff->load(); c.res = P.res->load();
    c.fltAmt = P.fltAmt->load(); c.key = P.key->load();
    c.glide = P.glide->load();
    c.lfoRate = P.lfoRate->load(); c.lfoPitch = P.lfoPitch->load(); c.lfoFilt = P.lfoFilt->load();
    c.drift = P.drift->load();   c.master = P.master->load();

    const juce::ADSR::Parameters ap { P.aA->load(), P.aD->load(), P.aS->load(), P.aR->load() };
    const juce::ADSR::Parameters fp { P.fA->load(), P.fD->load(), P.fS->load(), P.fR->load() };
    for (auto& v : voices)
    {
        v.amp.setParameters (ap);
        v.flt.setParameters (fp);
    }

    chorus.setMix (P.chorus->load());
}

void TriMoogProcessor::noteOn (int note, float vel)
{
    int idx = -1;

    for (int i = 0; i < numVoices; ++i)
        if (voices[(size_t) i].active && voices[(size_t) i].note == note) { idx = i; break; }

    if (idx < 0)
        for (int i = 0; i < numVoices; ++i)
            if (! voices[(size_t) i].active) { idx = i; break; }

    if (idx < 0)
    {
        unsigned long long oldest = ~0ull;
        idx = 0;
        for (int i = 0; i < numVoices; ++i)
            if (voices[(size_t) i].age < oldest) { oldest = voices[(size_t) i].age; idx = i; }
    }

    auto& v = voices[(size_t) idx];
    const bool fresh = ! v.active;

    v.note = note;
    v.vel = vel;
    v.target = midiToHz (note);

    if (c.glide <= 0.001f)
        v.freq = v.target;
    else if (fresh)
        v.freq = lastFreq > 0.0f ? lastFreq : v.target;
    lastFreq = v.target;

    if (fresh)
    {
        for (int o = 0; o < 3; ++o)
        {
            v.phase[o] = rng.nextFloat();
            v.driftCount[o] = 0;
        }
        for (int i = 0; i < 4; ++i) v.s[i] = 0.0f;
        v.yPrev = 0.0f;
    }

    v.age = ++ageCounter;
    v.gate = true;
    v.active = true;
    v.amp.noteOn();
    v.flt.noteOn();
}

void TriMoogProcessor::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && v.gate && v.note == note)
        {
            v.gate = false;
            v.amp.noteOff();
            v.flt.noteOff();
        }
}

void TriMoogProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isAllSoundOff())
    {
        for (auto& v : voices) v.hardReset();
    }
    else if (m.isAllNotesOff())
    {
        for (auto& v : voices)
            if (v.active) { v.gate = false; v.amp.noteOff(); v.flt.noteOff(); }
    }
    else if (m.isPitchWheel())
        bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    else if (m.isController() && m.getControllerNumber() == 1)
        modWheel = (float) m.getControllerValue() / 127.0f;
}

//==============================================================================
void TriMoogProcessor::render (juce::AudioBuffer<float>& buffer, int start, int num)
{
    if (num <= 0)
        return;

    float* outL = buffer.getWritePointer (0, start);
    float* outR = buffer.getWritePointer (1, start);

    const float fsr = (float) sr;
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float pi = juce::MathConstants<float>::pi;
    const float maxFc = juce::jmin (20000.0f, 0.45f * fsr);
    const float glideCoef = c.glide > 0.001f ? 1.0f - std::exp (-1.0f / (c.glide * fsr)) : 1.0f;
    const float driftCoef = 1.0f / fsr;

    for (int n = 0; n < num; ++n)
    {
        const float lfo = std::sin (lfoPhase * twoPi);
        lfoPhase += c.lfoRate / fsr;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

        const float pitchLfo = lfo * (c.lfoPitch + modWheel * 0.5f);

        float l = 0.0f, r = 0.0f;

        for (int vi = 0; vi < numVoices; ++vi)
        {
            auto& v = voices[(size_t) vi];
            if (! v.active)
                continue;

            const float ampEnv = v.amp.getNextSample();
            const float fltEnv = v.flt.getNextSample();
            if (! v.amp.isActive())
            {
                v.active = false;
                continue;
            }

            v.freq += (v.target - v.freq) * glideCoef;

            float mix = 0.0f;
            for (int o = 0; o < 3; ++o)
            {
                if (--v.driftCount[o] <= 0)
                {
                    v.driftTarget[o] = rng.nextFloat() * 2.0f - 1.0f;
                    v.driftCount[o] = (int) (fsr * (1.0f + rng.nextFloat() * 2.0f));
                }
                v.drift[o] += (v.driftTarget[o] - v.drift[o]) * driftCoef;

                const float semis = c.semi[o] + bend + pitchLfo + v.drift[o] * c.drift * 0.15f;
                const float f = v.freq * std::exp2 (semis / 12.0f);
                const float dt = juce::jmin (f / fsr, 0.45f);
                const float t = v.phase[o];

                float s;
                switch (c.wave[o])
                {
                    case 0:  s = 2.0f * t - 1.0f - polyBlep (t, dt); break;
                    case 1:  s = 1.0f - 4.0f * std::abs (t - 0.5f); break;
                    default:
                    {
                        float t2 = t - c.pw;
                        if (t2 < 0.0f) t2 += 1.0f;
                        s = (t < c.pw ? 1.0f : -1.0f) + polyBlep (t, dt) - polyBlep (t2, dt);
                        break;
                    }
                }

                float np = t + dt;
                if (np >= 1.0f) np -= 1.0f;
                v.phase[o] = np;

                mix += s * c.level[o];
            }
            mix += (rng.nextFloat() * 2.0f - 1.0f) * c.noise;
            mix *= 0.5f;

            // 4-Pol-Ladderfilter (Moog-Stil) mit Sättigung
            const float oct = c.fltAmt * fltEnv * 5.0f
                            + c.key * (float) (v.note - 60) / 12.0f
                            + lfo * c.lfoFilt * 2.0f;
            const float fc = juce::jlimit (20.0f, maxFc, c.cutoff * std::exp2 (oct));
            const float g = std::tan (pi * fc / fsr);
            const float G = g / (1.0f + g);
            const float k = c.res * 3.9f;

            float u = std::tanh (mix - k * v.yPrev);
            for (int st = 0; st < 4; ++st)
            {
                const float vv = (u - v.s[st]) * G;
                const float y = vv + v.s[st];
                v.s[st] = y + vv;
                u = y;
            }
            v.yPrev = u;

            const float sig = u * (1.0f + c.res) * ampEnv * (0.35f + 0.65f * v.vel) * 0.4f;
            l += sig * panL[vi];
            r += sig * panR[vi];
        }

        outL[n] = std::tanh (l * c.master);
        outR[n] = std::tanh (r * c.master);
    }
}

void TriMoogProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (buffer.getNumChannels() < 2)
        return;

    const int numSamples = buffer.getNumSamples();

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);
    updateBlockParams();

    int pos = 0;
    for (const auto meta : midi)
    {
        const int mp = juce::jlimit (pos, numSamples, meta.samplePosition);
        render (buffer, pos, mp - pos);
        pos = mp;
        handleMidi (meta.getMessage());
    }
    render (buffer, pos, numSamples - pos);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    chorus.process (ctx);

    midi.clear();
}

//==============================================================================
void TriMoogProcessor::setParam (const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

const juce::String TriMoogProcessor::getProgramName (int index)
{
    static const char* names[] = { "Init", "Brass", "Dense Bass", "Cinematic Pad", "Evolving Lead" };
    return (index >= 0 && index < 5) ? names[index] : juce::String();
}

void TriMoogProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= 5)
        return;

    currentProgram = index;

    for (auto* p : getParameters())
        p->setValueNotifyingHost (p->getDefaultValue());

    switch (index)
    {
        case 1: // Brass
            setParam ("lvl1", 0.8f); setParam ("lvl2", 0.8f); setParam ("lvl3", 0.8f);
            setParam ("fine2", 7.0f); setParam ("fine3", -7.0f);
            setParam ("cutoff", 700.0f); setParam ("res", 0.15f); setParam ("fltamt", 0.75f);
            setParam ("fA", 0.12f); setParam ("fD", 0.5f); setParam ("fS", 0.4f); setParam ("fR", 0.25f);
            setParam ("aA", 0.08f); setParam ("aD", 0.3f); setParam ("aS", 0.85f); setParam ("aR", 0.25f);
            setParam ("drift", 0.5f); setParam ("chorus", 0.35f);
            break;
        case 2: // Dense Bass
            setParam ("wave1", 2.0f);
            setParam ("oct1", 1.0f); setParam ("oct2", 1.0f); setParam ("oct3", 0.0f);
            setParam ("cutoff", 350.0f); setParam ("res", 0.35f); setParam ("fltamt", 0.6f); setParam ("keytrack", 0.2f);
            setParam ("fA", 0.001f); setParam ("fD", 0.25f); setParam ("fS", 0.1f); setParam ("fR", 0.15f);
            setParam ("aA", 0.001f); setParam ("aD", 0.2f); setParam ("aS", 0.9f); setParam ("aR", 0.12f);
            setParam ("glide", 0.05f); setParam ("drift", 0.3f); setParam ("chorus", 0.1f);
            break;
        case 3: // Cinematic Pad
            setParam ("wave3", 1.0f);
            setParam ("fine2", 9.0f); setParam ("fine3", -9.0f);
            setParam ("cutoff", 1200.0f); setParam ("res", 0.2f); setParam ("fltamt", 0.3f);
            setParam ("fA", 1.5f); setParam ("fD", 2.0f); setParam ("fS", 0.6f); setParam ("fR", 2.5f);
            setParam ("aA", 1.2f); setParam ("aD", 1.5f); setParam ("aS", 0.85f); setParam ("aR", 3.0f);
            setParam ("lfoRate", 0.3f); setParam ("lfoFilt", 0.25f);
            setParam ("drift", 0.8f); setParam ("chorus", 0.6f);
            break;
        case 4: // Evolving Lead
            setParam ("wave2", 2.0f);
            setParam ("oct3", 3.0f);
            setParam ("cutoff", 2500.0f); setParam ("res", 0.4f); setParam ("fltamt", 0.5f);
            setParam ("fA", 0.01f); setParam ("fD", 0.8f); setParam ("fS", 0.35f); setParam ("fR", 0.4f);
            setParam ("aA", 0.005f); setParam ("aD", 0.4f); setParam ("aS", 0.8f); setParam ("aR", 0.35f);
            setParam ("glide", 0.08f);
            setParam ("lfoRate", 5.5f); setParam ("lfoPitch", 0.08f); setParam ("lfoFilt", 0.15f);
            setParam ("drift", 0.5f); setParam ("chorus", 0.3f);
            break;
        default:
            break;
    }
}

void TriMoogProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TriMoogProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* TriMoogProcessor::createEditor()
{
    return new TriMoogEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TriMoogProcessor();
}
