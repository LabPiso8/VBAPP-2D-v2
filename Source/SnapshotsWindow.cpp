#include "SnapshotsWindow.h"

//==============================================================================
SnapComponent::SnapComponent (MainComponent& parent) : owner (parent)
{
    setSize (700, 700);
    setLookAndFeel (&owner.getModernLook());

    for (auto* c : { &storebutton, &recallbutton, &deletebutton })
        addAndMakeVisible (c);

    addAndMakeVisible (snapnamebox);
    for (auto* t : { &speakercheck, &virtualcheck, &gaincheck, &midicheck, &configcheck })
    {
        t->setToggleState (true, juce::dontSendNotification);
        t->setColour (juce::ToggleButton::textColourId, Theme::text);
        t->setColour (juce::ToggleButton::tickColourId, Theme::accent);
        t->setColour (juce::ToggleButton::tickDisabledColourId, Theme::speakerOff);
        addAndMakeVisible (t);
    }

    snapnamebox.setTextToShowWhenEmpty ("Enter SnapShot name...", Theme::text.withAlpha (0.45f));
    snapnamebox.setColour (juce::TextEditor::backgroundColourId, Theme::background.brighter (0.08f));
    snapnamebox.setColour (juce::TextEditor::textColourId, Theme::text);
    snapnamebox.setColour (juce::TextEditor::outlineColourId, Theme::gridLines);
    snapnamebox.setColour (juce::TextEditor::focusedOutlineColourId, Theme::accent);
    snapnamebox.onReturnKey = [this] { saveSnapshot(); };

    deletebutton.setColour (juce::TextButton::buttonColourId, juce::Colours::rosybrown);
    storebutton.onClick  = [this] { saveSnapshot(); };
    recallbutton.onClick = [this] { recallSnapshot(); };
    deletebutton.onClick = [this] { deleteSnapshot(); };

    snapList.setRowHeight (34);
    snapList.setMultipleSelectionEnabled (false);
    snapList.setColour (juce::ListBox::backgroundColourId, Theme::background);
    snapList.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (snapList);

    statusLabel.setColour (juce::Label::textColourId, Theme::text.withAlpha (0.8f));
    statusLabel.setFont (juce::FontOptions (13.0f));
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (statusLabel);

    owner.snapshotManager.addChangeListener (this);
    snapList.updateContent();
    setStatus ("Ready. " + juce::String (owner.snapshotManager.size()) + " snapshot(s) loaded.");
}

SnapComponent::~SnapComponent()
{
    owner.snapshotManager.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

//==============================================================================
void SnapComponent::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    g.setColour (Theme::text);
    g.setFont (juce::FontOptions (30.0f));
    g.drawText ("SnAPPshots", titleBounds, juce::Justification::centredLeft);

    g.setColour (Theme::text.withAlpha (0.6f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Manage and restore systems states", subtitleBounds, juce::Justification::centredLeft);

    g.setColour (Theme::gridLines);
    g.drawLine ((float) titleBounds.getX(), (float) separatorY,
                (float) titleBounds.getRight(), (float) separatorY);

    g.setColour (Theme::text);
    g.setFont (juce::FontOptions (16.0f));
    g.drawText ("Data to include", includeLabelBounds, juce::Justification::centredLeft);
    g.drawText ("Saved snapshots", listLabelBounds, juce::Justification::centredLeft);

    g.setColour (Theme::gridLines);
    for (auto& cell : checkCells)
        g.drawRoundedRectangle (cell.toFloat(), 10.0f, 1.0f);
    g.drawRoundedRectangle (listBounds.toFloat(), 10.0f, 1.0f);
}

void SnapComponent::resized()
{
    auto area = getLocalBounds().reduced (20);

    titleBounds    = area.removeFromTop (44);
    subtitleBounds = area.removeFromTop (20);
    area.removeFromTop (6);
    separatorY = area.getY();
    area.removeFromTop (12);

    snapnamebox.setBounds (area.removeFromTop (28));
    area.removeFromTop (12);

    includeLabelBounds = area.removeFromTop (22);
    area.removeFromTop (4);

    const int rowH = 46, gap = 8;

    auto row1 = area.removeFromTop (rowH);  area.removeFromTop (gap);
    auto row2 = area.removeFromTop (rowH);  area.removeFromTop (gap);
    auto row3 = area.removeFromTop (rowH);  area.removeFromTop (12);

    auto left1  = row1.removeFromLeft (row1.getWidth() / 2 - gap / 2);  row1.removeFromLeft (gap);
    auto left2  = row2.removeFromLeft (row2.getWidth() / 2 - gap / 2);  row2.removeFromLeft (gap);

    checkCells[0] = left1;  checkCells[1] = row1;      // speakers | virtual
    checkCells[2] = left2;  checkCells[3] = row2;      // gains    | midi
    checkCells[4] = row3;                              // config file (ancho completo)

    speakercheck.setBounds (checkCells[0].reduced (10, 0));
    virtualcheck.setBounds (checkCells[1].reduced (10, 0));
    gaincheck   .setBounds (checkCells[2].reduced (10, 0));
    midicheck   .setBounds (checkCells[3].reduced (10, 0));
    configcheck .setBounds (checkCells[4].reduced (10, 0));

    // Zona inferior: botones y estado
    auto buttons = area.removeFromBottom (30);
    area.removeFromBottom (8);
    statusLabel.setBounds (area.removeFromBottom (22));
    area.removeFromBottom (10);

    const int bw = (buttons.getWidth() - 2 * 20) / 3;
    storebutton .setBounds (buttons.removeFromLeft (bw));  buttons.removeFromLeft (20);
    recallbutton.setBounds (buttons.removeFromLeft (bw));  buttons.removeFromLeft (20);
    deletebutton.setBounds (buttons);

    listLabelBounds = area.removeFromTop (22);
    area.removeFromTop (4);
    listBounds = area;
    snapList.setBounds (listBounds.reduced (2));
}

//==============================================================================
// ListBoxModel
int SnapComponent::getNumRows()
{
    return owner.snapshotManager.size();
}

juce::StringArray SnapComponent::describeCategories (const SnapshotData& s)
{
    const auto c = s.categories();
    juce::StringArray tags;
    if (c.speakerPositions)       tags.add ("SPK");
    if (c.virtualSourcePositions) tags.add ("VSRC");
    if (c.gains)                  tags.add ("GAINS");
    if (c.midiConfig)             tags.add ("MIDI");
    if (c.configFile)             tags.add ("CFG");
    return tags;
}

void SnapComponent::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    auto* s = owner.snapshotManager.get (row);
    if (s == nullptr)
        return;

    if (selected)
    {
        g.setColour (Theme::accent.withAlpha (0.25f));
        g.fillRect (0, 0, width, height);
    }

    g.setColour (selected ? Theme::accent : Theme::text);
    g.setFont (juce::FontOptions (15.0f));
    g.drawText (s->name, 12, 0, width / 2 - 12, height, juce::Justification::centredLeft, true);

    g.setColour (Theme::text.withAlpha (0.55f));
    g.setFont (juce::FontOptions (12.0f));
    const auto info = describeCategories (*s).joinIntoString (" · ")
                    + "   (" + juce::String (s->numSpeakers) + " spk / "
                    + juce::String (s->numVirtualSources) + " src)";
    g.drawText (info, width / 2, 0, width / 2 - 12, height, juce::Justification::centredRight, true);

    g.setColour (Theme::gridLines);
    g.drawHorizontalLine (height - 1, 0.0f, (float) width);
}

void SnapComponent::selectedRowsChanged (int)
{
    if (auto* s = owner.snapshotManager.get (snapList.getSelectedRow()))
        setStatus ("\"" + s->name + "\" contains: " + describeCategories (*s).joinIntoString (", "));
}

void SnapComponent::changeListenerCallback (juce::ChangeBroadcaster*)
{
    snapList.updateContent();
    snapList.repaint();
}

//==============================================================================
SnapshotCategories SnapComponent::getSelectedCategories() const
{
    SnapshotCategories c;
    c.speakerPositions       = speakercheck.getToggleState();
    c.virtualSourcePositions = virtualcheck.getToggleState();
    c.gains                  = gaincheck.getToggleState();
    c.midiConfig             = midicheck.getToggleState();
    c.configFile             = configcheck.getToggleState();
    return c;
}

void SnapComponent::setStatus (const juce::String& text, bool isError)
{
    statusLabel.setColour (juce::Label::textColourId,
                           isError ? juce::Colours::orange : Theme::text.withAlpha (0.8f));
    statusLabel.setText (text, juce::dontSendNotification);
}

void SnapComponent::showMessage (const juce::String& title, const juce::String& text)
{
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                            title, text, "OK", this);
}

//==============================================================================
void SnapComponent::saveSnapshot()
{
    const auto cats = getSelectedCategories();

    if (! cats.any())
    {
        showMessage ("Nothing to store",
                     "Select at least one category under \"Data to include\".");
        return;
    }

    if (cats.configFile && owner.MixConfigs.empty())
    {
        showMessage ("Configuration file",
                     "No configuration file is loaded yet. Load one in the Configuration tab "
                     "or untick \"Configuration file\".");
        return;
    }

    const auto typedName = snapnamebox.getText().trim();
    auto data = owner.captureSnapshot (typedName, cats);
    const auto finalName = owner.snapshotManager.add (std::move (data));

    snapnamebox.clear();
    snapList.updateContent();
    snapList.selectRow (owner.snapshotManager.size() - 1);

    if (! owner.snapshotManager.lastSaveSucceeded())
    {
        setStatus ("Stored in memory, but the file could not be written.", true);
        showMessage ("Snapshots file",
                     "Could not write:\n" + owner.snapshotManager.getFile().getFullPathName());
        return;
    }

    if (typedName.isNotEmpty() && finalName != typedName)
        setStatus ("Name already existed. Stored as \"" + finalName + "\".");
    else
        setStatus ("Stored \"" + finalName + "\".");
}

void SnapComponent::recallSnapshot()
{
    auto* snap = owner.snapshotManager.get (snapList.getSelectedRow());
    if (snap == nullptr)
    {
        showMessage ("No snapshot selected", "Select a snapshot from the list first.");
        return;
    }

    const auto cats = getSelectedCategories();
    if (! cats.any())
    {
        showMessage ("Nothing to recall",
                     "Select at least one category under \"Data to include\".");
        return;
    }

    const auto name = snap->name;
    const auto result = owner.recallSnapshot (*snap, cats);

    if (! result.ok)
    {
        setStatus ("Recall failed: " + result.error, true);
        showMessage ("Recall failed", result.error);
        return;
    }

    if (result.warnings.isEmpty())
    {
        setStatus ("Recalled \"" + name + "\".");
    }
    else
    {
        setStatus ("Recalled \"" + name + "\" with warnings.", true);
        showMessage ("Recalled with warnings", result.warnings.joinIntoString ("\n"));
    }
}

void SnapComponent::deleteSnapshot()
{
    auto* snap = owner.snapshotManager.get (snapList.getSelectedRow());
    if (snap == nullptr)
    {
        showMessage ("No snapshot selected", "Select a snapshot from the list first.");
        return;
    }

    const juce::String name = snap->name;

    auto* box = new juce::AlertWindow ("Delete snapshot",
                                       "Delete \"" + name + "\"? This cannot be undone.",
                                       juce::MessageBoxIconType::WarningIcon, this);
    box->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<SnapComponent> safeThis (this);

    box->enterModalState (true,
        juce::ModalCallbackFunction::create ([safeThis, name] (int result)
        {
            if (result != 1 || safeThis.getComponent() == nullptr)
                return;

            auto& mgr = safeThis->owner.snapshotManager;
            for (int i = 0; i < mgr.size(); ++i)
            {
                if (mgr.get (i)->name == name)
                {
                    mgr.remove (i);
                    break;
                }
            }

            safeThis->snapList.updateContent();
            safeThis->snapList.deselectAllRows();

            if (! mgr.lastSaveSucceeded())
                safeThis->setStatus ("Deleted from memory, but the file could not be written.", true);
            else
                safeThis->setStatus ("Deleted \"" + name + "\".");
        }),
        true);
}

//==============================================================================
SnapsWindow::SnapsWindow (MainComponent& owner)
    : DocumentWindow ("Snapshots", Theme::background, DocumentWindow::allButtons)
{
    setUsingNativeTitleBar (false);
    setContentOwned (new SnapComponent (owner), true);
    setResizable (true, true);
    setResizeLimits (560, 560, 1400, 1200);
    centreWithSize (getWidth(), getHeight());
    setVisible (true);
}

void SnapsWindow::closeButtonPressed()
{
    setVisible (false);
}
