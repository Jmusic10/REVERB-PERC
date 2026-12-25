#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Dsp.h"

class ReverbProcessor : public juce::AudioProcessor, private juce::AsyncUpdater {
public:
  ReverbProcessor();
  ~ReverbProcessor() override { cancelPendingUpdate(); }

  void prepareToPlay(double sr, int) override { engine.prepare(sr); }
  void releaseResources() override {}
  void reset() override { engine.reset(); }
  bool isBusesLayoutSupported(const BusesLayout&) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  using juce::AudioProcessor::processBlock;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Reverb Perc."; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 10.5; }
  juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }

  int getNumPrograms() override { return rp::numPresets + 1; }   // 0 = Drum Room inicial
  int getCurrentProgram() override { return program; }
  void setCurrentProgram(int) override;
  const juce::String getProgramName(int i) override;
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  void setParam(int id, float value);          // en unidades reales, avisa al DAW
  float getParam(int id) const { return raw[id]->load(); }
  juce::String presetName() const { return apvts.state.getProperty("preset", "Drum Room").toString(); }
  bool savePreset(const juce::File&);
  bool loadPreset(const juce::File&);
  static juce::File presetFolder();

  juce::AudioProcessorValueTreeState apvts;

private:
  static juce::AudioProcessorValueTreeState::ParameterLayout layout();
  void handleAsyncUpdate() override;
  std::atomic<float>* raw[rp::NumParams] = {};
  std::atomic<int> midiProgram { -1 };
  std::atomic<float> midiCC[10];
  rp::Engine engine;
  int program = 0;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReverbProcessor)
};
