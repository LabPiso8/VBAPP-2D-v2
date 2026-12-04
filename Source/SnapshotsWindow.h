#pragma once
#include "MainComponent.h"

//==============================================================================
// Contenido de la ventana de snapshots: lista, nombre, categorias y botones.
//  - Store : guarda el estado actual con las categorias marcadas.
//  - Recall: restaura el snapshot seleccionado, SOLO con las categorias marcadas
//            (y que el snapshot realmente contenga).
//  - Delete: borra el snapshot seleccionado completo (pide confirmacion).
class SnapComponent : public juce::Component,
                      private juce::ListBoxModel,
                      private juce::ChangeListener
{
public:
    explicit SnapComponent (MainComponent& parent);
    ~SnapComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    void saveSnapshot();
    void recallSnapshot();
    void deleteSnapshot();

private:
    // ListBoxModel
    int  getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected) override;
    void selectedRowsChanged (int lastRowSelected) override;

    // ChangeListener (avisa cuando cambia la lista del SnapshotManager)
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    SnapshotCategories getSelectedCategories() const;
    static juce::StringArray describeCategories (const SnapshotData& s);
    void setStatus (const juce::String& text, bool isError = false);
    void showMessage (const juce::String& title, const juce::String& text);

    MainComponent& owner;

    juce::TextButton storebutton  { "Store" };
    juce::TextButton recallbutton { "Recall" };
    juce::TextButton deletebutton { "Delete" };
    juce::TextEditor snapnamebox;
    juce::ToggleButton speakercheck { "Speaker positions" };
    juce::ToggleButton virtualcheck { "Virtual sources positions" };
    juce::ToggleButton gaincheck    { "Gains" };
    juce::ToggleButton midicheck    { "MIDI configuration" };
    juce::ToggleButton configcheck  { "Configuration file" };
    juce::ListBox      snapList     { "snapshots", this };
    juce::Label        statusLabel;

    // Rectangulos calculados en resized() y dibujados en paint()
    juce::Rectangle<int> titleBounds, subtitleBounds, includeLabelBounds, listLabelBounds, listBounds;
    juce::Rectangle<int> checkCells[5];
    int separatorY = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SnapComponent)
};

//==============================================================================
class SnapsWindow : public juce::DocumentWindow
{
public:
    explicit SnapsWindow (MainComponent& owner);
    void closeButtonPressed() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SnapsWindow)
};
