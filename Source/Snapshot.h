#pragma once
#include <JuceHeader.h>

//==============================================================================
// Datos de los mixes de la consola (tabla cargada desde el CSV).
// Se movió aquí desde MainComponent.h para que los snapshots puedan guardarla.
struct MixConfig {
    int midiChannel = 1;                    // Canal MIDI
    juce::StringArray sysexMsgs;
    juce::String mixName;
    std::vector<uint16_t> channelValues;    // valor entero de cada canal (hex del CSV)
    juce::StringArray channelSysex;         // hex original de cada canal
    int totalMixes = 0;
    int totalChannels = 0;
};

//==============================================================================
// Categorias de datos que se guardan / restauran.
struct SnapshotCategories {
    bool speakerPositions       = true;
    bool virtualSourcePositions = true;
    bool gains                  = true;
    bool midiConfig             = true;
    bool configFile             = true;

    bool any() const { return speakerPositions || virtualSourcePositions
                           || gains || midiConfig || configFile; }
};

//==============================================================================
// Estado guardado en un snapshot.
// Convenciones:
//  - Los ángulos están en radianes, medidos con atan2(y, x) respecto al centro
//    de la vista (misma convención que usa VBAPImplementation).
//  - Las fuentes virtuales no están limitadas al círculo, por eso además del
//    ángulo se guarda su radio normalizado (distancia / radio del círculo).
//  - La tabla de mixes se guarda completa (no la ruta del CSV) para que el
//    snapshot funcione aunque la app se empaquete o se mueva de equipo.
struct SnapshotData {
    juce::String name;

    // Categorías incluidas
    bool includeSpeakerPositions       = true;
    bool includeVirtualSourcePositions = true;
    bool includeGains                  = true;
    bool includeMidiConfig             = true;
    bool includeConfigFile             = true;

    // Topología al momento de guardar (se usa para avisar en el recall)
    int numSpeakers = 0;
    int numVirtualSources = 0;

    // Posiciones
    std::vector<float> speakerAngles;
    std::vector<float> virtualSourceAngles;
    std::vector<float> virtualSourceRadii;

    // Ganancias [fuente virtual][altavoz], rango 0..1
    std::vector<std::vector<float>> gains;

    // MIDI
    int midiChannel = 1;
    juce::String midiInputDevice;
    juce::String midiOutputDevice;
    int midiConfigId = 0;           // id del ComboBox "Select MIDI Config"

    // Tabla de mixes
    std::vector<MixConfig> mixTable;

    // Categorias que este snapshot realmente contiene (con datos).
    SnapshotCategories categories() const;

    juce::var toVar() const;
    static bool fromVar (const juce::var& v, SnapshotData& out);
};

//==============================================================================
// Lista de snapshots + persistencia en JSON.
// Avisa con un ChangeBroadcaster cada vez que la lista cambia.
class SnapshotManager : public juce::ChangeBroadcaster
{
public:
    SnapshotManager();

    static juce::File getDefaultFile();

    bool load();    // llamar al abrir la app
    bool save();    // se llama sola tras add/remove
    bool lastSaveSucceeded() const { return lastSaveOk; }
    juce::File getFile() const     { return file; }

    int size() const                              { return (int) snapshots.size(); }
    const SnapshotData* get (int index) const;
    const std::vector<SnapshotData>& getAll() const { return snapshots; }

    // Añade el snapshot. Si el nombre está vacío o ya existe, lo autonumera.
    // Devuelve el nombre final con el que quedó guardado.
    juce::String add (SnapshotData snapshot);
    void remove (int index);

    juce::String makeUniqueName (const juce::String& wanted) const;

private:
    bool nameExists (const juce::String& name) const;

    std::vector<SnapshotData> snapshots;
    juce::File file;
    bool lastSaveOk = true;
};
