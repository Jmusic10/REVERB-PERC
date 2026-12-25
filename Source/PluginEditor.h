#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

struct KnobLook : juce::LookAndFeel_V4 {
  KnobLook();
  void drawRotarySlider(juce::Graphics&, int, int, int, int, float pos, float a0, float a1, juce::Slider&) override;
};

class EqGraph : public juce::Component {
public:
  explicit EqGraph(ReverbProcessor& p) : proc(p) {}
  void paint(juce::Graphics&) override;
  void mouseDown(const juce::MouseEvent&) override;
  void mouseDrag(const juce::MouseEvent&) override;
  void mouseUp(const juce::MouseEvent&) override;
  void mouseDoubleClick(const juce::MouseEvent&) override;
private:
  juce::Point<float> handle(int) const;
  ReverbProcessor& proc;
  int active = -1;
};

// Todo se dibuja en las coordenadas de la imagen (1671 x 941) y se escala.
class Canvas : public juce::Component, private juce::Timer {
public:
  explicit Canvas(ReverbProcessor&);
  ~Canvas() override;
  void paint(juce::Graphics&) override;
  void mouseDown(const juce::MouseEvent&) override;
private:
  void timerCallback() override { repaint(); eq.repaint(); }
  void presetMenu();
  void stepPreset(int);
  ReverbProcessor& proc;
  KnobLook look;
  juce::Image background, icons[8];
  juce::Slider knobs[10];
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> links[10];
  EqGraph eq;
  std::unique_ptr<juce::FileChooser> chooser;
};

class ReverbEditor : public juce::AudioProcessorEditor {
public:
  explicit ReverbEditor(ReverbProcessor&);
  void resized() override;
private:
  ReverbProcessor& proc;
  Canvas canvas;
};
