#include <juce_audio_utils/juce_audio_utils.h>
class TestGain final : public juce::AudioProcessor {
    juce::AudioParameterFloat *gain;
public:
    TestGain():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)) {
        addParameter(gain=new juce::AudioParameterFloat(juce::ParameterID("gain",1),"Gain",0.f,2.f,1.f));
    }
    const juce::String getName() const override {return "ShaderixFrame Test Gain";}
    void prepareToPlay(double,int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float> &audio,juce::MidiBuffer &) override {audio.applyGain(gain->get());}
    bool isBusesLayoutSupported(const BusesLayout &layout) const override {return layout.getMainInputChannelSet()==juce::AudioChannelSet::stereo()&&layout.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
    bool acceptsMidi() const override {return false;}
    bool producesMidi() const override {return false;}
    double getTailLengthSeconds() const override {return 0;}
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override {return {};}
    void changeProgramName(int,const juce::String &) override {}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor *createEditor() override {return new juce::GenericAudioProcessorEditor(*this);}
    void getStateInformation(juce::MemoryBlock &block) override {float value=gain->get();block.replaceWith(&value,sizeof(value));}
    void setStateInformation(const void *data,int size) override {if(size==sizeof(float)){float value;memcpy(&value,data,sizeof(value));gain->setValueNotifyingHost(gain->convertTo0to1(value));}}
};
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter(){return new TestGain;}
