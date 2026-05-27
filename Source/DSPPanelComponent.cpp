#include "DSPPanelComponent.h"
#include <cmath>

namespace {

struct ReverbPreset { const char* name; float decay, predelay, width, mix, damping; };
static const ReverbPreset reverbPresets[] = {
    { "Init Preset",      0.5f,  10.f, 0.8f, 0.30f, 0.5f },
    { "Studio Ambience",   0.35f, 10.f, 0.7f, 0.15f, 0.5f },
    { "Compact Room",     0.55f, 20.f, 0.8f, 0.25f, 0.4f },
    { "Concert Hall",     0.85f, 35.f, 1.0f, 0.35f, 0.6f },
    { "Cosmic Cathedral", 1.0f,  60.f, 1.0f, 0.55f, 0.2f },
};
static const int NUM_REVERB_PRESETS = 5;

struct EQBandPreset { EQBand::Type type; bool enabled; float freq, gain, q; };
struct EQPreset { const char* name; EQBandPreset bands[BiquadEQ::NUM_BANDS]; };
static const EQPreset eqPresets[] = {
    { "Init Preset", {
        { EQBand::Type::HighPass,  true,   20.f, 0.f, 0.707f },
        { EQBand::Type::LowShelf,  true,  100.f, 0.f, 0.707f },
        { EQBand::Type::Peak,      true,  250.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      true,  800.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      true, 2500.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      true, 6000.f, 0.f, 1.0f   },
        { EQBand::Type::HighShelf, true,12000.f, 0.f, 0.707f },
        { EQBand::Type::LowPass,   true,20000.f, 0.f, 0.707f },
    }},
    { "Clear Voice", {
        { EQBand::Type::HighPass,  true,   90.f, 0.f, 0.707f },
        { EQBand::Type::LowShelf,  false, 100.f, 0.f, 0.707f },
        { EQBand::Type::Peak,      false, 250.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      false, 800.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      true, 3000.f, 3.f, 1.5f   },
        { EQBand::Type::Peak,      false,6000.f, 0.f, 1.0f   },
        { EQBand::Type::HighShelf, true, 10000.f,2.f, 0.707f },
        { EQBand::Type::LowPass,   true, 20000.f,0.f, 0.707f },
    }},
    { "Radio Effect", {
        { EQBand::Type::HighPass,  true,  400.f, 0.f, 0.707f },
        { EQBand::Type::LowShelf,  false, 100.f, 0.f, 0.707f },
        { EQBand::Type::Peak,      false, 250.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      false, 800.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      false,2500.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      false,6000.f, 0.f, 1.0f   },
        { EQBand::Type::HighShelf, false,12000.f,0.f, 0.707f },
        { EQBand::Type::LowPass,   true,  4000.f,0.f, 0.707f },
    }},
    { "Powerful Bass", {
        { EQBand::Type::HighPass,  true,   30.f, 0.f, 0.707f },
        { EQBand::Type::LowShelf,  true,   80.f, 5.f, 0.707f },
        { EQBand::Type::Peak,      false, 250.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      false, 800.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      false,2500.f, 0.f, 1.0f   },
        { EQBand::Type::Peak,      false,6000.f, 0.f, 1.0f   },
        { EQBand::Type::HighShelf, false,12000.f,0.f, 0.707f },
        { EQBand::Type::LowPass,   true, 20000.f,0.f, 0.707f },
    }},
};
static const int NUM_EQ_PRESETS = 4;

struct VCAPreset { const char* name; float threshold, ratio, attackMs, releaseMs; };
static const VCAPreset vcaPresets[] = {
    { "Init Preset",    -18.f, 4.0f, 10.f, 100.f },
    { "Tight Vocal",   -18.f, 3.0f, 10.f,  50.f },
    { "Punchy Drums",   -12.f, 4.0f, 30.f,  25.f },
    { "Smooth Control", -10.f, 1.5f, 15.f, 100.f },
};
static const int NUM_VCA_PRESETS = 4;

struct OptPreset { const char* name; float peakReduce, inputGainDB; };
static const OptPreset optPresets[] = {
    { "Init Preset",       0.5f,  0.f },
    { "Vocal Leveller",       0.25f, 3.f },
    { "Bass Glue",        0.55f, 5.f },
    { "In-Your-Face Vocal", 0.70f, 7.f },
};
static const int NUM_OPT_PRESETS = 4;

}

juce::String DSPPanelComponent::eqTypeName(EQBand::Type t){
    switch(t){
        case EQBand::Type::HighPass:  return "HP";
        case EQBand::Type::LowShelf:  return "LS";
        case EQBand::Type::Peak:      return "PK";
        case EQBand::Type::HighShelf: return "HS";
        case EQBand::Type::LowPass:   return "LP";
    } return "PK";
}
EQBand::Type DSPPanelComponent::eqNextType(EQBand::Type t){
    switch(t){
        case EQBand::Type::HighPass:  return EQBand::Type::LowShelf;
        case EQBand::Type::LowShelf:  return EQBand::Type::Peak;
        case EQBand::Type::Peak:      return EQBand::Type::HighShelf;
        case EQBand::Type::HighShelf: return EQBand::Type::LowPass;
        case EQBand::Type::LowPass:   return EQBand::Type::HighPass;
    } return EQBand::Type::Peak;
}
juce::Colour DSPPanelComponent::bandColor(int i){
    static const juce::Colour c[]={
        juce::Colour(0xFF3A9EE0),juce::Colour(0xFF3AC8E0),
        juce::Colour(0xFF3AE0A0),juce::Colour(0xFF8AE03A),
        juce::Colour(0xFFE0D03A),juce::Colour(0xFFE0903A),
        juce::Colour(0xFFE0603A),juce::Colour(0xFFE03A3A)};
    return c[juce::jlimit(0,7,i)];
}

float DSPPanelComponent::calcMagDB(BiquadEQ& eq, double f){
    if(eq.sampleRate<=0) return 0;
    double w=2*juce::MathConstants<double>::pi*f/eq.sampleRate;
    double cW=std::cos(w),sW=std::sin(w),c2=std::cos(2*w),s2=std::sin(2*w);
    double mag=1.0;
    for(auto& b:eq.bands){
        if(!b.enabled) continue;
        auto& fi=b.filter;
        double nR=fi.b0+fi.b1*cW+fi.b2*c2, nI=-fi.b1*sW-fi.b2*s2;
        double dR=1+fi.a1*cW+fi.a2*c2,     dI=-fi.a1*sW-fi.a2*s2;
        double dm=std::sqrt(dR*dR+dI*dI);
        if(dm>1e-10) mag*=std::sqrt(nR*nR+nI*nI)/dm;
    }
    return juce::jlimit(-24.f,24.f,20.f*(float)std::log10(std::max(mag,1e-10)));
}

void DSPPanelComponent::drawSpectrumBehind(juce::Graphics& g, SpectrumAnalyzer& analyzer,
                                            juce::Rectangle<int> bounds)
{
    analyzer.process();

    const float sr = analyzer.getSampleRate();
    if (sr <= 0.0f) return;

    const float W  = (float)bounds.getWidth();
    const float H  = (float)bounds.getHeight();
    const float cx = (float)bounds.getX();
    const float cy = (float)bounds.getY();

    const double logMin = std::log10(20.0);
    const double logMax = std::log10(20000.0);
    const float  binHz  = sr / (float)SpectrumAnalyzer::FFT_SIZE;

    juce::Path fill, line;
    fill.startNewSubPath(cx, cy + H);

    for (int px = 0; px <= (int)W; ++px)
    {
        double freq = std::pow(10.0, logMin + (logMax - logMin) * (double)px / (double)W);
        int    bin  = juce::jlimit(0, SpectrumAnalyzer::NUM_BINS - 1, (int)(freq / binHz));
        float  db   = analyzer.getBinDB(bin);

        float t = juce::jlimit(0.0f, 1.0f, (0.0f - db) / 90.0f);
        float y = cy + H * t;
        float x = cx + (float)px;

        if (px == 0) {
            fill.lineTo(x, y);
            line.startNewSubPath(x, y);
        } else {
            fill.lineTo(x, y);
            line.lineTo(x, y);
        }
    }

    fill.lineTo(cx + W, cy + H);
    fill.closeSubPath();

    juce::ColourGradient grad(
        juce::Colour(0xFF1A7DB5).withAlpha(0.55f), cx, cy,
        juce::Colour(0xFF1A7DB5).withAlpha(0.04f), cx, cy + H,
        false);
    g.setGradientFill(grad);
    g.fillPath(fill);

    g.setColour(juce::Colour(0xFF3AB8E0).withAlpha(0.70f));
    g.strokePath(line, juce::PathStrokeType(1.0f));
}

void DSPPanelComponent::drawEQCurve(juce::Graphics& g, EQAudioEffect* eqFx,
                                     juce::Rectangle<int> bounds)
{
    g.setColour(Colors::bg0); g.fillRect(bounds);
    drawSpectrumBehind(g, eqFx->analyzer, bounds);

    auto& eq = eqFx->eq;
    const float W  = (float)bounds.getWidth();
    const float H  = (float)bounds.getHeight();
    const float cx = (float)bounds.getX();
    const float cy = (float)bounds.getY();

    for (float db : {-12.f, -6.f, 0.f, 6.f, 12.f}) {
        float y = cy + H * (0.5f - db / 28.f);
        g.setColour(db == 0 ? Colors::border.brighter(.5f) : Colors::border.withAlpha(.4f));
        g.drawHorizontalLine((int)y, cx, cx + W);
    }

    g.setColour(Colors::border); g.drawRect(bounds, 1);

    if (!eqFx->enabled) {
        g.setColour(Colors::text3);
        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 9.f, juce::Font::plain)));
        g.drawText("BYPASS", bounds, juce::Justification::centred);
        return;
    }

    const double lMin = std::log10(20.0), lMax = std::log10(20000.0);
    juce::Path fill, line;
    bool  first = true;
    float zeroY = cy + H * .5f;

    for (int px = 0; px <= (int)W; ++px) {
        float db = calcMagDB(eq, std::pow(10.0, lMin + (lMax - lMin) * px / W));
        float y  = cy + H * (0.5f - db / 28.f);
        float x  = cx + (float)px;
        if (first) {
            fill.startNewSubPath(x, zeroY);
            fill.lineTo(x, y);
            line.startNewSubPath(x, y);
            first = false;
        } else {
            fill.lineTo(x, y);
            line.lineTo(x, y);
        }
    }
    fill.lineTo(cx + W, zeroY);
    fill.closeSubPath();

    g.setColour(Colors::accent2.withAlpha(.1f)); g.fillPath(fill);
    g.setColour(Colors::accent2.withAlpha(.9f));
    g.strokePath(line, juce::PathStrokeType(1.5f));
}

void DSPPanelComponent::drawGRMeter(juce::Graphics& g, float grDB,
                                     juce::Rectangle<int> bounds)
{
    g.setColour(Colors::bg0); g.fillRect(bounds);
    g.setColour(Colors::border); g.drawRect(bounds,1);
    float fill=juce::jlimit(0.0f,1.0f,grDB/20.0f);
    int fillW=(int)(fill*(bounds.getWidth()-2));
    if(fillW>0){
        juce::Colour col=(grDB<6.f)?juce::Colour(0xFF3AE0A0)
                        :(grDB<12.f)?juce::Colour(0xFFE0D03A):juce::Colour(0xFFE03A3A);
        g.setColour(col.withAlpha(0.85f));
        g.fillRect(bounds.getX()+1,bounds.getY()+1,fillW,bounds.getHeight()-2);
    }
    g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 9.f, juce::Font::plain)));
    g.setColour(Colors::text1);
    g.drawText(grDB>0.1f?"-"+juce::String(grDB,1)+" dB":"0.0 dB",
               bounds,juce::Justification::centred);
}

DSPPanelComponent::DSPPanelComponent(TrackManager& tm) : trackManager(tm)
{
    trackManager.addChangeListener(this);
    contentArea.setOpaque(false);
    addAndMakeVisible(contentArea);
    rebuildUI();
    setOpaque(true);
    startTimerHz(30);
}

DSPPanelComponent::~DSPPanelComponent()
{
    stopTimer();
    trackManager.removeChangeListener(this);
}

void DSPPanelComponent::setSelectedTrack(int idx)
{
    selectedTrack = idx;
    scrollY = 0;
    rebuildUI(); resized(); repaint();
}

void DSPPanelComponent::mouseWheelMove(const juce::MouseEvent&,
                                        const juce::MouseWheelDetails& wheel)
{
    int delta    = (int)(wheel.deltaY * 80.0f);
    int maxScroll= std::max(0, totalContentH - (getHeight() - HEADER_H));
    scrollY = juce::jlimit(0, maxScroll, scrollY - delta);
    resized();
}

void DSPPanelComponent::removeAllSectionChildren(EffectSection& s)
{
    auto rem = [this](auto& p){
        if(p){ contentArea.removeChildComponent(p.get()); p.reset(); }
    };
    rem(s.btnBypass); rem(s.btnRemove);
    for(auto& b:s.bands){
        rem(b.slGain);rem(b.slQ);rem(b.lblFreq);
        rem(b.lblGainVal);rem(b.btnType);rem(b.btnEnable);
    }
    rem(s.slDecay);rem(s.slPredelay);rem(s.slWidth);rem(s.slMix);rem(s.slDamping);
    rem(s.lblDecay);rem(s.lblPredelay);rem(s.lblWidth);rem(s.lblMix);rem(s.lblDamping);
    rem(s.slOptInput);rem(s.slOptPeak);rem(s.lblOptInput);rem(s.lblOptPeak);
    rem(s.slVcaThresh);rem(s.slVcaRatio);rem(s.slVcaAtk);rem(s.slVcaRel);rem(s.slVcaMakeup);
    rem(s.lblVcaThresh);rem(s.lblVcaRatio);rem(s.lblVcaAtk);rem(s.lblVcaRel);rem(s.lblVcaMakeup);
    rem(s.btnVcaMode);
    rem(s.cmbPreset);
}

void DSPPanelComponent::markCustomPreset(int si)
{
    if (si < 0 || si >= (int)sections.size()) return;
    if (sections[si]->cmbPreset)
        sections[si]->cmbPreset->setSelectedId(0, juce::dontSendNotification);
}

void DSPPanelComponent::applyReverbPreset(int si, int presetIdx)
{
    if (selectedTrack < 0 || si < 0 || si >= (int)sections.size()) return;
    auto& ch = trackManager.getTrack(selectedTrack).getEffectChain();
    if (si >= (int)ch.size()) return;
    auto* rv = static_cast<ReverbAudioEffect*>(ch[si].get());
    const auto& p = reverbPresets[presetIdx];
    auto& s = *sections[si];

    rv->decay    = p.decay;
    rv->predelay = p.predelay;
    rv->width    = p.width;
    rv->mix      = p.mix;
    rv->damping  = p.damping;
    rv->updateParams();

    if (s.slDecay)    s.slDecay   ->setValue(p.decay,    juce::dontSendNotification);
    if (s.slPredelay) s.slPredelay->setValue(p.predelay, juce::dontSendNotification);
    if (s.slWidth)    s.slWidth   ->setValue(p.width,    juce::dontSendNotification);
    if (s.slMix)      s.slMix     ->setValue(p.mix,      juce::dontSendNotification);
    if (s.slDamping)  s.slDamping ->setValue(p.damping,  juce::dontSendNotification);
    repaint();
}

void DSPPanelComponent::applyEQPreset(int si, int presetIdx)
{
    if (selectedTrack < 0 || si < 0 || si >= (int)sections.size()) return;
    auto& ch = trackManager.getTrack(selectedTrack).getEffectChain();
    if (si >= (int)ch.size()) return;
    auto* eqFx = static_cast<EQAudioEffect*>(ch[si].get());
    const auto& p = eqPresets[presetIdx];
    auto& s = *sections[si];

    for (int bi = 0; bi < BiquadEQ::NUM_BANDS; ++bi)
    {
        const auto& bp = p.bands[bi];
        auto& band = eqFx->eq.bands[bi];
        band.type    = bp.type;
        band.enabled = bp.enabled;
        band.freq    = bp.freq;
        band.gain    = bp.gain;
        band.q       = bp.q;

        auto& b = s.bands[bi];
        bool hg = (band.type != EQBand::Type::HighPass && band.type != EQBand::Type::LowPass);

        if (b.btnType)  b.btnType->setButtonText(eqTypeName(band.type));
        if (b.btnEnable) {
            b.btnEnable->setToggleState(band.enabled, juce::dontSendNotification);
            b.btnEnable->setButtonText(band.enabled ? "ON" : "--");
        }
        if (b.slGain) {
            b.slGain->setValue(band.gain, juce::dontSendNotification);
            b.slGain->setEnabled(hg);
            b.slGain->setAlpha(hg ? 1.f : .35f);
        }
        if (b.lblGainVal) {
            float v = band.gain;
            b.lblGainVal->setText((v >= 0 ? "+" : "") + juce::String(v, 1),
                                   juce::dontSendNotification);
        }
        if (b.slQ) b.slQ->setValue(band.q, juce::dontSendNotification);
        if (b.lblFreq) {
            juce::String fStr = band.freq >= 1000.f
                ? juce::String(band.freq / 1000.f, 1) + "k"
                : juce::String((int)band.freq);
            b.lblFreq->setText(fStr, juce::dontSendNotification);
        }
        trackManager.notifyEQChanged(selectedTrack, eqFx, bi);
    }
    repaint();
}

void DSPPanelComponent::applyVCAPreset(int si, int presetIdx)
{
    if (selectedTrack < 0 || si < 0 || si >= (int)sections.size()) return;
    auto& ch = trackManager.getTrack(selectedTrack).getEffectChain();
    if (si >= (int)ch.size()) return;
    auto* vc = static_cast<VCACompAudioEffect*>(ch[si].get());
    const auto& p = vcaPresets[presetIdx];
    auto& s = *sections[si];

    vc->threshold = p.threshold;
    vc->ratio     = p.ratio;
    vc->attackMs  = p.attackMs;
    vc->releaseMs = p.releaseMs;

    if (s.slVcaThresh) s.slVcaThresh->setValue(p.threshold, juce::dontSendNotification);
    if (s.slVcaRatio)  s.slVcaRatio ->setValue(p.ratio,     juce::dontSendNotification);
    if (s.slVcaAtk)    s.slVcaAtk   ->setValue(p.attackMs,  juce::dontSendNotification);
    if (s.slVcaRel)    s.slVcaRel   ->setValue(p.releaseMs, juce::dontSendNotification);
    repaint();
}

void DSPPanelComponent::applyOptPreset(int si, int presetIdx)
{
    if (selectedTrack < 0 || si < 0 || si >= (int)sections.size()) return;
    auto& ch = trackManager.getTrack(selectedTrack).getEffectChain();
    if (si >= (int)ch.size()) return;
    auto* oc = static_cast<OpticalCompAudioEffect*>(ch[si].get());
    const auto& p = optPresets[presetIdx];
    auto& s = *sections[si];

    oc->peakReduce  = p.peakReduce;
    oc->inputGainDB = p.inputGainDB;

    if (s.slOptPeak)  s.slOptPeak ->setValue(p.peakReduce,  juce::dontSendNotification);
    if (s.slOptInput) s.slOptInput->setValue(p.inputGainDB, juce::dontSendNotification);
    repaint();
}

void DSPPanelComponent::rebuildUI()
{
    for(auto& s:sections) removeAllSectionChildren(*s);
    sections.clear();
    if(btnAddEffect){ contentArea.removeChildComponent(btnAddEffect.get()); btnAddEffect.reset(); }

    if(selectedTrack<0||selectedTrack>=trackManager.getNumTracks()) return;
    auto& chain=trackManager.getTrack(selectedTrack).getEffectChain();
    for(int i=0;i<(int)chain.size();++i){
        auto sec=std::make_unique<EffectSection>();
        sec->effectIdx=i; sec->type=chain[i]->effectType;
        buildSection(*sec,chain[i].get());
        sections.push_back(std::move(sec));
    }

    btnAddEffect=std::make_unique<juce::TextButton>("+ Add Effect");
    btnAddEffect->setColour(juce::TextButton::buttonColourId, Colors::bg3);
    btnAddEffect->setColour(juce::TextButton::textColourOffId,Colors::accent2);
    btnAddEffect->onClick=[this](){
        juce::PopupMenu menu;
        menu.addItem(1,"8-Band EQ");
        menu.addItem(2,"Reverb");
        menu.addItem(3,"Optical Comp  (LA-2A)");
        menu.addItem(4,"VCA Compressor");
        menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetComponent(btnAddEffect.get()),
            [this](int r){
                if(r==0||selectedTrack<0)return;
                AudioEffect::Type t;
                if(r==1)      t=AudioEffect::Type::EQ;
                else if(r==2) t=AudioEffect::Type::Reverb;
                else if(r==3) t=AudioEffect::Type::OpticalComp;
                else          t=AudioEffect::Type::VCAComp;
                trackManager.addEffect(selectedTrack,t);
            });
    };
    contentArea.addAndMakeVisible(*btnAddEffect);
}

void DSPPanelComponent::buildSection(EffectSection& s, AudioEffect* fx)
{
    int idx=s.effectIdx;

    s.btnBypass=std::make_unique<juce::TextButton>(fx->enabled?"ON":"OFF");
    s.btnBypass->setClickingTogglesState(true);
    s.btnBypass->setToggleState(fx->enabled,juce::dontSendNotification);
    s.btnBypass->setColour(juce::TextButton::buttonOnColourId,  Colors::accent2);
    s.btnBypass->setColour(juce::TextButton::textColourOnId,    juce::Colours::black);
    s.btnBypass->setColour(juce::TextButton::buttonColourId,    Colors::bg3);
    s.btnBypass->setColour(juce::TextButton::textColourOffId,   Colors::text3);
    s.btnBypass->onClick=[this,idx](){
        if(selectedTrack<0)return;
        auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
        if(idx>=(int)ch.size())return;
        ch[idx]->enabled=sections[idx]->btnBypass->getToggleState();
        sections[idx]->btnBypass->setButtonText(ch[idx]->enabled?"ON":"OFF");
        repaint();
    };
    contentArea.addAndMakeVisible(*s.btnBypass);

    s.btnRemove=std::make_unique<juce::TextButton>("x");
    s.btnRemove->setColour(juce::TextButton::buttonColourId,  Colors::bg3);
    s.btnRemove->setColour(juce::TextButton::textColourOffId, Colors::text3);
    s.btnRemove->onClick=[this,idx](){
        if(selectedTrack<0)return;
        trackManager.removeEffect(selectedTrack,idx);
        juce::MessageManager::callAsync([this](){
            scrollY=std::max(0,scrollY);
            rebuildUI();resized();repaint();
        });
    };
    contentArea.addAndMakeVisible(*s.btnRemove);

    if(fx->effectType==AudioEffect::Type::EQ)
        buildEQSection(s,static_cast<EQAudioEffect*>(fx));
    else if(fx->effectType==AudioEffect::Type::Reverb)
        buildReverbSection(s,static_cast<ReverbAudioEffect*>(fx));
    else if(fx->effectType==AudioEffect::Type::OpticalComp)
        buildOptSection(s,static_cast<OpticalCompAudioEffect*>(fx));
    else if(fx->effectType==AudioEffect::Type::VCAComp)
        buildVCASection(s,static_cast<VCACompAudioEffect*>(fx));
}

void DSPPanelComponent::autoEnableEQBand(int si, int bi, EQAudioEffect* eq)
{
    if (!eq || si < 0 || si >= (int)sections.size()) return;
    if (bi < 0 || bi >= BiquadEQ::NUM_BANDS) return;
    auto& bnd = eq->eq.bands[bi];
    if (bnd.enabled) return;
    bnd.enabled = true;
    auto& bu = sections[si]->bands[bi];
    if (bu.btnEnable) {
        bu.btnEnable->setToggleState(true, juce::dontSendNotification);
        bu.btnEnable->setButtonText("ON");
    }
}

void DSPPanelComponent::buildEQSection(EffectSection& s, EQAudioEffect* eqFx)
{
    int si=s.effectIdx;
    for(int i=0;i<BiquadEQ::NUM_BANDS;++i){
        auto& band=eqFx->eq.bands[i]; auto& b=s.bands[i];
        auto col=bandColor(i); int bi=i;

        b.btnEnable=std::make_unique<juce::TextButton>(band.enabled?"ON":"--");
        b.btnEnable->setClickingTogglesState(true);
        b.btnEnable->setToggleState(band.enabled,juce::dontSendNotification);
        b.btnEnable->setColour(juce::TextButton::buttonOnColourId,col.withAlpha(.8f));
        b.btnEnable->setColour(juce::TextButton::textColourOnId,  juce::Colours::black);
        b.btnEnable->setColour(juce::TextButton::buttonColourId,  Colors::bg3);
        b.btnEnable->setColour(juce::TextButton::textColourOffId, Colors::text3);
        b.btnEnable->onClick=[this,si,bi](){
            if(selectedTrack<0)return;
            auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
            if(si>=(int)ch.size())return;
            auto* eq=static_cast<EQAudioEffect*>(ch[si].get());
            eq->eq.bands[bi].enabled=sections[si]->bands[bi].btnEnable->getToggleState();
            sections[si]->bands[bi].btnEnable->setButtonText(eq->eq.bands[bi].enabled?"ON":"--");
            trackManager.notifyEQChanged(selectedTrack,eq,bi);repaint();
            markCustomPreset(si);
        };
        contentArea.addAndMakeVisible(*b.btnEnable);

        b.btnType=std::make_unique<juce::TextButton>(eqTypeName(band.type));
        b.btnType->setColour(juce::TextButton::buttonColourId, col.withAlpha(.25f));
        b.btnType->setColour(juce::TextButton::textColourOffId,col);
        b.btnType->onClick=[this,si,bi](){
            if(selectedTrack<0)return;
            auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
            if(si>=(int)ch.size())return;
            auto* eq=static_cast<EQAudioEffect*>(ch[si].get());
            auto& bnd=eq->eq.bands[bi];
            bnd.type=eqNextType(bnd.type);
            auto nc=bandColor(bi);
            sections[si]->bands[bi].btnType->setButtonText(eqTypeName(bnd.type));
            sections[si]->bands[bi].btnType->setColour(juce::TextButton::buttonColourId, nc.withAlpha(.25f));
            sections[si]->bands[bi].btnType->setColour(juce::TextButton::textColourOffId,nc);
            bool hg=(bnd.type!=EQBand::Type::HighPass&&bnd.type!=EQBand::Type::LowPass);
            sections[si]->bands[bi].slGain->setEnabled(hg);
            sections[si]->bands[bi].slGain->setAlpha(hg?1.f:.35f);
            autoEnableEQBand(si,bi,eq);
            trackManager.notifyEQChanged(selectedTrack,eq,bi);repaint();
            markCustomPreset(si);
        };
        contentArea.addAndMakeVisible(*b.btnType);

        bool hg=(band.type!=EQBand::Type::HighPass&&band.type!=EQBand::Type::LowPass);
        b.slGain=std::make_unique<juce::Slider>(juce::Slider::LinearVertical,juce::Slider::NoTextBox);
        b.slGain->setRange(-12,12); b.slGain->setValue(band.gain,juce::dontSendNotification);
        b.slGain->setColour(juce::Slider::trackColourId,      col.withAlpha(.5f));
        b.slGain->setColour(juce::Slider::thumbColourId,      col);
        b.slGain->setColour(juce::Slider::backgroundColourId, Colors::bg3);
        b.slGain->setEnabled(hg); b.slGain->setAlpha(hg?1.f:.35f);
        b.slGain->onValueChange=[this,si,bi](){
            if(selectedTrack<0)return;
            auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
            if(si>=(int)ch.size())return;
            auto* eq=static_cast<EQAudioEffect*>(ch[si].get());
            eq->eq.bands[bi].gain=(float)sections[si]->bands[bi].slGain->getValue();
            float v=eq->eq.bands[bi].gain;
            sections[si]->bands[bi].lblGainVal->setText((v>=0?"+":"")+juce::String(v,1),juce::dontSendNotification);
            autoEnableEQBand(si,bi,eq);
            trackManager.notifyEQChanged(selectedTrack,eq,bi);repaint();
            markCustomPreset(si);
        };
        contentArea.addAndMakeVisible(*b.slGain);

        float v=band.gain;
        b.lblGainVal=std::make_unique<juce::Label>("",(v>=0?"+":"")+juce::String(v,1));
        b.lblGainVal->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,9.f,juce::Font::plain)));
        b.lblGainVal->setColour(juce::Label::textColourId,col);
        b.lblGainVal->setJustificationType(juce::Justification::centred);
        contentArea.addAndMakeVisible(*b.lblGainVal);

        b.slQ=std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,juce::Slider::NoTextBox);
        b.slQ->setRange(0.1,10.0); b.slQ->setValue(band.q,juce::dontSendNotification);
        b.slQ->setColour(juce::Slider::trackColourId,Colors::accent3.withAlpha(.5f));
        b.slQ->setColour(juce::Slider::thumbColourId,Colors::accent3);
        b.slQ->setTooltip("Q: low=wide, high=narrow");
        b.slQ->onValueChange=[this,si,bi](){
            if(selectedTrack<0)return;
            auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
            if(si>=(int)ch.size())return;
            auto* eq=static_cast<EQAudioEffect*>(ch[si].get());
            eq->eq.bands[bi].q=(float)sections[si]->bands[bi].slQ->getValue();
            autoEnableEQBand(si,bi,eq);
            trackManager.notifyEQChanged(selectedTrack,eq,bi);repaint();
            markCustomPreset(si);
        };
        contentArea.addAndMakeVisible(*b.slQ);

        juce::String fStr=band.freq>=1000?juce::String(band.freq/1000.f,1)+"k":juce::String((int)band.freq);
        b.lblFreq=std::make_unique<juce::Label>("",fStr);
        b.lblFreq->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,10.f,juce::Font::bold)));
        b.lblFreq->setColour(juce::Label::textColourId,col);
        b.lblFreq->setColour(juce::Label::backgroundColourId,juce::Colours::transparentBlack);
        b.lblFreq->setColour(juce::Label::outlineWhenEditingColourId,col);
        b.lblFreq->setJustificationType(juce::Justification::centred);
        b.lblFreq->setEditable(false,true);
        b.lblFreq->setTooltip("Double-click to set frequency");
        b.lblFreq->onTextChange=[this,si,bi](){
            if(selectedTrack<0)return;
            auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
            if(si>=(int)ch.size())return;
            auto* eq=static_cast<EQAudioEffect*>(ch[si].get());
            auto raw=sections[si]->bands[bi].lblFreq->getText().toLowerCase().trim();
            float f=raw.endsWithChar('k')?raw.dropLastCharacters(1).getFloatValue()*1000.f:raw.getFloatValue();
            f=juce::jlimit(20.f,20000.f,f);
            eq->eq.bands[bi].freq=f;
            sections[si]->bands[bi].lblFreq->setText(
                f>=1000?juce::String(f/1000.f,1)+"k":juce::String((int)f),juce::dontSendNotification);
            autoEnableEQBand(si,bi,eq);
            trackManager.notifyEQChanged(selectedTrack,eq,bi);repaint();
            markCustomPreset(si);
        };
        contentArea.addAndMakeVisible(*b.lblFreq);
    }

    s.cmbPreset = std::make_unique<juce::ComboBox>();
    s.cmbPreset->setTextWhenNothingSelected("User");
    for (int p = 0; p < NUM_EQ_PRESETS; ++p)
        s.cmbPreset->addItem(juce::String::fromUTF8(eqPresets[p].name), p + 1);
    s.cmbPreset->setSelectedId(0, juce::dontSendNotification);
    s.cmbPreset->onChange = [this, si]() {
        int id = sections[si]->cmbPreset->getSelectedId();
        if (id >= 1) applyEQPreset(si, id - 1);
    };
    contentArea.addAndMakeVisible(*s.cmbPreset);
}

void DSPPanelComponent::buildReverbSection(EffectSection& s, ReverbAudioEffect* rv)
{
    int si=s.effectIdx;
    auto makeSlider=[&](std::unique_ptr<juce::Slider>& sl,std::unique_ptr<juce::Label>& lbl,
                         double mn,double mx,double val,const juce::String& name,
                         std::function<void()> onChange){
        sl=std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,juce::Slider::NoTextBox);
        sl->setRange(mn,mx); sl->setValue(val,juce::dontSendNotification);
        sl->setColour(juce::Slider::trackColourId,Colors::accent3.withAlpha(.6f));
        sl->setColour(juce::Slider::thumbColourId,Colors::accent3);
        sl->onValueChange=onChange; contentArea.addAndMakeVisible(*sl);
        lbl=std::make_unique<juce::Label>("",name);
        lbl->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,12.f,juce::Font::plain)));
        lbl->setColour(juce::Label::textColourId,Colors::text2);
        lbl->setJustificationType(juce::Justification::centredLeft);
        contentArea.addAndMakeVisible(*lbl);
    };
    auto getRV=[this,si]()->ReverbAudioEffect*{
        if(selectedTrack<0)return nullptr;
        auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
        return si<(int)ch.size()?static_cast<ReverbAudioEffect*>(ch[si].get()):nullptr;
    };
    makeSlider(s.slDecay,   s.lblDecay,   0,1,  rv->decay,   "Decay",
        [this,si,getRV](){auto*r=getRV();if(!r)return;r->decay=(float)sections[si]->slDecay->getValue();r->updateParams();repaint();markCustomPreset(si);});
    makeSlider(s.slPredelay,s.lblPredelay,0,200, rv->predelay,"Pre-dly",
        [this,si,getRV](){auto*r=getRV();if(!r)return;r->predelay=(float)sections[si]->slPredelay->getValue();r->updateParams();repaint();markCustomPreset(si);});
    makeSlider(s.slWidth,   s.lblWidth,   0,1,  rv->width,   "Width",
        [this,si,getRV](){auto*r=getRV();if(!r)return;r->width=(float)sections[si]->slWidth->getValue();r->updateParams();repaint();markCustomPreset(si);});
    makeSlider(s.slMix,     s.lblMix,     0,1,  rv->mix,     "Mix",
        [this,si,getRV](){auto*r=getRV();if(!r)return;r->mix=(float)sections[si]->slMix->getValue();r->updateParams();repaint();markCustomPreset(si);});
    makeSlider(s.slDamping, s.lblDamping, 0,1,  rv->damping, "Damping",
        [this,si,getRV](){auto*r=getRV();if(!r)return;r->damping=(float)sections[si]->slDamping->getValue();r->updateParams();repaint();markCustomPreset(si);});

    s.cmbPreset = std::make_unique<juce::ComboBox>();
    s.cmbPreset->setTextWhenNothingSelected("User");
    for (int p = 0; p < NUM_REVERB_PRESETS; ++p)
        s.cmbPreset->addItem(juce::String::fromUTF8(reverbPresets[p].name), p + 1);
    s.cmbPreset->setSelectedId(0, juce::dontSendNotification);
    s.cmbPreset->onChange = [this, si]() {
        int id = sections[si]->cmbPreset->getSelectedId();
        if (id >= 1) applyReverbPreset(si, id - 1);
    };
    contentArea.addAndMakeVisible(*s.cmbPreset);
}

void DSPPanelComponent::buildOptSection(EffectSection& s, OpticalCompAudioEffect* oc)
{
    int si=s.effectIdx;
    auto col=juce::Colour(0xFF8AE03A);
    auto makeSlider=[&](std::unique_ptr<juce::Slider>& sl,std::unique_ptr<juce::Label>& lbl,
                         double mn,double mx,double val,const juce::String& name,
                         std::function<void()> onChange){
        sl=std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,juce::Slider::NoTextBox);
        sl->setRange(mn,mx); sl->setValue(val,juce::dontSendNotification);
        sl->setColour(juce::Slider::trackColourId,col.withAlpha(.6f));
        sl->setColour(juce::Slider::thumbColourId,col);
        sl->onValueChange=onChange; contentArea.addAndMakeVisible(*sl);
        lbl=std::make_unique<juce::Label>("",name);
        lbl->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,12.f,juce::Font::plain)));
        lbl->setColour(juce::Label::textColourId,Colors::text2);
        lbl->setJustificationType(juce::Justification::centredLeft);
        contentArea.addAndMakeVisible(*lbl);
    };
    auto getOC=[this,si]()->OpticalCompAudioEffect*{
        if(selectedTrack<0)return nullptr;
        auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
        return si<(int)ch.size()?static_cast<OpticalCompAudioEffect*>(ch[si].get()):nullptr;
    };
    makeSlider(s.slOptInput,s.lblOptInput,-20,20,oc->inputGainDB,"Input Gain",
        [this,si,getOC](){auto*o=getOC();if(!o)return;o->inputGainDB=(float)sections[si]->slOptInput->getValue();markCustomPreset(si);});
    makeSlider(s.slOptPeak, s.lblOptPeak,  0, 1, oc->peakReduce, "Peak Reduce",
        [this,si,getOC](){auto*o=getOC();if(!o)return;o->peakReduce=(float)sections[si]->slOptPeak->getValue();markCustomPreset(si);});

    s.cmbPreset = std::make_unique<juce::ComboBox>();
    s.cmbPreset->setTextWhenNothingSelected("User");
    for (int p = 0; p < NUM_OPT_PRESETS; ++p)
        s.cmbPreset->addItem(juce::String::fromUTF8(optPresets[p].name), p + 1);
    s.cmbPreset->setSelectedId(0, juce::dontSendNotification);
    s.cmbPreset->onChange = [this, si]() {
        int id = sections[si]->cmbPreset->getSelectedId();
        if (id >= 1) applyOptPreset(si, id - 1);
    };
    contentArea.addAndMakeVisible(*s.cmbPreset);
}

void DSPPanelComponent::buildVCASection(EffectSection& s, VCACompAudioEffect* vc)
{
    int si=s.effectIdx;
    auto col=juce::Colour(0xFF3A9EE0);
    auto makeSlider=[&](std::unique_ptr<juce::Slider>& sl,std::unique_ptr<juce::Label>& lbl,
                         double mn,double mx,double val,const juce::String& name,
                         std::function<void()> onChange){
        sl=std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,juce::Slider::NoTextBox);
        sl->setRange(mn,mx); sl->setValue(val,juce::dontSendNotification);
        sl->setColour(juce::Slider::trackColourId,col.withAlpha(.6f));
        sl->setColour(juce::Slider::thumbColourId,col);
        sl->onValueChange=onChange; contentArea.addAndMakeVisible(*sl);
        lbl=std::make_unique<juce::Label>("",name);
        lbl->setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,12.f,juce::Font::plain)));
        lbl->setColour(juce::Label::textColourId,Colors::text2);
        lbl->setJustificationType(juce::Justification::centredLeft);
        contentArea.addAndMakeVisible(*lbl);
    };
    auto getVC=[this,si]()->VCACompAudioEffect*{
        if(selectedTrack<0)return nullptr;
        auto& ch=trackManager.getTrack(selectedTrack).getEffectChain();
        return si<(int)ch.size()?static_cast<VCACompAudioEffect*>(ch[si].get()):nullptr;
    };
    makeSlider(s.slVcaThresh,s.lblVcaThresh,-60,0,  vc->threshold,"Threshold",
        [this,si,getVC](){auto*v=getVC();if(!v)return;v->threshold=(float)sections[si]->slVcaThresh->getValue();markCustomPreset(si);});
    makeSlider(s.slVcaRatio, s.lblVcaRatio,  1, 20, vc->ratio,    "Ratio",
        [this,si,getVC](){auto*v=getVC();if(!v)return;v->ratio=(float)sections[si]->slVcaRatio->getValue();markCustomPreset(si);});
    makeSlider(s.slVcaAtk,   s.lblVcaAtk,  0.1,100, vc->attackMs, "Attack",
        [this,si,getVC](){auto*v=getVC();if(!v)return;v->attackMs=(float)sections[si]->slVcaAtk->getValue();markCustomPreset(si);});
    makeSlider(s.slVcaRel,   s.lblVcaRel,   10,1000,vc->releaseMs,"Release",
        [this,si,getVC](){auto*v=getVC();if(!v)return;v->releaseMs=(float)sections[si]->slVcaRel->getValue();markCustomPreset(si);});
    makeSlider(s.slVcaMakeup,s.lblVcaMakeup,  0, 24, vc->makeupDB, "Makeup",
        [this,si,getVC](){auto*v=getVC();if(!v)return;v->makeupDB=(float)sections[si]->slVcaMakeup->getValue();markCustomPreset(si);});

    s.btnVcaMode=std::make_unique<juce::TextButton>(vc->useRMS?"RMS":"PEAK");
    s.btnVcaMode->setClickingTogglesState(true);
    s.btnVcaMode->setToggleState(vc->useRMS,juce::dontSendNotification);
    s.btnVcaMode->setColour(juce::TextButton::buttonOnColourId, col);
    s.btnVcaMode->setColour(juce::TextButton::textColourOnId,   juce::Colours::black);
    s.btnVcaMode->setColour(juce::TextButton::buttonColourId,   Colors::bg3);
    s.btnVcaMode->setColour(juce::TextButton::textColourOffId,  Colors::text2);
    s.btnVcaMode->setTooltip("RMS = smoother, PEAK = faster");
    s.btnVcaMode->onClick=[this,si,getVC](){
        auto*v=getVC();if(!v)return;
        v->useRMS=sections[si]->btnVcaMode->getToggleState();
        sections[si]->btnVcaMode->setButtonText(v->useRMS?"RMS":"PEAK");
        markCustomPreset(si);
    };
    contentArea.addAndMakeVisible(*s.btnVcaMode);

    s.cmbPreset = std::make_unique<juce::ComboBox>();
    s.cmbPreset->setTextWhenNothingSelected("User");
    for (int p = 0; p < NUM_VCA_PRESETS; ++p)
        s.cmbPreset->addItem(juce::String::fromUTF8(vcaPresets[p].name), p + 1);
    s.cmbPreset->setSelectedId(0, juce::dontSendNotification);
    s.cmbPreset->onChange = [this, si]() {
        int id = sections[si]->cmbPreset->getSelectedId();
        if (id >= 1) applyVCAPreset(si, id - 1);
    };
    contentArea.addAndMakeVisible(*s.cmbPreset);
}

void DSPPanelComponent::layoutAll()
{
    if(selectedTrack<0||selectedTrack>=trackManager.getNumTracks()) return;
    auto& chain=trackManager.getTrack(selectedTrack).getEffectChain();

    int y = 4 - scrollY;

    for(int i=0;i<(int)sections.size()&&i<(int)chain.size();++i)
        y=layoutSection(*sections[i],chain[i].get(),y)+6;

    if(btnAddEffect) btnAddEffect->setBounds(PAD,y,contentArea.getWidth()-PAD*2,40);

    totalContentH=(y+28+4)+scrollY-4;

    int maxScroll=std::max(0,totalContentH-(getHeight()-HEADER_H));
    if(scrollY>maxScroll){
        scrollY=maxScroll;
        y=4-scrollY;
        for(int i=0;i<(int)sections.size()&&i<(int)chain.size();++i)
            y=layoutSection(*sections[i],chain[i].get(),y)+6;
        if(btnAddEffect) btnAddEffect->setBounds(PAD,y,contentArea.getWidth()-PAD*2,40);
    }
}

int DSPPanelComponent::layoutSection(EffectSection& s, AudioEffect* fx, int y0)
{
    const int W=contentArea.getWidth();
    if(s.btnBypass) s.btnBypass->setBounds(PAD,y0+4,46,16);
    if(s.btnRemove) s.btnRemove->setBounds(W-PAD-18,y0+4,18,16);
    if(s.cmbPreset) s.cmbPreset->setBounds(PAD,y0+SEC_HDR+2,W-PAD*2,PRESET_H-4);
    int y=y0+SEC_HDR+PRESET_H;
    if(fx->effectType==AudioEffect::Type::EQ)              y=layoutEQ(s,y);
    else if(fx->effectType==AudioEffect::Type::Reverb)     y=layoutReverb(s,y);
    else if(fx->effectType==AudioEffect::Type::OpticalComp)y=layoutComp(s,2,y);
    else if(fx->effectType==AudioEffect::Type::VCAComp)    y=layoutComp(s,6,y);
    return y;
}

int DSPPanelComponent::layoutEQ(EffectSection& s, int y0)
{
    const int W=contentArea.getWidth(), nb=BiquadEQ::NUM_BANDS, bW=(W-PAD*2)/nb;
    int y=y0+EQ_CURVE+2;
    for(int i=0;i<nb;++i){
        auto& b=s.bands[i]; int x=PAD+i*bW;
        if(b.btnEnable)  b.btnEnable ->setBounds(x+1,y,bW-2,14);
        if(b.btnType)    b.btnType   ->setBounds(x+1,y+15,bW-2,13);
        if(b.lblGainVal) b.lblGainVal->setBounds(x,y+29,bW,10);
        if(b.slGain)     b.slGain    ->setBounds(x+2,y+39,bW-4,60);
        if(b.slQ)        b.slQ       ->setBounds(x+1,y+100,bW-2,12);
        if(b.lblFreq)    b.lblFreq   ->setBounds(x,y+113,bW,16);
    }
    return y+130;
}

int DSPPanelComponent::layoutReverb(EffectSection& s, int y0)
{
    const int W=contentArea.getWidth(), LW=56, VW=36;
    int y=y0+58;
    struct Row{std::unique_ptr<juce::Slider>&sl;std::unique_ptr<juce::Label>&lbl;};
    std::vector<Row> rows={{s.slDecay,s.lblDecay},{s.slPredelay,s.lblPredelay},
                           {s.slWidth,s.lblWidth},{s.slMix,s.lblMix},{s.slDamping,s.lblDamping}};
    for(auto& r:rows){
        if(r.lbl) r.lbl->setBounds(PAD,y,LW,18);
        if(r.sl)  r.sl ->setBounds(PAD+LW+2,y,W-PAD*2-LW-2-VW,18);
        y+=20;
    }
    return y+4;
}

int DSPPanelComponent::layoutComp(EffectSection& s, int numRows, int y0)
{
    const int W=contentArea.getWidth(), LW=70, VW=36;
    int y=y0+GR_H+6;
    if(s.slOptInput){
        struct Row{std::unique_ptr<juce::Slider>&sl;std::unique_ptr<juce::Label>&lbl;};
        std::vector<Row> rows={{s.slOptInput,s.lblOptInput},{s.slOptPeak,s.lblOptPeak}};
        for(auto& r:rows){
            if(r.lbl) r.lbl->setBounds(PAD,y,LW,18);
            if(r.sl)  r.sl ->setBounds(PAD+LW+2,y,W-PAD*2-LW-2-VW,18);
            y+=22;
        }
    }
    if(s.slVcaThresh){
        struct Row{std::unique_ptr<juce::Slider>&sl;std::unique_ptr<juce::Label>&lbl;};
        std::vector<Row> rows={
            {s.slVcaThresh,s.lblVcaThresh},{s.slVcaRatio,s.lblVcaRatio},
            {s.slVcaAtk,s.lblVcaAtk},{s.slVcaRel,s.lblVcaRel},{s.slVcaMakeup,s.lblVcaMakeup}};
        for(auto& r:rows){
            if(r.lbl) r.lbl->setBounds(PAD,y,LW,18);
            if(r.sl)  r.sl ->setBounds(PAD+LW+2,y,W-PAD*2-LW-2-VW,18);
            y+=22;
        }
        if(s.btnVcaMode) s.btnVcaMode->setBounds(PAD,y,60,18);
        y+=22;
    }
    return y+4;
}

void DSPPanelComponent::resized()
{
    contentArea.setBounds(0, HEADER_H, getWidth(), getHeight()-HEADER_H);
    layoutAll();
}

void DSPPanelComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colors::bg1);
    g.setColour(Colors::border); g.drawLine(0,0,0,(float)getHeight(),1.f);

    // Шапка
    g.setColour(Colors::bg2); g.fillRect(0,0,getWidth(),HEADER_H);
    g.setColour(Colors::border); g.drawLine(0,HEADER_H,(float)getWidth(),HEADER_H,1.f);
    g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 16.f, juce::Font::bold)));

    if(selectedTrack<0||selectedTrack>=trackManager.getNumTracks()){
        g.setColour(Colors::text3);
        g.drawText("DSP — select a track",10,0,getWidth()-10,HEADER_H,juce::Justification::centredLeft);
        return;
    }

    g.setColour(Colors::text1);
    g.drawText("DSP: "+trackManager.getTrack(selectedTrack).name,
               10,0,getWidth()-10,HEADER_H,juce::Justification::centredLeft);

    int visibleH=getHeight()-HEADER_H;
    if(totalContentH>visibleH){
        float ratio=(float)visibleH/(float)totalContentH;
        float thumbH=std::max(20.f,ratio*(float)visibleH);
        float maxS=(float)std::max(1,totalContentH-visibleH);
        float thumbY=HEADER_H+(scrollY/maxS)*(visibleH-thumbH);
        g.setColour(Colors::bg4);
        g.fillRoundedRectangle(getWidth()-4.f,(float)HEADER_H,3.f,(float)visibleH,1.5f);
        g.setColour(Colors::text3);
        g.fillRoundedRectangle(getWidth()-4.f,thumbY,3.f,thumbH,1.5f);
    }

    if(selectedTrack<0||selectedTrack>=trackManager.getNumTracks()) return;
    auto& chain=trackManager.getTrack(selectedTrack).getEffectChain();

    if(chain.empty()){
        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 12.f, juce::Font::plain)));
        g.setColour(Colors::text3);
        g.drawText("No effects — click Add Effect",0,HEADER_H+20,getWidth(),20,juce::Justification::centred);
        return;
    }

    g.reduceClipRegion(0,HEADER_H,getWidth(),getHeight()-HEADER_H);

    int y=HEADER_H+4-scrollY;

    for(int i=0;i<(int)sections.size()&&i<(int)chain.size();++i){
        auto* fx=chain[i].get();
        int secH=SEC_HDR+PRESET_H;
        if(fx->effectType==AudioEffect::Type::EQ)              secH+=EQ_CURVE+2+130;
        else if(fx->effectType==AudioEffect::Type::Reverb)     secH+=58+20*5+4;
        else if(fx->effectType==AudioEffect::Type::OpticalComp)secH+=GR_H+6+22*2+4;
        else if(fx->effectType==AudioEffect::Type::VCAComp)    secH+=GR_H+6+22*5+22+4;

        g.setColour(Colors::bg2); g.fillRect(PAD/2,y,getWidth()-PAD,secH);
        g.setColour(fx->enabled?Colors::border:Colors::border.withAlpha(.4f));
        g.drawRect(PAD/2,y,getWidth()-PAD,secH,1);

        g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 13.f, juce::Font::bold)));
        g.setColour(fx->enabled?Colors::text1:Colors::text3);
        g.drawText(fx->getDisplayName(),PAD+50,y,getWidth()-PAD*2-70,SEC_HDR,juce::Justification::centred);

        int cY=y+SEC_HDR+PRESET_H;

        if(fx->effectType==AudioEffect::Type::EQ){
            auto* eq=static_cast<EQAudioEffect*>(fx);
            drawEQCurve(g,eq,juce::Rectangle<int>(PAD,cY,getWidth()-PAD*2,EQ_CURVE));
            int nb=BiquadEQ::NUM_BANDS,bW=(getWidth()-PAD*2)/nb;
            g.setColour(Colors::border);
            for(int b=1;b<nb;++b)
                g.drawVerticalLine(PAD+b*bW,(float)(cY+EQ_CURVE+2),(float)(y+secH));
            g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 7.f, juce::Font::plain)));
            g.setColour(Colors::text3);
            for(int b=0;b<nb;++b)
                g.drawText("Q",PAD+b*bW,cY+EQ_CURVE+2+100,bW,12,juce::Justification::centred);
        }

        if(fx->effectType==AudioEffect::Type::Reverb){
            auto* rv=static_cast<ReverbAudioEffect*>(fx);
            auto vis=juce::Rectangle<int>(PAD,cY,getWidth()-PAD*2,52);
            g.setColour(Colors::bg0); g.fillRect(vis);
            g.setColour(Colors::border); g.drawRect(vis,1);
            if(rv->enabled){
                const float vx=(float)vis.getX(),vy=(float)vis.getY();
                const float vw=(float)vis.getWidth(),vh=(float)vis.getHeight();
                float pdX=vx+vw*(rv->predelay/200.f);
                g.setColour(Colors::accent3.withAlpha(.3f));
                for(int px=(int)pdX;px<(int)(vx+vw);px+=4) g.drawVerticalLine(px,vy+4,vy+vh-4);
                juce::Path tail; tail.startNewSubPath(pdX,vy+vh/2);
                for(float px=pdX;px<vx+vw;px+=1.f){
                    float t=(px-pdX)/(vx+vw-pdX);
                    float amp=vh/2.f*std::exp(-t*(1.f+(1.f-rv->decay)*5.f))*rv->mix;
                    float sign=(std::fmod(px-pdX,8.f)<4.f)?1.f:-1.f;
                    tail.lineTo(px,vy+vh/2+sign*amp);
                }
                g.setColour(Colors::accent3.withAlpha(.7f));
                g.strokePath(tail,juce::PathStrokeType(1.2f));
            }
            const char* fmts[]={"%.2f","%.0fms","%.0f%%","%.0f%%","%.2f"};
            float vals[]={rv->decay,rv->predelay,rv->width*100,rv->mix*100,rv->damping};
            g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,11.f,juce::Font::plain)));
            g.setColour(Colors::accent3);
            for(int r=0;r<5;++r){
                char buf[32]; snprintf(buf,sizeof(buf),fmts[r],vals[r]);
                g.drawText(juce::String(buf),getWidth()-PAD-36,cY+58+r*20,34,18,juce::Justification::centredRight);
            }
        }

        if(fx->effectType==AudioEffect::Type::OpticalComp){
            auto* oc=static_cast<OpticalCompAudioEffect*>(fx);
            drawGRMeter(g,oc->grMeterDB.load(),juce::Rectangle<int>(PAD,cY,getWidth()-PAD*2,GR_H));
            g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,11.f,juce::Font::plain)));
            g.setColour(juce::Colour(0xFF8AE03A));
            g.drawText((oc->inputGainDB>=0?"+":"")+juce::String(oc->inputGainDB,1)+" dB",
                       getWidth()-PAD-44,cY+GR_H+6,42,18,juce::Justification::centredRight);
            g.drawText(juce::String((int)(oc->peakReduce*100))+"%",
                       getWidth()-PAD-44,cY+GR_H+6+22,42,18,juce::Justification::centredRight);
        }

        if(fx->effectType==AudioEffect::Type::VCAComp){
            auto* vc=static_cast<VCACompAudioEffect*>(fx);
            drawGRMeter(g,vc->grMeterDB.load(),juce::Rectangle<int>(PAD,cY,getWidth()-PAD*2,GR_H));
            g.setFont(juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME,11.f,juce::Font::plain)));
            g.setColour(juce::Colour(0xFF3A9EE0));
            const char* vcaFmts[]{"%.0f dB","%.1f:1","%.1f ms","%.0f ms","+%.1f dB"};
            float vcaVals[]={vc->threshold,vc->ratio,vc->attackMs,vc->releaseMs,vc->makeupDB};
            for(int r=0;r<5;++r){
                char buf[32]; snprintf(buf,sizeof(buf),vcaFmts[r],vcaVals[r]);
                g.drawText(juce::String(buf),getWidth()-PAD-52,cY+GR_H+6+r*22,50,18,juce::Justification::centredRight);
            }
        }

        y+=secH+6;
    }
}

void DSPPanelComponent::changeListenerCallback(juce::ChangeBroadcaster*){
    if(selectedTrack<0&&trackManager.getNumTracks()>0) selectedTrack=0;
    rebuildUI(); resized(); repaint();
}
