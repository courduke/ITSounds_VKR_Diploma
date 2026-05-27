#include "ProjectManager.h"

ProjectManager::ProjectManager(TrackManager& tm) : trackManager(tm) {}

void ProjectManager::newProject()
{
    state    = ProjectState();
    lastFile = juce::File();
    trackManager.addDefaultTracks();
    unsaved  = false;
}


static juce::var serializeEffectChain(TrackManager& tm, int trackIdx)
{
    juce::Array<juce::var> arr;
    auto& chain = tm.getTrack(trackIdx).getEffectChain();

    for (auto& fx : chain)
    {
        if (!fx) continue;
        auto* obj = new juce::DynamicObject();
        obj->setProperty("enabled", fx->enabled);

        if (fx->effectType == AudioEffect::Type::EQ)
        {
            obj->setProperty("fxType", "EQ");
            auto* eq = static_cast<EQAudioEffect*>(fx.get());
            juce::Array<juce::var> bands;
            for (auto& b : eq->eq.bands)
            {
                auto* bo = new juce::DynamicObject();
                bo->setProperty("type",    (int)b.type);
                bo->setProperty("enabled", b.enabled);
                bo->setProperty("freq",    b.freq);
                bo->setProperty("gain",    b.gain);
                bo->setProperty("q",       b.q);
                bands.add(juce::var(bo));
            }
            obj->setProperty("bands", bands);
        }
        else if (fx->effectType == AudioEffect::Type::Reverb)
        {
            obj->setProperty("fxType",    "Reverb");
            auto* rv = static_cast<ReverbAudioEffect*>(fx.get());
            obj->setProperty("decay",     rv->decay);
            obj->setProperty("predelay",  rv->predelay);
            obj->setProperty("width",     rv->width);
            obj->setProperty("mix",       rv->mix);
            obj->setProperty("damping",   rv->damping);
        }
        else if (fx->effectType == AudioEffect::Type::OpticalComp)
        {
            obj->setProperty("fxType",     "OpticalComp");
            auto* oc = static_cast<OpticalCompAudioEffect*>(fx.get());
            obj->setProperty("inputGain",  oc->inputGainDB);
            obj->setProperty("peakReduce", oc->peakReduce);
        }
        else if (fx->effectType == AudioEffect::Type::VCAComp)
        {
            obj->setProperty("fxType",    "VCAComp");
            auto* vc = static_cast<VCACompAudioEffect*>(fx.get());
            obj->setProperty("threshold", vc->threshold);
            obj->setProperty("ratio",     vc->ratio);
            obj->setProperty("attackMs",  vc->attackMs);
            obj->setProperty("releaseMs", vc->releaseMs);
            obj->setProperty("makeupDB",  vc->makeupDB);
            obj->setProperty("useRMS",    vc->useRMS);
        }
        arr.add(juce::var(obj));
    }
    return arr;
}

juce::var ProjectManager::serializeTrack(const Track& t, int trackIdx)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("name",   t.name);
    obj->setProperty("volume", t.volume);
    obj->setProperty("pan",    t.pan);
    obj->setProperty("muted",  t.muted);
    obj->setProperty("soloed", t.soloed);

    juce::Array<juce::var> clipsArr;
    for (auto& c : t.clips)
    {
        if (!c || !c->hasAudio) continue;
        auto* co = new juce::DynamicObject();
        co->setProperty("file",        c->audioFile.getFullPathName());
        co->setProperty("regionStart", c->regionStart);
        co->setProperty("clipOffset",  c->clipOffset);
        co->setProperty("clipLength",  c->clipLength);
        co->setProperty("clipVolume",  c->clipVolume);
        co->setProperty("fadeIn",      c->fadeInSecs);
        co->setProperty("fadeOut",     c->fadeOutSecs);
        clipsArr.add(juce::var(co));
    }
    obj->setProperty("clips", clipsArr);

    obj->setProperty("effectChain", serializeEffectChain(trackManager, trackIdx));

    return juce::var(obj);
}

bool ProjectManager::saveProject(const juce::File& file)
{
    auto* root = new juce::DynamicObject();
    root->setProperty("projectName", state.projectName);
    root->setProperty("bpm",         state.bpm);
    root->setProperty("timeSigNum",  state.timeSigNum);
    root->setProperty("timeSigDen",  state.timeSigDen);
    root->setProperty("sampleRate",  state.sampleRate);
    root->setProperty("bitDepth",    state.bitDepth);

    juce::Array<juce::var> tracksArr;
    for (int i = 0; i < trackManager.getNumTracks(); ++i)
        tracksArr.add(serializeTrack(trackManager.getTrack(i), i));
    root->setProperty("tracks", tracksArr);

    juce::String json = juce::JSON::toString(juce::var(root), true);
    if (!file.replaceWithText(json)) return false;

    lastFile = file;
    unsaved  = false;
    return true;
}

static void loadEffectChain(TrackManager& tm, int trackIdx, const juce::var& chainVar)
{
    auto* arr = chainVar.getArray();
    if (!arr) return;

    for (auto& fv : *arr)
    {
        auto* fobj = fv.getDynamicObject();
        if (!fobj) continue;

        juce::String fxType = fobj->getProperty("fxType").toString();
        bool enabled = (bool)fobj->getProperty("enabled");

        if (fxType == "EQ")
        {
            tm.addEffect(trackIdx, AudioEffect::Type::EQ);
            auto& chain = tm.getTrack(trackIdx).getEffectChain();
            auto* eq = static_cast<EQAudioEffect*>(chain.back().get());
            eq->enabled = enabled;
            if (auto* bands = fobj->getProperty("bands").getArray())
            {
                for (int bi = 0; bi < juce::jmin((int)bands->size(), BiquadEQ::NUM_BANDS); ++bi)
                {
                    auto* bo = (*bands)[bi].getDynamicObject();
                    if (!bo) continue;
                    auto& b   = eq->eq.bands[bi];
                    b.type    = (EQBand::Type)(int)bo->getProperty("type");
                    b.enabled = (bool) bo->getProperty("enabled");
                    b.freq    = (float)bo->getProperty("freq");
                    b.gain    = (float)bo->getProperty("gain");
                    b.q       = (float)bo->getProperty("q");
                }
            }
            tm.notifyEQChanged(trackIdx, eq);
        }
        else if (fxType == "Reverb")
        {
            tm.addEffect(trackIdx, AudioEffect::Type::Reverb);
            auto& chain = tm.getTrack(trackIdx).getEffectChain();
            auto* rv = static_cast<ReverbAudioEffect*>(chain.back().get());
            rv->enabled  = enabled;
            rv->decay    = (float)fobj->getProperty("decay");
            rv->predelay = (float)fobj->getProperty("predelay");
            rv->width    = (float)fobj->getProperty("width");
            rv->mix      = (float)fobj->getProperty("mix");
            rv->damping  = (float)fobj->getProperty("damping");
            rv->updateParams();
        }
        else if (fxType == "OpticalComp")
        {
            tm.addEffect(trackIdx, AudioEffect::Type::OpticalComp);
            auto& chain = tm.getTrack(trackIdx).getEffectChain();
            auto* oc = static_cast<OpticalCompAudioEffect*>(chain.back().get());
            oc->enabled     = enabled;
            oc->inputGainDB = (float)fobj->getProperty("inputGain");
            oc->peakReduce  = (float)fobj->getProperty("peakReduce");
        }
        else if (fxType == "VCAComp")
        {
            tm.addEffect(trackIdx, AudioEffect::Type::VCAComp);
            auto& chain = tm.getTrack(trackIdx).getEffectChain();
            auto* vc = static_cast<VCACompAudioEffect*>(chain.back().get());
            vc->enabled   = enabled;
            vc->threshold = (float)fobj->getProperty("threshold");
            vc->ratio     = (float)fobj->getProperty("ratio");
            vc->attackMs  = (float)fobj->getProperty("attackMs");
            vc->releaseMs = (float)fobj->getProperty("releaseMs");
            vc->makeupDB  = (float)fobj->getProperty("makeupDB");
            vc->useRMS    = (bool) fobj->getProperty("useRMS");
        }
    }
}

bool ProjectManager::loadProject(const juce::File& file)
{
    if (!file.existsAsFile()) return false;

    juce::var json;
    if (juce::JSON::parse(file.loadFileAsString(), json).failed()) return false;

    auto* root = json.getDynamicObject();
    if (!root) return false;

    state.projectName = root->getProperty("projectName").toString();
    state.bpm         = (double)root->getProperty("bpm");
    state.timeSigNum  = (int)root->getProperty("timeSigNum");
    state.timeSigDen  = (int)root->getProperty("timeSigDen");
    state.sampleRate  = (int)root->getProperty("sampleRate");
    state.bitDepth    = (int)root->getProperty("bitDepth");

    auto& tracksArr = *root->getProperty("tracks").getArray();

    while (trackManager.getNumTracks() > 0)
        trackManager.removeTrack(0);

    for (auto& tv : tracksArr)
    {
        auto* tobj = tv.getDynamicObject();
        if (!tobj) continue;

        juce::String name = tobj->getProperty("name").toString();
        trackManager.addTrack(name);
        int idx = trackManager.getNumTracks() - 1;
        auto& t = trackManager.getTrack(idx);

        t.volume = (float)tobj->getProperty("volume");
        t.pan    = (float)tobj->getProperty("pan");
        t.muted  = (bool) tobj->getProperty("muted");
        t.soloed = (bool) tobj->getProperty("soloed");

        if (auto* clipsArr = tobj->getProperty("clips").getArray())
        {
            for (auto& cv : *clipsArr)
            {
                auto* co = cv.getDynamicObject();
                if (!co) continue;
                juce::File audio(co->getProperty("file").toString());
                if (!audio.existsAsFile()) continue;

                double rs  = (double)co->getProperty("regionStart");
                double off = (double)co->getProperty("clipOffset");
                double len = (double)co->getProperty("clipLength");
                trackManager.loadAudioFile(idx, audio, rs, off, len);

                if (!t.clips.empty()) {
                    auto& c    = t.clips.back();
                    c->clipVolume  = (float) co->getProperty("clipVolume");
                    c->fadeInSecs  = (double)co->getProperty("fadeIn");
                    c->fadeOutSecs = (double)co->getProperty("fadeOut");
                    c->applyFades();
                }
            }
        }

        else
        {
            juce::File audio(tobj->getProperty("audioFile").toString());
            if (audio.existsAsFile())
                trackManager.loadAudioFile(idx, audio);
        }

        loadEffectChain(trackManager, idx, tobj->getProperty("effectChain"));
    }

    lastFile = file;
    unsaved  = false;
    return true;
}
