#include "TrackManager.h"

const juce::Colour TrackManager::trackColors[] = {
    juce::Colour(0xFF3A9EE0),juce::Colour(0xFFE0903A),
    juce::Colour(0xFF3AE0A0),juce::Colour(0xFFE05B3A),
    juce::Colour(0xFFA03AE0),
};

TrackManager::TrackManager() {
    formatManager.registerBasicFormats();
    audioDeviceManager.initialiseWithDefaultDevices(0, 2);
    audioSourcePlayer.setSource(&mixer);
    audioDeviceManager.addAudioCallback(&audioSourcePlayer);
    mixer.addInputSource(&metronome, false);
}
TrackManager::~TrackManager() {
    audioDeviceManager.closeAudioDevice();
    audioSourcePlayer.setSource(nullptr);
    audioDeviceManager.removeAudioCallback(&audioSourcePlayer);
    for (auto& t : tracks) for (auto& c : t->clips)
        if (c && c->transport) { c->transport->stop(); c->transport->setSource(nullptr); }
    mixer.removeInputSource(&metronome);
    for (auto& t : tracks) if (t && t->processor) mixer.removeInputSource(t->processor.get());
}

void TrackManager::addDefaultTracks() {
    tracks.clear();
    const char* n[] = { "Vocals Lead","Guitar Rhy","Bass","Drums","Keys / Pad" };
    for (int i = 0; i < 5; ++i) addTrack(n[i]);
}
void TrackManager::addTrack(const juce::String& name) {
    int idx = (int)tracks.size() % 5;
    auto t = std::make_unique<Track>(name, trackColors[idx]);
    mixer.addInputSource(t->processor.get(), false);
    tracks.push_back(std::move(t));
    sendChangeMessage();
}
void TrackManager::removeTrack(int idx) {
    if (idx < 0 || idx >= (int)tracks.size())return;
    auto& t = tracks[idx];
    for (auto& c : t->clips) if (c && c->pannedSource) t->processor->removeClipSource(c->pannedSource.get());
    mixer.removeInputSource(t->processor.get());
    tracks.erase(tracks.begin() + idx);
    sendChangeMessage();
}
void TrackManager::duplicateTrack(int ti) {
    if (ti < 0 || ti >= (int)tracks.size())return;
    const auto& src = tracks[ti];
    int ci = (int)tracks.size() % 5;
    auto nt = std::make_unique<Track>(src->name + " (copy)", trackColors[ci]);
    nt->volume = src->volume; nt->pan = src->pan; nt->muted = src->muted;
    for (auto& c : src->clips) {
        if (!c || !c->hasAudio || !c->audioFile.existsAsFile())continue;
        makeClip(*nt, c->audioFile, c->regionStart, c->clipOffset, c->clipLength);
        if (!nt->clips.empty()) {
            auto& nc = nt->clips.back();
            nc->clipVolume = c->clipVolume;
            nc->pannedSource->setGain(nt->volume * nc->clipVolume);
            nc->pannedSource->setPan(nt->pan);
        }
    }
    mixer.addInputSource(nt->processor.get(), false);
    tracks.insert(tracks.begin() + ti + 1, std::move(nt));
    updateCrossfades(ti + 1);
    sendChangeMessage();
}

void TrackManager::setVolume(int idx, float v) {
    if (idx < 0 || idx >= (int)tracks.size())return;
    tracks[idx]->volume = v;
    for (auto& c : tracks[idx]->clips) if (c && c->pannedSource) c->pannedSource->setGain(v * c->clipVolume);
}
void TrackManager::setPan(int idx, float p) {
    if (idx < 0 || idx >= (int)tracks.size())return;
    tracks[idx]->pan = p;
    for (auto& c : tracks[idx]->clips) if (c && c->pannedSource) c->pannedSource->setPan(p);
}
void TrackManager::setMute(int idx, bool m) {
    if (idx < 0 || idx >= (int)tracks.size())return;
    tracks[idx]->muted = m;
    tracks[idx]->processor->setMuted(m);
    if (m) for (auto& c : tracks[idx]->clips)
        if (c && c->transport && c->transport->isPlaying()) c->transport->stop();
    sendChangeMessage();
}
void TrackManager::setSolo(int idx, bool s) {
    if (idx < 0 || idx >= (int)tracks.size())return;
    tracks[idx]->soloed = s; sendChangeMessage();
}
void TrackManager::setMasterVolume(float v) { audioSourcePlayer.setGain(v); }
void TrackManager::setClipVolume(int ti, int ci, float v) {
    if (ti < 0 || ti >= (int)tracks.size())return;
    auto& t = tracks[ti]; if (ci < 0 || ci >= (int)t->clips.size())return;
    auto& c = t->clips[ci]; if (!c)return;
    c->clipVolume = v; if (c->pannedSource) c->pannedSource->setGain(t->volume * v);
}

void TrackManager::addEffect(int trackIdx, AudioEffect::Type type)
{
    if (trackIdx < 0 || trackIdx >= (int)tracks.size())return;
    std::unique_ptr<AudioEffect> fx;
    if (type == AudioEffect::Type::EQ)          fx = std::make_unique<EQAudioEffect>();
    else if (type == AudioEffect::Type::Reverb)       fx = std::make_unique<ReverbAudioEffect>();
    else if (type == AudioEffect::Type::OpticalComp)  fx = std::make_unique<OpticalCompAudioEffect>();
    else if (type == AudioEffect::Type::VCAComp)      fx = std::make_unique<VCACompAudioEffect>();
    else return;
    tracks[trackIdx]->processor->addEffect(std::move(fx));
    sendChangeMessage();
}

void TrackManager::removeEffect(int trackIdx, int effectIdx)
{
    if (trackIdx < 0 || trackIdx >= (int)tracks.size())return;
    tracks[trackIdx]->processor->removeEffect(effectIdx);
    sendChangeMessage();
}

void TrackManager::removeAllEffects(int trackIdx)
{
    if (trackIdx < 0 || trackIdx >= (int)tracks.size()) return;
    tracks[trackIdx]->processor->effectChain.clear();
    sendChangeMessage();
}

void TrackManager::setBypassAll(int trackIdx, bool bypass)
{
    if (trackIdx < 0 || trackIdx >= (int)tracks.size()) return;
    tracks[trackIdx]->setBypassAll(bypass);
}

bool TrackManager::isAllBypassed(int trackIdx) const
{
    if (trackIdx < 0 || trackIdx >= (int)tracks.size()) return false;
    return tracks[trackIdx]->isAllBypassed();
}

void TrackManager::notifyEQChanged(int trackIdx, EQAudioEffect* eqFx, int bandIdx)
{
    if (!eqFx)return;
    if (bandIdx >= 0) eqFx->eq.updateBand(bandIdx);
    else           eqFx->eq.updateAllCoeffs();
    eqFx->eq.reset();
}

void TrackManager::setMetronomeEnabled(bool e) { metronomeEnabled = e; metronome.setEnabled(e); }
void TrackManager::setMetronomeBPM(double b) { metronome.setBPM(b); }

void TrackManager::updateCrossfades(int ti) {
    if (ti < 0 || ti >= (int)tracks.size())return;
    auto& t = tracks[ti];
    for (auto& c : t->clips) { if (!c || !c->hasAudio)continue; c->fadeInSecs = 0; c->fadeOutSecs = 0; c->applyFades(); }
    std::vector<AudioClip*> s; for (auto& c : t->clips)if (c && c->hasAudio)s.push_back(c.get());
    std::sort(s.begin(), s.end(), [](AudioClip* a, AudioClip* b) {return a->regionStart < b->regionStart; });
    for (int i = 0; i + 1 < (int)s.size(); ++i) {
        double ov = (s[i]->regionStart + s[i]->getLength()) - s[i + 1]->regionStart;
        if (ov > 0.01) {
            double fl = std::min(ov, std::min(s[i]->getLength() * .5, s[i + 1]->getLength() * .5));
            s[i]->fadeOutSecs = fl; s[i + 1]->fadeInSecs = fl;
            s[i]->applyFades(); s[i + 1]->applyFades();
        }
    }
}
void TrackManager::updateAllCrossfades() { for (int i = 0; i < (int)tracks.size(); ++i)updateCrossfades(i); }

double TrackManager::getCurrentPosition()const {
    if (!isPlaying_)return playStartTime_;
    return playStartTime_ + (juce::Time::currentTimeMillis() - playStartReal_) / 1000.0;
}

void TrackManager::play(double pos) {
    playStartTime_ = pos; playStartReal_ = juce::Time::currentTimeMillis(); isPlaying_ = true;
    metronome.setPlaying(true); metronome.seek(pos); seek(pos);
}
void TrackManager::pause() {
    playStartTime_ = getCurrentPosition(); isPlaying_ = false; metronome.setPlaying(false);
    for (auto& t : tracks)for (auto& c : t->clips)if (c && c->transport)c->transport->stop();
}
void TrackManager::stop() {
    isPlaying_ = false; playStartTime_ = 0; metronome.setPlaying(false); metronome.seek(0);
    for (auto& t : tracks)for (auto& c : t->clips) {
        if (!c || !c->transport)continue; c->transport->stop(); c->transport->setPosition(c->clipOffset);
    }
}
void TrackManager::seek(double pos) {
    playStartTime_ = pos;
    if (isPlaying_) { playStartReal_ = juce::Time::currentTimeMillis(); metronome.seek(pos); }
    for (auto& t : tracks)for (auto& c : t->clips) {
        if (!c || !c->hasAudio)continue;
        double ce = c->regionStart + c->getLength();
        bool in = (pos >= c->regionStart && pos < ce);
        if (in) {
            double fp = c->clipOffset + (pos - c->regionStart);
            if (isPlaying_ && !t->muted) { c->transport->setPosition(fp); c->transport->start(); }
            else { c->transport->stop(); c->transport->setPosition(fp); }
        }
        else { c->transport->stop(); c->transport->setPosition(c->clipOffset); }
    }
}
void TrackManager::updateClips(double pos) {
    if (!isPlaying_)return;
    for (auto& t : tracks) {
        if (t->muted)continue;
        for (auto& c : t->clips) {
            if (!c || !c->hasAudio)continue;
            double ce = c->regionStart + c->getLength();
            bool sp = (pos >= c->regionStart && pos < ce), pl = c->transport->isPlaying();
            if (sp && !pl) { c->transport->setPosition(c->clipOffset + (pos - c->regionStart)); c->transport->start(); }
            else if (!sp && pl)c->transport->stop();
        }
    }
}

AudioClip* TrackManager::makeClip(Track& t, const juce::File& file,
    double rs, double co, double cl) {
    auto* rdr = formatManager.createReaderFor(file); if (!rdr)return nullptr;
    auto clip = std::make_unique<AudioClip>();
    clip->audioFile = file; clip->regionStart = rs; clip->clipOffset = co; clip->clipLength = cl;
    clip->clipVolume = 1; clip->hasAudio = true;
    clip->readerSource = std::make_unique<juce::AudioFormatReaderSource>(rdr, true);
    clip->transport->setSource(clip->readerSource.get(), 0, nullptr, rdr->sampleRate);
    clip->pannedSource->setPan(t.pan); clip->pannedSource->setGain(t.volume);
    clip->pannedSource->setClipInfo(co, -1);
    clip->thumbnail = std::make_unique<juce::AudioThumbnail>(512, formatManager, thumbCache);
    clip->thumbnail->setSource(new juce::FileInputSource(file));
    t.processor->addClipSource(clip->pannedSource.get());
    auto* raw = clip.get(); t.clips.push_back(std::move(clip)); return raw;
}
bool TrackManager::loadAudioFile(int ti, const juce::File& f, double rs, double co, double cl) {
    if (ti < 0 || ti >= (int)tracks.size() || !f.existsAsFile())return false;
    auto& t = tracks[ti]; if (!makeClip(*t, f, rs, co, cl))return false;
    t->name = f.getFileNameWithoutExtension(); updateCrossfades(ti); sendChangeMessage(); return true;
}
bool TrackManager::splitClip(int ti, int ci, double t) {
    if (ti < 0 || ti >= (int)tracks.size())return false;
    auto& tr = tracks[ti]; if (ci < 0 || ci >= (int)tr->clips.size())return false;
    auto& orig = tr->clips[ci]; if (!orig || !orig->hasAudio)return false;
    double so = t - orig->regionStart; const double MF = 0.1;
    if (so<MF || so>orig->getLength() - MF)return false;
    juce::File f = orig->audioFile;
    double ll = so, rr = t, ro = orig->clipOffset + so, rl = (orig->clipLength > 0) ? orig->clipLength - so : -1.0;
    float ov = orig->clipVolume;
    orig->clipLength = ll; orig->fadeOutSecs = 0; orig->applyFades();
    auto* rdr = formatManager.createReaderFor(f); if (!rdr) { sendChangeMessage(); return false; }
    auto right = std::make_unique<AudioClip>();
    right->audioFile = f; right->regionStart = rr; right->clipOffset = ro; right->clipLength = rl;
    right->clipVolume = ov; right->hasAudio = true;
    right->readerSource = std::make_unique<juce::AudioFormatReaderSource>(rdr, true);
    right->transport->setSource(right->readerSource.get(), 0, nullptr, rdr->sampleRate);
    right->pannedSource->setPan(tr->pan); right->pannedSource->setGain(tr->volume * ov);
    right->pannedSource->setClipInfo(ro, -1);
    right->thumbnail = std::make_unique<juce::AudioThumbnail>(512, formatManager, thumbCache);
    right->thumbnail->setSource(new juce::FileInputSource(f));
    tr->processor->addClipSource(right->pannedSource.get());
    tr->clips.insert(tr->clips.begin() + ci + 1, std::move(right));
    updateCrossfades(ti); sendChangeMessage(); return true;
}
void TrackManager::removeClip(int ti, int ci) {
    if (ti < 0 || ti >= (int)tracks.size())return;
    auto& t = tracks[ti]; if (ci < 0 || ci >= (int)t->clips.size())return;
    auto& c = t->clips[ci]; if (c && c->pannedSource)t->processor->removeClipSource(c->pannedSource.get());
    t->clips.erase(t->clips.begin() + ci); updateCrossfades(ti); sendChangeMessage();
}

void TrackManager::moveClip(int srcTrack, int srcClipIdx, int dstTrack, double newRegionStart)
{
    if (srcTrack == dstTrack)return;
    if (srcTrack < 0 || srcTrack >= (int)tracks.size())return;
    if (dstTrack < 0 || dstTrack >= (int)tracks.size())return;
    auto& src = tracks[srcTrack]; auto& dst = tracks[dstTrack];
    if (srcClipIdx < 0 || srcClipIdx >= (int)src->clips.size())return;

    auto& clip = src->clips[srcClipIdx];

    src->processor->removeClipSource(clip->pannedSource.get());

    clip->regionStart = newRegionStart;
    clip->pannedSource->setPan(dst->pan);
    clip->pannedSource->setGain(dst->volume * clip->clipVolume);

    dst->processor->addClipSource(clip->pannedSource.get());
    dst->clips.push_back(std::move(clip));
    src->clips.erase(src->clips.begin() + srcClipIdx);
    updateCrossfades(srcTrack); updateCrossfades(dstTrack);
    sendChangeMessage();
}

void TrackManager::duplicateClip(int trackIdx, int clipIdx)
{
    if (trackIdx < 0 || trackIdx >= (int)tracks.size()) return;
    auto& t = tracks[trackIdx];
    if (clipIdx < 0 || clipIdx >= (int)t->clips.size()) return;
    auto& orig = t->clips[clipIdx];
    if (!orig || !orig->hasAudio || !orig->audioFile.existsAsFile()) return;

    const juce::File  file = orig->audioFile;
    const double      newStart = orig->regionStart + orig->getLength();
    const double      clipOffset = orig->clipOffset;
    const double      clipLength = orig->clipLength;
    const float       clipVolume = orig->clipVolume;
    const double      fadeIn = orig->fadeInSecs;
    const double      fadeOut = orig->fadeOutSecs;

    auto* raw = makeClip(*t, file, newStart, clipOffset, clipLength);
    if (!raw) return;
    raw->clipVolume = clipVolume;
    raw->fadeInSecs = fadeIn;
    raw->fadeOutSecs = fadeOut;
    raw->pannedSource->setGain(t->volume * clipVolume);
    raw->applyFades();
    updateCrossfades(trackIdx);
    sendChangeMessage();
}

bool TrackManager::exportToWAV(const juce::File& file, double startSecs, double endSecs)
{

    if (startSecs < 0) startSecs = 0.0;
    if (endSecs <= startSecs) {
        for (auto& t : tracks)
            for (auto& c : t->clips)
                if (c && c->hasAudio)
                    endSecs = std::max(endSecs, c->regionStart + c->getLength());
        if (endSecs <= 0) return false;
    }

    const double sr = 44100.0;
    const int blockSize = 512;
    int totalSamples = (int)((endSecs - startSecs) * sr);
    if (totalSamples <= 0)return false;

    bool wasPlaying = isPlaying_;
    if (wasPlaying) pause();
    audioDeviceManager.closeAudioDevice();
    audioSourcePlayer.setSource(nullptr);

    metronome.setEnabled(false);
    mixer.prepareToPlay(blockSize, sr);

    isPlaying_ = true;
    playStartTime_ = startSecs;
    playStartReal_ = juce::Time::currentTimeMillis();
    metronome.setPlaying(false);
    for (auto& t : tracks)
        for (auto& c : t->clips) {
            if (!c || !c->hasAudio)continue;
            double clipEnd = c->regionStart + c->getLength();
            bool inRange = (startSecs >= c->regionStart && startSecs < clipEnd);
            if (inRange) {
                c->transport->setPosition(c->clipOffset + (startSecs - c->regionStart));
                c->transport->start();
            }
            else {
                c->transport->stop();
                c->transport->setPosition(c->clipOffset);
            }
        }

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wavFormat.createWriterFor(
            new juce::FileOutputStream(file),
            sr, 2, 24, {}, 0));

    bool ok = false;
    if (writer) {
        juce::AudioBuffer<float> buf(2, blockSize);
        for (int pos = 0; pos < totalSamples && writer; pos += blockSize) {
            int ns = std::min(blockSize, totalSamples - pos);
            buf.clear();
            juce::AudioSourceChannelInfo info(&buf, 0, ns);

            double currentSecs = startSecs + (double)pos / sr;
            updateClips(currentSecs);
            mixer.getNextAudioBlock(info);

            writer->writeFromAudioSampleBuffer(buf, 0, ns);
        }
        writer.reset(); 
        ok = true;
    }


    isPlaying_ = false;
    for (auto& t : tracks)
        for (auto& c : t->clips) {
            if (!c || !c->transport)continue;
            c->transport->stop();
            c->transport->setPosition(c->clipOffset);
        }
    audioDeviceManager.initialiseWithDefaultDevices(0, 2);
    audioSourcePlayer.setSource(&mixer);
    audioDeviceManager.addAudioCallback(&audioSourcePlayer);
    if (metronomeEnabled) metronome.setEnabled(true);

    return ok;
}
