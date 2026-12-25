#include "PluginProcessor.h"
#include "PluginEditor.h"

// CC 20..29 -> estos parámetros
static const int ccTargets[10] = {rp::Mix, rp::Decay, rp::PreDelay, rp::Size, rp::Damping,
                                  rp::Width, rp::Level, rp::HighCut, rp::Rate, rp::Depth};

juce::AudioProcessorValueTreeState::ParameterLayout ReverbProcessor::layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  for (int i = 0; i < rp::NumParams; ++i) {
    const auto& p = rp::info[i];
    const juce::ParameterID id { p.id, 1 };
    if (i == rp::Type)
      l.add(std::make_unique<juce::AudioParameterChoice>(id, p.name, juce::StringArray(rp::typeNames, 8), 0));
    else if (i == rp::Bypass)
      l.add(std::make_unique<juce::AudioParameterBool>(id, p.name, false));
    else {
      juce::NormalisableRange<float> range(p.min, p.max);
      if (p.centre != 0) range.setSkewForCentre(p.centre);
      l.add(std::make_unique<juce::AudioParameterFloat>(id, p.name, range, p.def));
    }
  }
  return l;
}

ReverbProcessor::ReverbProcessor()
    : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Out", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "ReverbPerc", layout()) {
  for (int i = 0; i < rp::NumParams; ++i) raw[i] = apvts.getRawParameterValue(rp::info[i].id);
  for (auto& c : midiCC) c = -1.f;
}

bool ReverbProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
  const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
  return out == juce::AudioChannelSet::stereo() && (in == out || in == juce::AudioChannelSet::mono());
}

void ReverbProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  for (const auto meta : midi) {
    const auto m = meta.getMessage();
    if (m.isProgramChange()) { midiProgram = m.getProgramChangeNumber(); triggerAsyncUpdate(); }
    else if (m.isController() && m.getControllerNumber() >= 20 && m.getControllerNumber() < 30) {
      midiCC[m.getControllerNumber() - 20] = (float) m.getControllerValue() / 127.f; triggerAsyncUpdate();
    }
  }
  if (buffer.getNumChannels() < 2 || buffer.getNumSamples() == 0) return;
  if (getTotalNumInputChannels() == 1) buffer.copyFrom(1, 0, buffer, 0, 0, buffer.getNumSamples());
  float v[rp::NumParams];
  for (int i = 0; i < rp::NumParams; ++i) v[i] = raw[i]->load();
  engine.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), v);
}

void ReverbProcessor::handleAsyncUpdate() {
  const int p = midiProgram.exchange(-1);
  if (p >= 0 && p < getNumPrograms()) { program = -1; setCurrentProgram(p); }
  for (int i = 0; i < 10; ++i) {
    const float x = midiCC[i].exchange(-1.f);
    if (x >= 0) apvts.getParameter(rp::info[ccTargets[i]].id)->setValueNotifyingHost(x);
  }
}

void ReverbProcessor::setParam(int id, float value) {
  auto* p = apvts.getParameter(rp::info[id].id);
  p->beginChangeGesture();
  p->setValueNotifyingHost(p->convertTo0to1(value));
  p->endChangeGesture();
}

const juce::String ReverbProcessor::getProgramName(int i) {
  return i > 0 && i < getNumPrograms() ? rp::presets[i - 1].name : "Drum Room";
}

void ReverbProcessor::setCurrentProgram(int i) {
  // algunos DAW repiten el programa actual al restaurar: no pisar los ajustes
  if (i == program || i < 0 || i >= getNumPrograms()) return;
  program = i;
  float v[rp::NumParams];
  if (i == 0) rp::defaults(v); else rp::applyPreset(rp::presets[i - 1], v);
  for (int p = 0; p < rp::Bypass; ++p) setParam(p, v[p]);
  apvts.state.setProperty("preset", getProgramName(i), nullptr);
}

void ReverbProcessor::getStateInformation(juce::MemoryBlock& data) {
  auto state = apvts.copyState();
  state.setProperty("program", program, nullptr);
  if (auto xml = state.createXml()) copyXmlToBinary(*xml, data);
}

void ReverbProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size))
    if (xml->hasTagName(apvts.state.getType())) {
      apvts.replaceState(juce::ValueTree::fromXml(*xml));
      program = apvts.state.getProperty("program", 0);
    }
}

juce::File ReverbProcessor::presetFolder() {
  return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
      .getChildFile("JezoarMartinez").getChildFile("ReverbPerc").getChildFile("Presets");
}

bool ReverbProcessor::savePreset(const juce::File& f) {
  apvts.state.setProperty("preset", f.getFileNameWithoutExtension(), nullptr);
  auto xml = apvts.copyState().createXml();
  return xml != nullptr && xml->writeTo(f);
}

bool ReverbProcessor::loadPreset(const juce::File& f) {
  auto xml = juce::XmlDocument::parse(f);
  if (xml == nullptr || ! xml->hasTagName(apvts.state.getType())) return false;
  const auto state = juce::ValueTree::fromXml(*xml);
  for (auto child : state) {
    const auto id = child.getProperty("id").toString();
    if (id != "bypass")
      if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(p->convertTo0to1((float) child.getProperty("value")));
  }
  program = -1;
  apvts.state.setProperty("preset", f.getFileNameWithoutExtension(), nullptr);
  return true;
}

juce::AudioProcessorEditor* ReverbProcessor::createEditor() { return new ReverbEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverbProcessor(); }
