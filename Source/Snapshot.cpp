#include "Snapshot.h"

namespace
{
    juce::var floatsToVar (const std::vector<float>& values)
    {
        juce::Array<juce::var> arr;
        for (auto f : values)
            arr.add ((double) f);
        return arr;
    }

    std::vector<float> varToFloats (const juce::var& v)
    {
        std::vector<float> out;
        if (auto* arr = v.getArray())
            for (auto& e : *arr)
                out.push_back ((float) (double) e);
        return out;
    }

    // Reconstruye un MixConfig a partir de su tabla hexadecimal.
    MixConfig mixFromVar (const juce::var& v)
    {
        MixConfig mix;
        mix.mixName = v.getProperty ("name", "").toString();

        if (auto* arr = v.getProperty ("channels", juce::var()).getArray())
        {
            for (auto& e : *arr)
            {
                auto hex = e.toString();
                mix.channelSysex.add (hex);
                mix.channelValues.push_back (static_cast<uint16_t> (hex.getHexValue32()));
            }
        }
        mix.totalChannels = (int) mix.channelValues.size();
        mix.totalMixes = 16;
        return mix;
    }

    juce::var mixToVar (const MixConfig& mix)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", mix.mixName);

        juce::Array<juce::var> channels;
        for (auto& hex : mix.channelSysex)
            channels.add (hex);
        o->setProperty ("channels", channels);
        return juce::var (o);
    }
}

//==============================================================================
SnapshotCategories SnapshotData::categories() const
{
    SnapshotCategories c;
    c.speakerPositions       = includeSpeakerPositions       && ! speakerAngles.empty();
    c.virtualSourcePositions = includeVirtualSourcePositions && ! virtualSourceAngles.empty();
    c.gains                  = includeGains                  && ! gains.empty();
    c.midiConfig             = includeMidiConfig;
    c.configFile             = includeConfigFile             && ! mixTable.empty();
    return c;
}

juce::var SnapshotData::toVar() const
{
    auto* o = new juce::DynamicObject();

    o->setProperty ("name", name);

    o->setProperty ("includeSpeakerPositions", includeSpeakerPositions);
    o->setProperty ("includeVirtualSourcePositions", includeVirtualSourcePositions);
    o->setProperty ("includeGains", includeGains);
    o->setProperty ("includeMidiConfig", includeMidiConfig);
    o->setProperty ("includeConfigFile", includeConfigFile);

    o->setProperty ("numSpeakers", numSpeakers);
    o->setProperty ("numVirtualSources", numVirtualSources);

    o->setProperty ("speakerAngles", floatsToVar (speakerAngles));
    o->setProperty ("virtualSourceAngles", floatsToVar (virtualSourceAngles));
    o->setProperty ("virtualSourceRadii", floatsToVar (virtualSourceRadii));

    juce::Array<juce::var> gainRows;
    for (auto& row : gains)
        gainRows.add (floatsToVar (row));
    o->setProperty ("gains", gainRows);

    o->setProperty ("midiChannel", midiChannel);
    o->setProperty ("midiInputDevice", midiInputDevice);
    o->setProperty ("midiOutputDevice", midiOutputDevice);
    o->setProperty ("midiConfigId", midiConfigId);

    juce::Array<juce::var> mixes;
    for (auto& mix : mixTable)
        mixes.add (mixToVar (mix));
    o->setProperty ("mixTable", mixes);

    return juce::var (o);
}

bool SnapshotData::fromVar (const juce::var& v, SnapshotData& out)
{
    if (! v.isObject())
        return false;

    out = SnapshotData();
    out.name = v.getProperty ("name", "").toString();
    if (out.name.isEmpty())
        return false;

    out.includeSpeakerPositions       = (bool) v.getProperty ("includeSpeakerPositions", true);
    out.includeVirtualSourcePositions = (bool) v.getProperty ("includeVirtualSourcePositions", true);
    out.includeGains                  = (bool) v.getProperty ("includeGains", true);
    out.includeMidiConfig             = (bool) v.getProperty ("includeMidiConfig", true);
    out.includeConfigFile             = (bool) v.getProperty ("includeConfigFile", true);

    out.numSpeakers       = (int) v.getProperty ("numSpeakers", 0);
    out.numVirtualSources = (int) v.getProperty ("numVirtualSources", 0);

    out.speakerAngles       = varToFloats (v.getProperty ("speakerAngles", juce::var()));
    out.virtualSourceAngles = varToFloats (v.getProperty ("virtualSourceAngles", juce::var()));
    out.virtualSourceRadii  = varToFloats (v.getProperty ("virtualSourceRadii", juce::var()));

    if (auto* rows = v.getProperty ("gains", juce::var()).getArray())
        for (auto& row : *rows)
            out.gains.push_back (varToFloats (row));

    out.midiChannel      = (int) v.getProperty ("midiChannel", 1);
    out.midiInputDevice  = v.getProperty ("midiInputDevice", "").toString();
    out.midiOutputDevice = v.getProperty ("midiOutputDevice", "").toString();
    out.midiConfigId     = (int) v.getProperty ("midiConfigId", 0);

    if (auto* mixes = v.getProperty ("mixTable", juce::var()).getArray())
        for (auto& m : *mixes)
            out.mixTable.push_back (mixFromVar (m));

    return true;
}

//==============================================================================
SnapshotManager::SnapshotManager() : file (getDefaultFile()) {}

juce::File SnapshotManager::getDefaultFile()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");   // en macOS JUCE devuelve ~/Library
   #endif
    return base.getChildFile ("VBAPP").getChildFile ("snapshots.json");
}

bool SnapshotManager::load()
{
    snapshots.clear();

    if (! file.existsAsFile())
    {
        sendChangeMessage();
        return true;    // primera ejecución: no hay nada que cargar
    }

    auto parsed = juce::JSON::parse (file);
    bool ok = parsed.isObject();

    if (ok)
    {
        if (auto* arr = parsed.getProperty ("snapshots", juce::var()).getArray())
        {
            for (auto& item : *arr)
            {
                SnapshotData s;
                if (SnapshotData::fromVar (item, s))
                    snapshots.push_back (std::move (s));
            }
        }
    }
    else
    {
        // Archivo dañado: lo conservamos como respaldo para no perderlo al guardar.
        file.copyFileTo (file.withFileExtension ("corrupt.json"));
    }

    sendChangeMessage();
    return ok;
}

bool SnapshotManager::save()
{
    auto* root = new juce::DynamicObject();
    root->setProperty ("version", 1);

    juce::Array<juce::var> arr;
    for (auto& s : snapshots)
        arr.add (s.toVar());
    root->setProperty ("snapshots", arr);

    auto text = juce::JSON::toString (juce::var (root), false);

    file.getParentDirectory().createDirectory();

    // Escritura atómica: primero a un temporal y luego se reemplaza el archivo.
    juce::TemporaryFile temp (file);
    return temp.getFile().replaceWithText (text)
        && temp.overwriteTargetFileWithTemporary();
}

const SnapshotData* SnapshotManager::get (int index) const
{
    if (index < 0 || index >= (int) snapshots.size())
        return nullptr;
    return &snapshots[(size_t) index];
}

bool SnapshotManager::nameExists (const juce::String& name) const
{
    for (auto& s : snapshots)
        if (s.name.equalsIgnoreCase (name))
            return true;
    return false;
}

juce::String SnapshotManager::makeUniqueName (const juce::String& wanted) const
{
    auto base = wanted.trim();
    if (base.isEmpty())
        base = "Snapshot";

    // "Snapshot" vacío arranca en 1; un nombre propio libre se respeta tal cual.
    if (wanted.trim().isNotEmpty() && ! nameExists (base))
        return base;

    int n = wanted.trim().isEmpty() ? 1 : 2;
    while (nameExists (base + " " + juce::String (n)))
        ++n;

    return base + " " + juce::String (n);
}

juce::String SnapshotManager::add (SnapshotData snapshot)
{
    snapshot.name = makeUniqueName (snapshot.name);
    auto finalName = snapshot.name;

    snapshots.push_back (std::move (snapshot));
    lastSaveOk = save();
    sendChangeMessage();
    return finalName;
}

void SnapshotManager::remove (int index)
{
    if (index < 0 || index >= (int) snapshots.size())
        return;

    snapshots.erase (snapshots.begin() + index);
    lastSaveOk = save();
    sendChangeMessage();
}
