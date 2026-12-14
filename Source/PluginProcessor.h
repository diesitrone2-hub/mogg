#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

class TriMoogProcessor : public juce::AudioProcessor
{
public:
    TriMoogProcessor();
    ~TriMoogProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TriMoog 6"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 5; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParam (const char* id, float value);

    struct Voice
    {
        bool active = false, gate = false;
        int note = -1;
        unsigned long long age = 0;
        float freq = 440.0f, target = 440.0f, vel = 1.0f;
        float phase[3] = { 0, 0, 0 };
        float drift[3] = { 0, 0, 0 }, driftTarget[3] = { 0, 0, 0 };
        int driftCount[3] = { 0, 0, 0 };
        float s[4] = { 0, 0, 0, 0 };
        float yPrev = 0.0f;
        juce::ADSR amp, flt;

        void hardReset()
        {
            active = false; gate = false; note = -1;
            for (int i = 0; i < 4; ++i) s[i] = 0.0f;
            yPrev = 0.0f;
            amp.reset();
            flt.reset();
        }
    };

    struct ParamPtrs
    {
        std::atomic<float> *wave[3], *oct[3], *lvl[3];
        std::atomic<float> *fine2, *fine3, *pw, *noise, *cutoff, *res, *fltAmt, *key;
        std::atomic<float> *fA, *fD, *fS, *fR, *aA, *aD, *aS, *aR;
        std::atomic<float> *lfoRate, *lfoPitch, *lfoFilt, *glide, *drift, *chorus, *master;
    };

    struct Cache
    {
        int wave[3] = { 0, 0, 0 };
        float semi[3] = { 0, 0, 0 };
        float level[3] = { 0, 0, 0 };
        float pw = 0.5f, noise = 0, cutoff = 1000, res = 0, fltAmt = 0, key = 0;
        float glide = 0, lfoRate = 5, lfoPitch = 0, lfoFilt = 0, drift = 0, master = 0.7f;
    };

    void handleMidi (const juce::MidiMessage&);
    void noteOn (int note, float vel);
    void noteOff (int note);
    void render (juce::AudioBuffer<float>&, int start, int num);
    void updateBlockParams();

    static constexpr int numVoices = 6;
    std::array<Voice, numVoices> voices;
    ParamPtrs P {};
    Cache c;

    double sr = 44100.0;
    float lfoPhase = 0.0f, bend = 0.0f, modWheel = 0.0f, lastFreq = 0.0f;
    unsigned long long ageCounter = 0;
    float panL[numVoices] {}, panR[numVoices] {};
    int currentProgram = 0;
    juce::Random rng;
    juce::dsp::Chorus<float> chorus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriMoogProcessor)
};
