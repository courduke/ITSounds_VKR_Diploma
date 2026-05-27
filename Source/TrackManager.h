#pragma once
#include <JuceHeader.h>

struct DSPEffect
{
    enum class Type { EQ8, Compressor, Reverb };
    Type type = Type::EQ8; bool enabled = true;
    std::map<juce::String, float> params;
    juce::String typeName() const {
        switch(type){ case Type::EQ8: return "8-Band EQ";
                      case Type::Compressor: return "Compressor";
                      case Type::Reverb: return "Reverb"; }
        return "";
    }
};

struct BiquadFilter
{
    double b0=1,b1=0,b2=0,a1=0,a2=0;
    double x1[2]={},x2[2]={},y1[2]={},y2[2]={};
    void reset(){ for(int c=0;c<2;c++) x1[c]=x2[c]=y1[c]=y2[c]=0; }
    float process(float in, int ch){
        double y=b0*in+b1*x1[ch]+b2*x2[ch]-a1*y1[ch]-a2*y2[ch];
        x2[ch]=x1[ch]; x1[ch]=in; y2[ch]=y1[ch]; y1[ch]=y; return (float)y;
    }
};

struct EQBand
{
    enum class Type { HighPass, LowShelf, Peak, HighShelf, LowPass };
    Type   type    = Type::Peak;
    bool   enabled = true;
    float  freq    = 1000.0f;
    float  gain    = 0.0f;
    float  q       = 0.707f;
    BiquadFilter filter;

    void updateCoeffs(double sr)
    {
        const double w0   = 2.0*juce::MathConstants<double>::pi*freq/sr;
        const double cosW = std::cos(w0), sinW = std::sin(w0);
        const double alpha = sinW/(2.0*q);
        const double A    = std::pow(10.0, gain/40.0);
        double b0,b1,b2,a0,a1,a2;
        switch(type){
        case Type::HighPass:
            b0=(1+cosW)/2; b1=-(1+cosW); b2=(1+cosW)/2;
            a0=1+alpha; a1=-2*cosW; a2=1-alpha; break;
        case Type::LowPass:
            b0=(1-cosW)/2; b1=1-cosW; b2=(1-cosW)/2;
            a0=1+alpha; a1=-2*cosW; a2=1-alpha; break;
        case Type::LowShelf:
            b0=A*((A+1)-(A-1)*cosW+2*std::sqrt(A)*alpha);
            b1=2*A*((A-1)-(A+1)*cosW);
            b2=A*((A+1)-(A-1)*cosW-2*std::sqrt(A)*alpha);
            a0=(A+1)+(A-1)*cosW+2*std::sqrt(A)*alpha;
            a1=-2*((A-1)+(A+1)*cosW);
            a2=(A+1)+(A-1)*cosW-2*std::sqrt(A)*alpha; break;
        case Type::HighShelf:
            b0=A*((A+1)+(A-1)*cosW+2*std::sqrt(A)*alpha);
            b1=-2*A*((A-1)+(A+1)*cosW);
            b2=A*((A+1)+(A-1)*cosW-2*std::sqrt(A)*alpha);
            a0=(A+1)-(A-1)*cosW+2*std::sqrt(A)*alpha;
            a1=2*((A-1)-(A+1)*cosW);
            a2=(A+1)-(A-1)*cosW-2*std::sqrt(A)*alpha; break;
        default:
            b0=1+alpha*A; b1=-2*cosW; b2=1-alpha*A;
            a0=1+alpha/A; a1=-2*cosW; a2=1-alpha/A; break;
        }
        filter.b0=b0/a0; filter.b1=b1/a0; filter.b2=b2/a0;
        filter.a1=a1/a0; filter.a2=a2/a0;
    }
    float process(float in, int ch){ return enabled ? filter.process(in,ch) : in; }
};

struct BiquadEQ
{
    static const int NUM_BANDS = 8;
    EQBand bands[NUM_BANDS];
    double sampleRate = 44100.0;

    BiquadEQ(){
        bands[0]={EQBand::Type::HighPass, true,  20.0f,  0,0.707f};
        bands[1]={EQBand::Type::LowShelf, true, 100.0f,  0,0.707f};
        bands[2]={EQBand::Type::Peak,     true, 250.0f,  0,1.0f};
        bands[3]={EQBand::Type::Peak,     true, 800.0f,  0,1.0f};
        bands[4]={EQBand::Type::Peak,     true,2500.0f,  0,1.0f};
        bands[5]={EQBand::Type::Peak,     true,6000.0f,  0,1.0f};
        bands[6]={EQBand::Type::HighShelf,true,12000.0f, 0,0.707f};
        bands[7]={EQBand::Type::LowPass,  true,20000.0f, 0,0.707f};
        updateAllCoeffs();
    }
    void setSampleRate(double sr){ sampleRate=sr; updateAllCoeffs(); }
    void updateAllCoeffs(){ for(auto& b:bands) b.updateCoeffs(sampleRate); }
    void updateBand(int i){ if(i>=0&&i<NUM_BANDS) bands[i].updateCoeffs(sampleRate); }
    void reset(){ for(auto& b:bands) b.filter.reset(); }
    float process(float in, int ch){ float o=in; for(auto& b:bands) o=b.process(o,ch); return o; }
};


class SpectrumAnalyzer
{
public:
    static constexpr int FFT_ORDER = 10;
    static constexpr int FFT_SIZE  = 1 << FFT_ORDER;
    static constexpr int NUM_BINS  = FFT_SIZE / 2;

    SpectrumAnalyzer()
        : fft(FFT_ORDER)
        , window(FFT_SIZE, juce::dsp::WindowingFunction<float>::hann, false)
        , fifo(FFT_SIZE * 4)
    {
        fifoBuffer.fill(0.0f);
        fftData.fill(0.0f);
        smoothed.fill(-90.0f);
    }

    void prepare(float sr) { sampleRate = sr; }

    void pushSamples(const float* data, int num)
    {
        int s1, n1, s2, n2;
        fifo.prepareToWrite(num, s1, n1, s2, n2);
        if (n1 > 0) std::copy(data,      data + n1,      fifoBuffer.data() + s1);
        if (n2 > 0) std::copy(data + n1, data + n1 + n2, fifoBuffer.data() + s2);
        fifo.finishedWrite(n1 + n2);
    }

    void process()
    {
        while (fifo.getNumReady() >= FFT_SIZE)
        {
            int s1, n1, s2, n2;
            fifo.prepareToRead(FFT_SIZE, s1, n1, s2, n2);
            if (n1 > 0) std::copy(fifoBuffer.data() + s1, fifoBuffer.data() + s1 + n1, fftData.begin());
            if (n2 > 0) std::copy(fifoBuffer.data() + s2, fifoBuffer.data() + s2 + n2, fftData.begin() + n1);
            fifo.finishedRead(n1 + n2);

            window.multiplyWithWindowingTable(fftData.data(), (size_t)FFT_SIZE);
            std::fill(fftData.begin() + FFT_SIZE, fftData.end(), 0.0f);

            fft.performFrequencyOnlyForwardTransform(fftData.data());

            for (int i = 0; i < NUM_BINS; ++i)
            {
                float mag = fftData[i] * 2.0f / (float)FFT_SIZE;
                float db  = 20.0f * std::log10f(std::max(mag, 1e-10f));
                db = juce::jlimit(-90.0f, 0.0f, db);
                float coeff = (db > smoothed[i]) ? 0.35f : 0.88f;
                smoothed[i] = coeff * smoothed[i] + (1.0f - coeff) * db;
            }
        }
    }

    float getSampleRate()   const { return sampleRate; }
    float getBinDB(int bin) const { return smoothed[juce::jlimit(0, NUM_BINS - 1, bin)]; }

private:
    juce::dsp::FFT                      fft;
    juce::dsp::WindowingFunction<float> window;
    juce::AbstractFifo                  fifo;

    std::array<float, FFT_SIZE * 4> fifoBuffer {};
    std::array<float, FFT_SIZE * 2> fftData    {};
    std::array<float, NUM_BINS>     smoothed   {};

    float sampleRate = 44100.0f;

    JUCE_DECLARE_NON_COPYABLE(SpectrumAnalyzer)
};

class AudioEffect
{
public:
    enum class Type { EQ, Reverb, OpticalComp, VCAComp };

    bool enabled = true;
    Type effectType;

    explicit AudioEffect(Type t) : effectType(t) {}
    virtual ~AudioEffect() = default;

    virtual void prepareToPlay(double sampleRate, int blockSize) = 0;
    virtual void processBlock (float** channels, int numCh, int numSamples) = 0;
    virtual void reset() = 0;
    virtual juce::String getDisplayName() const = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEffect)
};

class EQAudioEffect : public AudioEffect
{
public:
    BiquadEQ         eq;
    SpectrumAnalyzer analyzer;

    EQAudioEffect() : AudioEffect(Type::EQ) {}

    void prepareToPlay(double sr, int) override
    {
        eq.setSampleRate(sr);
        analyzer.prepare((float)sr);
    }
    void reset() override { eq.reset(); }
    juce::String getDisplayName() const override { return "8-Band EQ"; }

    void processBlock(float** ch, int numCh, int numSamples) override
    {
        if (enabled)
            for (int i = 0; i < numSamples; ++i)
                for (int c = 0; c < numCh; ++c)
                    ch[c][i] = eq.process(ch[c][i], c);

        if (numCh >= 2)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                float s = (ch[0][i] + ch[1][i]) * 0.5f;
                analyzer.pushSamples(&s, 1);
            }
        }
        else if (numCh == 1)
        {
            analyzer.pushSamples(ch[0], numSamples);
        }
    }
};

class PreDelayLine
{
public:
    void setMaxSamples(int n) { buf.assign(n + 1, 0.0f); writePos = 0; }
    void setDelaySamples(int n) { delaySamples = juce::jmax(0, n); }
    float process(float in) {
        buf[writePos] = in;
        int r = (writePos - delaySamples + (int)buf.size()) % (int)buf.size();
        writePos = (writePos + 1) % (int)buf.size();
        return buf[r];
    }
    void reset() { std::fill(buf.begin(), buf.end(), 0.0f); writePos = 0; }
private:
    std::vector<float> buf;
    int writePos = 0, delaySamples = 0;
};

class ReverbAudioEffect : public AudioEffect
{
public:

    float decay    = 0.5f;
    float predelay = 10.0f;
    float width    = 0.8f;
    float mix      = 0.3f;
    float damping  = 0.5f;

    ReverbAudioEffect() : AudioEffect(Type::Reverb) {}

    void prepareToPlay(double sr, int blockSize) override
    {
        sampleRate = sr;
        int maxDelay = (int)(sr * 0.201);
        preDelayL.setMaxSamples(maxDelay);
        preDelayR.setMaxSamples(maxDelay);
        updateParams();
        reverb.reset();
    }

    void updateParams()
    {
        juce::Reverb::Parameters p;
        p.roomSize   = decay;
        p.damping    = damping;
        p.wetLevel   = mix;
        p.dryLevel   = 1.0f - mix * 0.5f;
        p.width      = width;
        p.freezeMode = 0.0f;
        reverb.setParameters(p);

        int delaySmp = (int)(predelay / 1000.0 * sampleRate);
        preDelayL.setDelaySamples(delaySmp);
        preDelayR.setDelaySamples(delaySmp);
    }

    void reset() override
    {
        reverb.reset();
        preDelayL.reset();
        preDelayR.reset();
    }

    juce::String getDisplayName() const override { return "Reverb"; }

    void processBlock(float** ch, int numCh, int numSamples) override
    {
        if (!enabled || numCh < 1) return;

        if (predelay > 0.5f)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                ch[0][i] = preDelayL.process(ch[0][i]);
                if (numCh >= 2) ch[1][i] = preDelayR.process(ch[1][i]);
            }
        }

        if (numCh >= 2)
            reverb.processStereo(ch[0], ch[1], numSamples);
        else
            reverb.processMono(ch[0], numSamples);
    }

private:
    juce::Reverb reverb;
    PreDelayLine preDelayL, preDelayR;
    double sampleRate = 44100.0;
};


class OpticalCompAudioEffect : public AudioEffect
{
public:
    float inputGainDB  = 0.0f;
    float peakReduce   = 0.5f;

    std::atomic<float> grMeterDB { 0.0f };

    OpticalCompAudioEffect() : AudioEffect(Type::OpticalComp) {}

    void prepareToPlay(double sr, int) override
    {
        sampleRate = sr;
        grSmooth = 0.0f;
    }
    void reset() override { grSmooth = 0.0f; grMeterDB.store(0.0f); }
    juce::String getDisplayName() const override { return "Optical (LA-2A)"; }

    void processBlock(float** ch, int numCh, int numSamples) override
    {
        if (!enabled || numCh < 1) return;

        const float inputLin = std::pow(10.0f, inputGainDB / 20.0f);

        const float threshDB = -40.0f * peakReduce;

        const float attackCoeff = std::exp(-1.0f / (0.010f * (float)sampleRate));

        float maxGR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {

            float peak = 0.0f;
            for (int c = 0; c < numCh; ++c)
                peak = std::max(peak, std::abs(ch[c][i] * inputLin));

            float peakDB = 20.0f * std::log10f(std::max(peak, 1e-10f));

            float targetGR = std::max(0.0f, (peakDB - threshDB) * peakReduce * 0.4f);

            float releaseCoeff = std::exp(-1.0f / ((0.05f + grSmooth * 0.4f) * (float)sampleRate));

            if (targetGR > grSmooth)
                grSmooth = attackCoeff  * grSmooth + (1.0f - attackCoeff)  * targetGR;
            else
                grSmooth = releaseCoeff * grSmooth + (1.0f - releaseCoeff) * targetGR;

            float gainLin = std::pow(10.0f, -grSmooth / 20.0f) * inputLin;
            maxGR = std::max(maxGR, grSmooth);

            for (int c = 0; c < numCh; ++c)
                ch[c][i] *= gainLin;
        }
        grMeterDB.store(maxGR);
    }

private:
    double sampleRate = 44100.0;
    float  grSmooth   = 0.0f;
};


class VCACompAudioEffect : public AudioEffect
{
public:
    float threshold = -18.0f;
    float ratio     =  4.0f;
    float attackMs  = 10.0f;
    float releaseMs = 100.0f;
    float makeupDB  =  0.0f;
    bool  useRMS    = true;

    std::atomic<float> grMeterDB { 0.0f };

    VCACompAudioEffect() : AudioEffect(Type::VCAComp) {}

    void prepareToPlay(double sr, int) override
    {
        sampleRate = sr;
        rmsEnv = 0.0f; grSmooth = 0.0f;
    }
    void reset() override { rmsEnv = 0.0f; grSmooth = 0.0f; grMeterDB.store(0.0f); }
    juce::String getDisplayName() const override { return "VCA Compressor"; }

    void processBlock(float** ch, int numCh, int numSamples) override
    {
        if (!enabled || numCh < 1) return;

        const float makeup       = std::pow(10.0f, makeupDB / 20.0f);
        const float attackCoeff  = std::exp(-1.0f / (attackMs  / 1000.0f * (float)sampleRate));
        const float releaseCoeff = std::exp(-1.0f / (releaseMs / 1000.0f * (float)sampleRate));

        const float rmsCoeff     = std::exp(-1.0f / (0.05f * (float)sampleRate));

        float maxGR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {

            float level = 0.0f;
            for (int c = 0; c < numCh; ++c)
                level = std::max(level, std::abs(ch[c][i]));

            if (useRMS)
            {
                rmsEnv = rmsCoeff * rmsEnv + (1.0f - rmsCoeff) * level * level;
                level  = std::sqrt(std::max(0.0f, rmsEnv));
            }

            float levelDB = 20.0f * std::log10f(std::max(level, 1e-10f));

            float targetGR = std::max(0.0f, (levelDB - threshold) * (1.0f - 1.0f / ratio));

            if (targetGR > grSmooth)
                grSmooth = attackCoeff  * grSmooth + (1.0f - attackCoeff)  * targetGR;
            else
                grSmooth = releaseCoeff * grSmooth + (1.0f - releaseCoeff) * targetGR;

            float gainLin = std::pow(10.0f, -grSmooth / 20.0f) * makeup;
            maxGR = std::max(maxGR, grSmooth);

            for (int c = 0; c < numCh; ++c)
                ch[c][i] *= gainLin;
        }
        grMeterDB.store(maxGR);
    }

private:
    double sampleRate = 44100.0;
    float  rmsEnv     = 0.0f;
    float  grSmooth   = 0.0f;
};

class PannedClipSource : public juce::AudioSource
{
public:
    PannedClipSource() = default;
    void setTransport(juce::AudioTransportSource* t) { transport = t; }
    void setPan (float p) { pan.store(p);  }
    void setGain(float g) { gain.store(g); }
    void setFadeIn  (double s) { fadeInSecs.store(s);  }
    void setFadeOut (double s) { fadeOutSecs.store(s); }
    void setClipInfo(double offset, double length)
        { clipOffset.store(offset); clipLength.store(length); }

    void prepareToPlay(int bs, double sr) override
        { sampleRate=sr; if(transport) transport->prepareToPlay(bs,sr); }
    void releaseResources() override
        { if(transport) transport->releaseResources(); }

    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override
    {
        if(!transport){info.clearActiveBufferRegion();return;}
        transport->getNextAudioBlock(info);
        double fp=transport->getCurrentPosition();
        double pic=fp-clipOffset.load(), cl=clipLength.load();
        double fi=fadeInSecs.load(), fo=fadeOutSecs.load();
        float fg=1.0f;
        if(fi>0.0&&pic<fi) fg*=(float)(pic/fi);
        if(fo>0.0&&cl>0.0){double tfe=cl-pic; if(tfe<fo) fg*=(float)(tfe/fo);}
        fg=juce::jlimit(0.0f,1.0f,fg);
        const float g=gain.load()*fg, p=pan.load();
        const int n=info.buffer->getNumChannels();
        if(n>=2){
            info.buffer->applyGain(0,info.startSample,info.numSamples,g*(p<=0?1.0f:1.0f-p));
            info.buffer->applyGain(1,info.startSample,info.numSamples,g*(p>=0?1.0f:1.0f+p));
        }else info.buffer->applyGain(info.startSample,info.numSamples,g);
    }
private:
    juce::AudioTransportSource* transport=nullptr;
    double sampleRate=44100.0;
    std::atomic<float>  pan{0},gain{1};
    std::atomic<double> fadeInSecs{0},fadeOutSecs{0},clipOffset{0},clipLength{-1};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PannedClipSource)
};

class MetronomeSource : public juce::AudioSource
{
public:
    MetronomeSource() = default;
    void setBPM(double b){bpm.store(b);} void setEnabled(bool e){enabled.store(e);}
    void setPlaying(bool p){playing.store(p);} void seek(double s){phase.store(s);}
    void prepareToPlay(int,double sr)override{sampleRate=sr;}
    void releaseResources()override{}
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info)override{
        if(!enabled.load()||!playing.load()){info.clearActiveBufferRegion();return;}
        const double spb=60.0/juce::jmax(1.0,bpm.load()),invSR=1.0/sampleRate;
        double p=phase.load(); auto* buf=info.buffer;
        for(int i=0;i<info.numSamples;++i){
            double pib=std::fmod(p,spb); float s=0;
            const double cd=0.008;
            if(pib<cd){
                bool str=std::fmod(p,spb*4.0)<spb*0.5;
                float fr=str?1200.f:800.f,am=str?.4f:.25f,en=(float)(1-pib/cd);
                s=am*en*std::sin(2.f*juce::MathConstants<float>::pi*fr*(float)pib);
            }
            for(int ch=0;ch<buf->getNumChannels();++ch) buf->setSample(ch,info.startSample+i,s);
            p+=invSR;
        }
        phase.store(p);
    }
private:
    double sampleRate=44100.0;
    std::atomic<double>bpm{120},phase{0};
    std::atomic<bool>enabled{false},playing{false};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MetronomeSource)
};

struct AudioClip
{
    juce::File audioFile;
    double regionStart=0,clipOffset=0,clipLength=-1;
    float  clipVolume=1; double fadeInSecs=0,fadeOutSecs=0;
    bool   hasAudio=false;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    std::unique_ptr<juce::AudioTransportSource>    transport;
    std::unique_ptr<PannedClipSource>              pannedSource;
    std::unique_ptr<juce::AudioThumbnail>          thumbnail;

    AudioClip():transport(std::make_unique<juce::AudioTransportSource>()),
                pannedSource(std::make_unique<PannedClipSource>())
        { pannedSource->setTransport(transport.get()); }
    AudioClip(const AudioClip&)=delete; AudioClip& operator=(const AudioClip&)=delete;
    AudioClip(AudioClip&&)=default; AudioClip& operator=(AudioClip&&)=default;

    double getLength()const{
        if(!hasAudio||!transport)return 0;
        double fa=transport->getLengthInSeconds()-clipOffset;
        if(clipLength>0)return std::min(clipLength,fa); return std::max(0.0,fa);
    }
    void applyFades(){
        if(pannedSource){
            pannedSource->setFadeIn(fadeInSecs); pannedSource->setFadeOut(fadeOutSecs);
            pannedSource->setClipInfo(clipOffset,getLength());
        }
    }
};

class TrackProcessor : public juce::AudioSource
{
public:
    TrackProcessor() = default;

    void addClipSource   (PannedClipSource* s){clipMixer.addInputSource(s,false);}
    void removeClipSource(PannedClipSource* s){clipMixer.removeInputSource(s);}

    std::vector<std::unique_ptr<AudioEffect>> effectChain;

    void addEffect(std::unique_ptr<AudioEffect> fx)
    {
        if(prepared) fx->prepareToPlay(sampleRate, blockSize);
        effectChain.push_back(std::move(fx));
    }

    void removeEffect(int idx)
    {
        if(idx>=0 && idx<(int)effectChain.size())
            effectChain.erase(effectChain.begin()+idx);
    }

    void setBypassAll(bool b)         { bypassAll.store(b); }
    bool isBypassAllEnabled() const   { return bypassAll.load(); }

    void setMuted(bool m){muted.store(m);}

    void prepareToPlay(int bs, double sr) override
    {
        sampleRate=sr; blockSize=bs; prepared=true;
        tempBuf.setSize(2,bs);
        clipMixer.prepareToPlay(bs,sr);
        for(auto& fx:effectChain) fx->prepareToPlay(sr,bs);
    }
    void releaseResources() override { clipMixer.releaseResources(); }

    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override
    {
        if(muted.load()){info.clearActiveBufferRegion();return;}
        const int nc=info.buffer->getNumChannels(), ns=info.numSamples;
        if(nc<=0||ns<=0){info.clearActiveBufferRegion();return;}

        tempBuf.setSize(nc,ns,false,true,false);
        tempBuf.clear();
        juce::AudioSourceChannelInfo ti(&tempBuf,0,ns);
        clipMixer.getNextAudioBlock(ti);

        float* channels[2]={nullptr,nullptr};
        for(int c=0;c<std::min(nc,2);++c) channels[c]=tempBuf.getWritePointer(c);
        if (!bypassAll.load())
            for(auto& fx:effectChain)
                if(fx && fx->enabled)
                    fx->processBlock(channels,std::min(nc,2),ns);

        for(int c=0;c<nc;++c)
            info.buffer->copyFrom(c,info.startSample,tempBuf,c,0,ns);
    }

private:
    juce::MixerAudioSource clipMixer;
    juce::AudioSampleBuffer tempBuf;
    double sampleRate=44100.0;
    int    blockSize=512;
    bool   prepared=false;
    std::atomic<bool> muted{false};
    std::atomic<bool> bypassAll{false};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackProcessor)
};

struct Track
{
    std::vector<std::unique_ptr<AudioClip>> clips;
    std::unique_ptr<TrackProcessor> processor;

    juce::String name;
    float volume=0.8f, pan=0.0f;
    bool  muted=false, soloed=false;
    juce::Colour color;
    std::vector<DSPEffect> effects;

    Track(const juce::String& n, juce::Colour c)
        : name(n),color(c),processor(std::make_unique<TrackProcessor>()){}

    bool hasAudio()const{for(auto& c:clips)if(c&&c->hasAudio)return true;return false;}

    std::vector<std::unique_ptr<AudioEffect>>& getEffectChain()
        { return processor->effectChain; }

    void setBypassAll(bool b)    { processor->setBypassAll(b); }
    bool isAllBypassed() const   { return processor->isBypassAllEnabled(); }
};

class TrackManager : public juce::ChangeBroadcaster
{
public:
    TrackManager(); ~TrackManager() override;

    void addDefaultTracks();
    int    getNumTracks()const{return(int)tracks.size();}
    Track& getTrack(int i){return*tracks[i];}
    const Track& getTrack(int i)const{return*tracks[i];}

    void addTrack(const juce::String& name);
    void removeTrack(int idx);
    void duplicateTrack(int idx);

    void setVolume(int idx,float v);
    void setPan(int idx,float p);
    void setMute(int idx,bool m);
    void setSolo(int idx,bool s);
    void setClipVolume(int ti,int ci,float v);

    void addEffect       (int trackIdx, AudioEffect::Type type);
    void removeEffect    (int trackIdx, int effectIdx);
    void removeAllEffects(int trackIdx);
    void setBypassAll    (int trackIdx, bool bypass);
    bool isAllBypassed   (int trackIdx) const;

    void notifyEQChanged(int trackIdx, EQAudioEffect* eq, int bandIdx=-1);

    void play(double pos=0); void pause(); void stop();
    void seek(double pos); void updateClips(double pos);
    double getCurrentPosition()const;
    bool isPlaying()const{return isPlaying_;}
    void setMasterVolume(float v);

    void setMetronomeEnabled(bool e);
    void setMetronomeBPM(double bpm);

    void updateCrossfades(int ti);
    void updateAllCrossfades();

    bool loadAudioFile(int ti,const juce::File& f,
                       double rs=0,double co=0,double cl=-1);
    bool splitClip(int ti,int ci,double t);
    void removeClip(int ti,int ci);
    void moveClip(int srcTrack,int srcClipIdx,int dstTrack,double newRegionStart);
    void duplicateClip(int trackIdx, int clipIdx);

    bool exportToWAV(const juce::File& file,double startSecs=-1,double endSecs=-1);

    juce::AudioFormatManager&  getFormatManager(){return formatManager;}
    juce::AudioThumbnailCache& getThumbnailCache(){return thumbCache;}

private:
    std::vector<std::unique_ptr<Track>> tracks;
    juce::AudioFormatManager  formatManager;
    juce::AudioThumbnailCache thumbCache{512};
    juce::AudioDeviceManager  audioDeviceManager;
    juce::AudioSourcePlayer   audioSourcePlayer;
    juce::MixerAudioSource    mixer;
    MetronomeSource metronome;
    bool metronomeEnabled=false;
    bool isPlaying_=false;
    double playStartTime_=0; juce::int64 playStartReal_=0;
    static const juce::Colour trackColors[];
    AudioClip* makeClip(Track&,const juce::File&,double,double,double);
};
