#include "PluginEditor.h"
#include <BinaryData.h>

namespace {
const juce::Colour red(0xffe80f1c), dark(0xff161618), grey(0xff55555a);
juce::Font bold(float h) { return juce::Font(juce::FontOptions(h, juce::Font::bold)); }

const int knobIds[10] = {rp::Mix, rp::Decay, rp::PreDelay, rp::Size, rp::Damping, rp::Width, rp::Level,
                         rp::Rate, rp::Depth, rp::HighCut};
const int knobPos[10][3] = {{427,362,126},{608,362,126},{789,362,126},{969,362,126},{1148,362,126},{1332,362,126},
                            {1512,362,126},{1200,681,106},{1357,681,106},{1554,664,114}};

juce::String valueText(int id, float v) {
  if (id == rp::Decay)    return juce::String(v, 1) + " s";
  if (id == rp::PreDelay) return juce::String(juce::roundToInt(v)) + " ms";
  if (id == rp::Level)    return juce::String(v, 1) + " dB";
  if (id == rp::Rate)     return juce::String(v, 2) + " Hz";
  if (id == rp::HighCut)  return juce::String(v / 1000.f, 1) + " kHz";
  return juce::String(juce::roundToInt(v)) + "%";
}

// escala de la gráfica (misma que la imagen): x local = x de imagen - 420
const float fx[5][2] = {{20,0},{100,170},{1000,393},{10000,618},{20000,652}};
float freqToX(float f) {
  int i = 0; while (i < 3 && f > fx[i + 1][0]) ++i;
  return fx[i][1] + (fx[i + 1][1] - fx[i][1]) * std::log(f / fx[i][0]) / std::log(fx[i + 1][0] / fx[i][0]);
}
float xToFreq(float x) {
  x = juce::jlimit(0.f, 652.f, x);
  int i = 0; while (i < 3 && x > fx[i + 1][1]) ++i;
  return fx[i][0] * std::pow(fx[i + 1][0] / fx[i][0], (x - fx[i][1]) / (fx[i + 1][1] - fx[i][1]));
}
float dbToY(double db) { return 97.f - (float) db * 5.42f; }   // 0 dB = y 667 en la imagen

// asas: Low Cut, Low, Mid, High, High Cut
const int hFreq[5] = {rp::LowCut, rp::LowFreq, rp::MidFreq, rp::HighFreq, rp::HighCut};
const int hGain[5] = {-1, rp::LowGain, rp::MidGain, rp::HighGain, -1};

struct Advanced : juce::Component {
  juce::Slider s[2]; juce::Label l[2];
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a[2];
  explicit Advanced(ReverbProcessor& p) {
    const int ids[2] = {rp::Diffusion, rp::Early};
    for (int i = 0; i < 2; ++i) {
      l[i].setText(rp::info[ids[i]].name, juce::dontSendNotification);
      s[i].setColour(juce::Slider::trackColourId, red);
      a[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, rp::info[ids[i]].id, s[i]);
      s[i].setNumDecimalPlacesToDisplay(0);
      addAndMakeVisible(l[i]); addAndMakeVisible(s[i]);
    }
    setSize(320, 100);
  }
  void resized() override {
    for (int i = 0; i < 2; ++i) { l[i].setBounds(8, 6 + i * 46, 300, 18); s[i].setBounds(8, 24 + i * 46, 304, 24); }
  }
};
}

KnobLook::KnobLook() {
  setColour(juce::PopupMenu::backgroundColourId, dark);
  setColour(juce::PopupMenu::highlightedBackgroundColourId, red);
}

void KnobLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) {
  const auto area = juce::Rectangle<int>(x, y, w, h).toFloat();
  const auto c = area.getCentre();
  const float r = area.getWidth() * 0.5f - 2, angle = a0 + pos * (a1 - a0);
  auto circle = [&](float rr) { return juce::Rectangle<float>(rr * 2, rr * 2).withCentre(c); };
  g.setColour(juce::Colour(0xff0c0c0e)); g.fillEllipse(circle(r));
  juce::Path track, value;
  track.addCentredArc(c.x, c.y, r - 5, r - 5, 0, a0, a1, true);
  value.addCentredArc(c.x, c.y, r - 5, r - 5, 0, a0, angle, true);
  g.setColour(juce::Colour(0xff333338)); g.strokePath(track, juce::PathStrokeType(7));
  g.setColour(red.withAlpha(0.25f));     g.strokePath(value, juce::PathStrokeType(12));
  g.setColour(red);                      g.strokePath(value, juce::PathStrokeType(7));
  const float cap = r * 0.72f;
  g.setGradientFill({juce::Colour(0xff55565c), c.x, c.y - cap, juce::Colour(0xff0a0a0c), c.x, c.y + cap, false});
  g.fillEllipse(circle(cap));
  g.setGradientFill({juce::Colour(0xff1b1c20), c.x, c.y - cap, juce::Colour(0xff34353a), c.x, c.y + cap, false});
  g.fillEllipse(circle(cap - 5));
  juce::Path needle; needle.addRoundedRectangle(-2.5f, -cap + 6, 5.f, cap * 0.45f, 2.5f);
  g.setColour(juce::Colours::white);
  g.fillPath(needle, juce::AffineTransform::rotation(angle).translated(c.x, c.y));
}

juce::Point<float> EqGraph::handle(int i) const {
  const float f = proc.getParam(hFreq[i]);
  return {freqToX(f), dbToY(hGain[i] < 0 ? 0.0 : proc.getParam(hGain[i]))};
}

void EqGraph::paint(juce::Graphics& g) {
  const float w = (float) getWidth();
  g.setColour(juce::Colour(0xff3a3a3f));
  for (int decade = 10; decade <= 10000; decade *= 10)
    for (int m = 1; m < 10; ++m)
      if (decade * m >= 20 && decade * m <= 20000) g.drawVerticalLine((int) freqToX((float) (decade * m)), 14.f, 160.f);
  for (int db = -12; db <= 12; db += 6) g.drawHorizontalLine((int) dbToY(db), 0.f, w);

  float v[rp::NumParams]; for (int i = 0; i < rp::NumParams; ++i) v[i] = proc.getParam(i);
  rp::Coeffs co[5]; const double fs = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
  rp::eqCoeffs(v, fs, co);
  juce::Path curve;
  for (float x = 0; x <= w; x += 3) {
    double m = 1; for (auto& c : co) m *= c.magnitude(xToFreq(x), fs);
    const float y = juce::jlimit(2.f, (float) getHeight() - 2, dbToY(20 * std::log10(m + 1e-9)));
    if (x == 0) curve.startNewSubPath(x, y); else curve.lineTo(x, y);
  }
  auto fill = curve; fill.lineTo(w, 165); fill.lineTo(0, 165); fill.closeSubPath();
  g.setGradientFill({red.withAlpha(0.45f), 0, 60, red.withAlpha(0.02f), 0, 165, false}); g.fillPath(fill);
  g.setColour(red); g.strokePath(curve, juce::PathStrokeType(3.5f));
  for (int i = 0; i < 5; ++i) {
    const float r = hGain[i] < 0 ? 7.f : 12.f;
    const auto dot = juce::Rectangle<float>(r * 2, r * 2).withCentre(handle(i)).constrainedWithin(getLocalBounds().toFloat());
    g.setColour(hGain[i] < 0 ? dark : red); g.fillEllipse(dot);
    g.setColour(juce::Colours::white);      g.drawEllipse(dot, 2.5f);
  }
}

void EqGraph::mouseDown(const juce::MouseEvent& e) {
  float best = 30; active = -1;
  for (int i = 0; i < 5; ++i) {
    const float d = handle(i).getDistanceFrom(e.position);
    if (d < best) { best = d; active = i; }
  }
  if (active < 0) return;
  for (int id : {hFreq[active], hGain[active]})
    if (id >= 0) proc.apvts.getParameter(rp::info[id].id)->beginChangeGesture();
}
void EqGraph::mouseDrag(const juce::MouseEvent& e) {
  if (active < 0) return;
  auto set = [this](int id, float value) {
    auto* p = proc.apvts.getParameter(rp::info[id].id);
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(rp::info[id].min, rp::info[id].max, value)));
  };
  set(hFreq[active], xToFreq(e.position.x));
  if (hGain[active] >= 0) set(hGain[active], (97.f - e.position.y) / 5.42f);
  repaint();
}
void EqGraph::mouseUp(const juce::MouseEvent&) {
  if (active < 0) return;
  for (int id : {hFreq[active], hGain[active]})
    if (id >= 0) proc.apvts.getParameter(rp::info[id].id)->endChangeGesture();
  active = -1;
}
void EqGraph::mouseDoubleClick(const juce::MouseEvent& e) {
  for (int i = 0; i < 5; ++i)
    if (handle(i).getDistanceFrom(e.position) < 30) {
      proc.setParam(hFreq[i], rp::info[hFreq[i]].def);
      if (hGain[i] >= 0) proc.setParam(hGain[i], 0);
    }
}

Canvas::Canvas(ReverbProcessor& p) : proc(p), eq(p) {
  background = juce::ImageCache::getFromMemory(BinaryData::background_png, BinaryData::background_pngSize);
  for (int i = 0; i < 8; ++i) {
    int size = 0;
    const auto name = "icon" + juce::String(i) + "_png";
    if (auto* data = BinaryData::getNamedResource(name.toRawUTF8(), size)) icons[i] = juce::ImageCache::getFromMemory(data, size);
  }
  setLookAndFeel(&look);
  for (int i = 0; i < 10; ++i) {
    auto& k = knobs[i]; const int id = knobIds[i], d = knobPos[i][2];
    k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    k.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.setBounds(knobPos[i][0] - d / 2, knobPos[i][1] - d / 2, d, d);
    addAndMakeVisible(k);
    links[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, rp::info[id].id, k);
    k.setDoubleClickReturnValue(true, rp::info[id].def);
  }
  eq.setBounds(420, 570, 653, 177);
  addAndMakeVisible(eq);
  setSize(1671, 941);
  startTimerHz(30);
}
Canvas::~Canvas() { setLookAndFeel(nullptr); }

void Canvas::paint(juce::Graphics& g) {
  g.drawImageAt(background, 0, 0);
  g.setFont(bold(25));
  for (int i = 0; i < 10; ++i) {
    const bool big = i < 7;
    const int cx = knobPos[i][0], cy = big ? 475 : (i == 9 ? 741 : 754);
    const auto pill = juce::Rectangle<int>(big ? 118 : (i == 9 ? 120 : 104), big ? 41 : 38).withCentre({cx, cy}).toFloat();
    g.setColour(juce::Colour(0xff101012)); g.fillRoundedRectangle(pill, 19);
    g.setColour(grey);                     g.drawRoundedRectangle(pill, 19, 2);
    g.setColour(juce::Colours::white);
    g.drawText(valueText(knobIds[i], proc.getParam(knobIds[i])), pill, juce::Justification::centred);
  }
  const int type = (int) proc.getParam(rp::Type);
  for (int i = 0; i < 8; ++i) {
    const juce::Rectangle<int> row(24, 364 + i * 53, 272, 52);
    if (i == type) { g.setColour(red); g.fillRect(row); }
    g.drawImageAt(icons[i], 42, row.getCentreY() - 23);
    g.setColour(juce::Colours::white); g.setFont(bold(23));
    g.drawText(rp::typeNames[i], row.withTrimmedLeft(103), juce::Justification::centredLeft);
  }
  g.setFont(bold(29));
  g.drawFittedText(proc.presetName(), 1245, 60, 270, 44, juce::Justification::centred, 1);
  juce::Path arrow; arrow.addTriangle(1534, 74, 1558, 74, 1546, 92); g.fillPath(arrow);
  if (proc.getParam(rp::Bypass) > 0.5f) {
    g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillRect(0, 295, 1671, 520);
    g.fillEllipse(1578, 843, 64, 64);
  }
}

void Canvas::mouseDown(const juce::MouseEvent& e) {
  const auto p = e.getPosition();
  if (juce::Rectangle<int>(24, 364, 272, 424).contains(p)) {
    const int t = juce::jlimit(0, 7, (p.y - 364) / 53);
    proc.setParam(rp::Type, (float) t);
    const int ids[6] = {rp::Decay, rp::PreDelay, rp::Size, rp::Damping, rp::Diffusion, rp::Early};
    for (int i = 0; i < 6; ++i) proc.setParam(ids[i], rp::typeDefaults[t][i]);
  }
  else if (juce::Rectangle<int>(1178, 53, 54, 58).contains(p)) stepPreset(-1);
  else if (juce::Rectangle<int>(1574, 53, 56, 58).contains(p)) stepPreset(1);
  else if (juce::Rectangle<int>(1234, 53, 338, 58).contains(p)) presetMenu();
  else if (juce::Rectangle<int>(1575, 840, 72, 72).contains(p))
    proc.setParam(rp::Bypass, proc.getParam(rp::Bypass) > 0.5f ? 0.f : 1.f);
  else if (juce::Rectangle<int>(30, 835, 110, 75).contains(p))   // barras: difusión y reflexiones
    juce::CallOutBox::launchAsynchronously(std::make_unique<Advanced>(proc),
                                           getParentComponent()->getLocalArea(this, juce::Rectangle<int>(30, 835, 110, 75)), getParentComponent());
  repaint();
}

void Canvas::stepPreset(int delta) {
  const int n = proc.getNumPrograms();
  proc.setCurrentProgram((juce::jmax(0, proc.getCurrentProgram()) + delta + n) % n);
}

void Canvas::presetMenu() {
  juce::PopupMenu menu;
  for (int i = 0; i < proc.getNumPrograms(); ++i)
    menu.addItem(i + 1, proc.getProgramName(i), true, i == proc.getCurrentProgram());
  auto files = ReverbProcessor::presetFolder().findChildFiles(juce::File::findFiles, false, "*.rvperc");
  files.sort();
  if (! files.isEmpty()) menu.addSectionHeader("Mis presets");
  for (int i = 0; i < files.size(); ++i) menu.addItem(1000 + i, files[i].getFileNameWithoutExtension());
  menu.addSeparator();
  menu.addItem(999, "Guardar preset...");
  juce::Component::SafePointer<Canvas> safe(this);
  menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this)
                       .withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(1234, 53, 338, 58))),
    [safe, files](int r) {
      if (safe == nullptr || r == 0) return;
      if (r >= 1000) safe->proc.loadPreset(files[r - 1000]);
      else if (r < 999) safe->proc.setCurrentProgram(r - 1);
      else {
        auto folder = ReverbProcessor::presetFolder(); folder.createDirectory();
        safe->chooser = std::make_unique<juce::FileChooser>("Guardar preset", folder.getChildFile("Mi preset.rvperc"), "*.rvperc");
        safe->chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                     | juce::FileBrowserComponent::warnAboutOverwriting,
          [safe](const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (safe != nullptr && f != juce::File()) safe->proc.savePreset(f.withFileExtension("rvperc"));
          });
      }
    });
}

ReverbEditor::ReverbEditor(ReverbProcessor& p) : AudioProcessorEditor(p), proc(p), canvas(p) {
  addAndMakeVisible(canvas);
  const int w = proc.apvts.state.getProperty("width", 920);
  setResizable(true, true);
  setResizeLimits(752, 424, 1671, 941);
  getConstrainer()->setFixedAspectRatio(1671.0 / 941.0);
  setSize(w, juce::roundToInt(w * 941.0 / 1671.0));
}
void ReverbEditor::resized() {
  canvas.setTransform(juce::AffineTransform::scale((float) getWidth() / 1671.f));
  proc.apvts.state.setProperty("width", getWidth(), nullptr);
}
