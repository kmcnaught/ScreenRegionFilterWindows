#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>

#define NUM_SAVED_RECTS 10

// Number of tint levels: 0=off, 1-3=warm (light..strong), 4=sepia
#define NUM_TINT_LEVELS 5

// Single saved rectangle entry
struct SavedRectEntry {
    RECT rect;
    bool inversionEnabled;
    bool grayscaleEnabled;
    int grayLevel;      // Legacy brightness index (0=100%, 1=80%, 2=60%, 3=40%), kept for older versions
    int brightness;     // Brightness in percent (10-100), v1.0.6a and later
    int tintLevel;      // 0=off, 1-3=warm, 4=sepia, v1.0.6a and later
    bool isValid;

    SavedRectEntry() : inversionEnabled(false), grayscaleEnabled(false), grayLevel(0),
                       brightness(100), tintLevel(0), isValid(false) {
        memset(&rect, 0, sizeof(RECT));
    }
};

// Returns the full path of a settings file (shortcuts.txt, saved_rects.txt).
// Portable behaviour: the folder of the executable is used when it is writable,
// otherwise %LOCALAPPDATA%\ScreenRegionFilter. Settings found in the current
// working directory (behaviour before v1.0.6a) are copied over once.
std::wstring GetSettingsFilePath(const wchar_t* fileName);

// Converts a brightness percentage to the legacy 0-3 index and back
int BrightnessToLegacyLevel(int brightness);
int LegacyLevelToBrightness(int grayLevel);

// Robust saved rectangles manager
class SavedRectanglesManager {
private:
    static const wchar_t* RECTS_FILE;
    SavedRectEntry entries[NUM_SAVED_RECTS];

    // Parse a single line from the file
    bool ParseLine(const std::string& line, int& slot, SavedRectEntry& entry);

public:
    SavedRectanglesManager();

    // Load all rectangles from file
    bool Load();

    // Save all rectangles to file
    bool Save();

    // Get a specific entry
    const SavedRectEntry& GetEntry(int slot) const;

    // Set a specific entry
    void SetEntry(int slot, const SavedRectEntry& entry);

    // Check if a slot is valid
    bool IsValid(int slot) const;

    // Save current state to file, preserving entries from other instances
    bool SavePreservingExisting();
};
