#include "SavedRectanglesManager.h"

const wchar_t* SavedRectanglesManager::RECTS_FILE = L"saved_rects.txt";

//
// Settings location (portable)
//

// Checks whether a file can be created in the given folder
static bool IsDirectoryWritable(const std::wstring& dir)
{
    std::wstring testFile = dir + L"\\.srf_write_test.tmp";
    HANDLE h = CreateFileW(testFile.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
        FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    CloseHandle(h);
    return true;
}

// Determines the settings folder once per process
static const std::wstring& GetSettingsDirectory()
{
    static std::wstring settingsDir;
    static bool initialized = false;

    if (!initialized)
    {
        initialized = true;

        // 1. Folder of the executable (portable use, e.g. a USB stick or C:\Tools)
        const DWORD bufLen = MAX_PATH * 4;
        wchar_t exePath[bufLen];
        DWORD len = GetModuleFileNameW(NULL, exePath, bufLen);
        if (len > 0 && len < bufLen)
        {
            std::wstring dir(exePath, len);
            size_t pos = dir.find_last_of(L"\\/");
            if (pos != std::wstring::npos)
            {
                dir.erase(pos);
                if (IsDirectoryWritable(dir))
                    settingsDir = dir;
            }
        }

        // 2. Fallback for read-only locations (e.g. Program Files): %LOCALAPPDATA%\ScreenRegionFilter
        if (settingsDir.empty())
        {
            wchar_t localAppData[bufLen];
            DWORD envLen = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, bufLen);
            if (envLen > 0 && envLen < bufLen)
            {
                std::wstring dir = std::wstring(localAppData) + L"\\ScreenRegionFilter";
                CreateDirectoryW(dir.c_str(), NULL);
                if (IsDirectoryWritable(dir))
                    settingsDir = dir;
            }
        }

        // 3. Last resort: current working directory (behaviour before v1.0.6a)
        if (settingsDir.empty())
            settingsDir = L".";
    }
    return settingsDir;
}

std::wstring GetSettingsFilePath(const wchar_t* fileName)
{
    std::wstring fullPath = GetSettingsDirectory() + L"\\" + fileName;

    // One-time migration: versions before v1.0.6a stored settings in the working directory
    if (GetFileAttributesW(fullPath.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        const DWORD bufLen = MAX_PATH * 4;
        wchar_t cwd[bufLen];
        DWORD len = GetCurrentDirectoryW(bufLen, cwd);
        if (len > 0 && len < bufLen)
        {
            std::wstring oldPath = std::wstring(cwd) + L"\\" + fileName;
            if (_wcsicmp(oldPath.c_str(), fullPath.c_str()) != 0 &&
                GetFileAttributesW(oldPath.c_str()) != INVALID_FILE_ATTRIBUTES)
            {
                CopyFileW(oldPath.c_str(), fullPath.c_str(), TRUE);
            }
        }
    }
    return fullPath;
}

int BrightnessToLegacyLevel(int brightness)
{
    if (brightness >= 90) return 0;   // 100%
    if (brightness >= 70) return 1;   // 80%
    if (brightness >= 50) return 2;   // 60%
    return 3;                         // 40%
}

int LegacyLevelToBrightness(int grayLevel)
{
    static const int levels[] = { 100, 80, 60, 40 };
    if (grayLevel < 0 || grayLevel > 3)
        return 100;
    return levels[grayLevel];
}

SavedRectanglesManager::SavedRectanglesManager() {
    // Initialize all entries as invalid
}

// Parse a single line from the file
bool SavedRectanglesManager::ParseLine(const std::string& line, int& slot, SavedRectEntry& entry) {
    if (line.empty() || line[0] == '#' || line[0] == ';')
        return false;

    size_t equalPos = line.find('=');
    if (equalPos == std::string::npos)
        return false;

    std::string slotStr = line.substr(0, equalPos);
    std::string dataStr = line.substr(equalPos + 1);

    // Trim whitespace
    slotStr.erase(0, slotStr.find_first_not_of(" \t"));
    slotStr.erase(slotStr.find_last_not_of(" \t") + 1);
    dataStr.erase(0, dataStr.find_first_not_of(" \t"));
    dataStr.erase(dataStr.find_last_not_of(" \t") + 1);

    // Parse slot number
    char* endPtr;
    slot = static_cast<int>(strtol(slotStr.c_str(), &endPtr, 10));
    if (*endPtr != '\0' || slot < 0 || slot >= NUM_SAVED_RECTS)
        return false;

    // Parse comma-separated values
    std::vector<std::string> items;
    std::stringstream ss(dataStr);
    std::string item;
    while (std::getline(ss, item, ',')) {
        items.push_back(item);
    }

    if (items.size() < 4)
        return false;

    // Parse rectangle coordinates
    entry.rect.left = static_cast<LONG>(strtol(items[0].c_str(), &endPtr, 10));
    if (*endPtr != '\0') return false;
    entry.rect.top = static_cast<LONG>(strtol(items[1].c_str(), &endPtr, 10));
    if (*endPtr != '\0') return false;
    entry.rect.right = static_cast<LONG>(strtol(items[2].c_str(), &endPtr, 10));
    if (*endPtr != '\0') return false;
    entry.rect.bottom = static_cast<LONG>(strtol(items[3].c_str(), &endPtr, 10));
    if (*endPtr != '\0') return false;

    // Parse color settings (with backward compatibility)
    if (items.size() >= 7) {
        entry.inversionEnabled = (strtol(items[4].c_str(), &endPtr, 10) != 0);
        if (*endPtr != '\0') return false;
        entry.grayscaleEnabled = (strtol(items[5].c_str(), &endPtr, 10) != 0);
        if (*endPtr != '\0') return false;
        entry.grayLevel = static_cast<int>(strtol(items[6].c_str(), &endPtr, 10));
        if (*endPtr != '\0' || entry.grayLevel < 0 || entry.grayLevel > 3) return false;

        // v1.0.6a: exact brightness and tint (older files: derive from grayLevel)
        entry.brightness = LegacyLevelToBrightness(entry.grayLevel);
        entry.tintLevel = 0;
        if (items.size() >= 9) {
            long brightness = strtol(items[7].c_str(), &endPtr, 10);
            if (*endPtr == '\0' && brightness >= 10 && brightness <= 100)
                entry.brightness = static_cast<int>(brightness);
            long tint = strtol(items[8].c_str(), &endPtr, 10);
            if (*endPtr == '\0' && tint >= 0 && tint < NUM_TINT_LEVELS)
                entry.tintLevel = static_cast<int>(tint);
        }
    } else {
        // Default values for old format
        entry.inversionEnabled = true;
        entry.grayscaleEnabled = false;
        entry.grayLevel = 0;
        entry.brightness = 100;
        entry.tintLevel = 0;
    }

    entry.isValid = true;
    return true;
}

// Load all rectangles from file
bool SavedRectanglesManager::Load() {
    std::ifstream file(GetSettingsFilePath(RECTS_FILE).c_str());
    if (!file.is_open())
        return false;

    std::string line;
    while (std::getline(file, line)) {
        int slot;
        SavedRectEntry entry;
        if (ParseLine(line, slot, entry)) {
            entries[slot] = entry;
        }
    }

    file.close();
    return true;
}

// Save all rectangles to file
bool SavedRectanglesManager::Save() {
    std::ofstream file(GetSettingsFilePath(RECTS_FILE).c_str());
    if (!file.is_open())
        return false;

    file << "# Saved Rectangle Configurations with Color Settings\n";
    file << "# Format: SlotNumber=Left,Top,Right,Bottom,Invert,Grayscale,GrayLevel,Brightness,Tint\n";
    file << "# Slots 1-9 available. Use 0 to cycle, 1-9 to load, Ctrl+1-9 to save.\n";
    file << "# Invert: 1=enabled, 0=disabled\n";
    file << "# Grayscale: 1=enabled, 0=disabled\n";
    file << "# GrayLevel: 0=100%, 1=80%, 2=60%, 3=40% (used by versions before 1.0.6a)\n";
    file << "# Brightness: 10-100 (percent)\n";
    file << "# Tint: 0=off, 1=warm 1, 2=warm 2, 3=warm 3, 4=sepia\n\n";

    for (int i = 0; i < NUM_SAVED_RECTS; i++) {
        if (entries[i].isValid) {
            file << i << "="
                 << entries[i].rect.left << ","
                 << entries[i].rect.top << ","
                 << entries[i].rect.right << ","
                 << entries[i].rect.bottom << ","
                 << (entries[i].inversionEnabled ? 1 : 0) << ","
                 << (entries[i].grayscaleEnabled ? 1 : 0) << ","
                 << BrightnessToLegacyLevel(entries[i].brightness) << ","
                 << entries[i].brightness << ","
                 << entries[i].tintLevel << "\n";
        }
    }

    file.close();
    return true;
}

// Get a specific entry
const SavedRectEntry& SavedRectanglesManager::GetEntry(int slot) const {
    static SavedRectEntry invalid;
    if (slot < 0 || slot >= NUM_SAVED_RECTS)
        return invalid;
    return entries[slot];
}

// Set a specific entry
void SavedRectanglesManager::SetEntry(int slot, const SavedRectEntry& entry) {
    if (slot >= 0 && slot < NUM_SAVED_RECTS) {
        entries[slot] = entry;
    }
}

// Check if a slot is valid
bool SavedRectanglesManager::IsValid(int slot) const {
    if (slot < 0 || slot >= NUM_SAVED_RECTS)
        return false;
    return entries[slot].isValid;
}

// Save current state to file, preserving entries from other instances
bool SavedRectanglesManager::SavePreservingExisting() {
    // Load current file state
    SavedRectanglesManager fileState;
    fileState.Load();

    // Merge our valid entries into the file state
    for (int i = 0; i < NUM_SAVED_RECTS; i++) {
        if (entries[i].isValid) {
            fileState.SetEntry(i, entries[i]);
        }
    }

    // Save the merged state
    return fileState.Save();
}