#include <SFML/Graphics.hpp>
#include <SFML/Window/Clipboard.hpp>
#include<SFML/Audio.hpp>
#include <cmath>
#include <string>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <cstdio>
#include <cctype>
#include <climits>
#include <ctime>

using namespace std;

// ==================================================================================
// 1. GLOBAL CONFIGURATION & THEMES
// ==================================================================================

unsigned int SCREEN_WIDTH;
unsigned int SCREEN_HEIGHT;

const int MAX_DROPS = 50;
const int MAX_SPLASHES = 200;
const int MAX_BUBBLES = 50;

// Fixed Array Limits (Replacing Vectors)
const int MAX_PALETTE_SIZE = 32;
const int MAX_LIBRARY_SIZE = 100;
const int PRESET_COUNT = 32;
const int DB_SIZE = 37;

// --- ID Generation Global ---
int globalPaletteCounter = 0;







string generateNextPaletteID()
{
    globalPaletteCounter++;
    char buf[16];
    sprintf(buf, "P%03d", globalPaletteCounter);
    return string(buf);
}

// --- Time Helper ---
string getCurrentTimeStr()
{
    time_t now = time(0);
    struct tm tstruct;
    char buf[80];
    tstruct = *localtime(&now);
    strftime(buf, sizeof(buf), "%H:%M:%S", &tstruct);
    return string(buf);
}

// --- Notification System ---
struct NotificationSystem
{
    sf::RectangleShape bg;
    sf::Text text;
    float timer;

    void init(sf::Font &font)
    {
        bg.setSize({400, 50});
        bg.setOrigin(200, 25);
        bg.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 100);
        bg.setFillColor(sf::Color(50, 50, 50, 220));
        bg.setOutlineThickness(1);
        bg.setOutlineColor(sf::Color::White);

        text.setFont(font);
        text.setCharacterSize(20);
        text.setFillColor(sf::Color::White);
        timer = 0.0f;
    }

    void show(string msg)
    {
        text.setString(msg);
        sf::FloatRect b = text.getLocalBounds();
        text.setOrigin(b.width / 2, b.height / 2 + 6);
        text.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 100);
        timer = 2.0f;
    }

    void update(float dt)
    {
        if (timer > 0)
        {
            timer -= dt;
        }
    }

    void draw(sf::RenderWindow &w)
    {
        if (timer > 0)
        {
            int alpha = (timer > 0.5f) ? 220 : (int)(220 * (timer / 0.5f));
            bg.setFillColor(sf::Color(50, 50, 50, alpha));
            bg.setOutlineColor(sf::Color(255, 255, 255, alpha));
            text.setFillColor(sf::Color(255, 255, 255, alpha));
            w.draw(bg);
            w.draw(text);
        }
    }
};
NotificationSystem globalNotify;

namespace Theme
{
    const sf::Color NAV_BAR = sf::Color(255, 255, 255, 240);
    const sf::Color TEXT_DARK = sf::Color(60, 50, 60);
    const sf::Color GRAY = sf::Color(120, 120, 120);
    const sf::Color TEXT_MUTED = sf::Color(150, 140, 150);
    const sf::Color OUTLINE = sf::Color(100, 70, 90);
    const sf::Color BTN_HOVER = sf::Color(192, 128, 155);
    const sf::Color BTN_ACTIVE = sf::Color(255, 170, 190);
    const sf::Color BG_PANEL = sf::Color(255, 255, 255, 235);
    const sf::Color LIQUID_BASE = sf::Color(255, 248, 240);
    const sf::Color STRAW = sf::Color(255, 170, 190);
    const sf::Color GLASS_SHINE = sf::Color(255, 255, 255, 120);
    const sf::Color DANGER = sf::Color(220, 80, 80); // Red for delete actions

}

const sf::Color MENU_COLORS[6] = {
    sf::Color(220, 200, 220), sf::Color(180, 220, 255), sf::Color(205, 229, 217),
    sf::Color(203, 193, 174), sf::Color(220, 200, 255), sf::Color(255, 205, 215)};

const sf::Color INGREDIENTS[5] = {
    sf::Color(255, 140, 170), sf::Color(140, 200, 255),
    sf::Color(255, 220, 100), sf::Color(160, 230, 180), sf::Color(200, 160, 255)};

// ==================================================================================
// 2. THE LOGIC CORE
// ==================================================================================

float lerp(float start, float end, float t) { return start + t * (end - start); }

string rgbToHex(int r, int g, int b)
{
    char buf[8];
    sprintf(buf, "#%02X%02X%02X", r, g, b);
    return string(buf);
}

int hexToDec(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return c - 'A' + 10;
    }
    return 0;
}

struct NamedColor
{
    string name;
    int r, g, b;
};

// Replaced vector with fixed array
const NamedColor COLOR_DATABASE[DB_SIZE] = {
    {"Black", 0, 0, 0}, {"White", 255, 255, 255}, {"Red", 255, 0, 0}, {"Lime", 0, 255, 0}, {"Blue", 0, 0, 255}, {"Yellow", 255, 255, 0}, {"Cyan", 0, 255, 255}, {"Magenta", 255, 0, 255}, {"Silver", 192, 192, 192}, {"Gray", 128, 128, 128}, {"Maroon", 128, 0, 0}, {"Olive", 128, 128, 0}, {"Green", 0, 128, 0}, {"Purple", 128, 0, 128}, {"Teal", 0, 128, 128}, {"Navy", 0, 0, 128}, {"Orange", 255, 165, 0}, {"Gold", 255, 215, 0}, {"Pink", 255, 192, 203}, {"Hot Pink", 255, 105, 180}, {"Tomato", 255, 99, 71}, {"Coral", 255, 127, 80}, {"Lavender", 230, 230, 250}, {"Brown", 165, 42, 42}, {"Beige", 245, 245, 220}, {"Mint", 189, 252, 201}, {"Indigo", 75, 0, 130}, {"Violet", 238, 130, 238}, {"Turquoise", 64, 224, 208}, {"Salmon", 250, 128, 114}, {"Chocolate", 210, 105, 30}, {"Crimson", 220, 20, 60}, {"Orchid", 218, 112, 214}, {"Sky Blue", 135, 206, 235}, {"Forest Green", 34, 139, 34}, {"Slate Blue", 106, 90, 205}, {"Tan", 210, 180, 140}};

string getClosestColorName(int r, int g, int b)
{
    string bestName = "Custom";
    double minDistSq = 1000000000.0;

    for (int i = 0; i < DB_SIZE; i++)
    {
        double distSq = pow(r - COLOR_DATABASE[i].r, 2) + pow(g - COLOR_DATABASE[i].g, 2) + pow(b - COLOR_DATABASE[i].b, 2);
        if (distSq < minDistSq)
        {
            minDistSq = distSq;
            bestName = COLOR_DATABASE[i].name;
        }
    }
    return bestName;
}

struct LogicColor
{
    string name, hex;
    int r, g, b;

    sf::Color toSFML() const { return sf::Color(r, g, b); }
    float brightness() const { return (r + g + b) / 3.0f; }

    void getHSL(float &h, float &s, float &l) const
    {
        float r_ = r / 255.0f, g_ = g / 255.0f, b_ = b / 255.0f;
        float maxVal = max(r_, max(g_, b_));
        float minVal = min(r_, min(g_, b_));
        float delta = maxVal - minVal;
        l = (maxVal + minVal) / 2.0f;
        if (delta == 0)
        {
            s = 0;
            h = 0;
        }
        else
        {
            s = delta / (1 - abs(2 * l - 1));
            if (maxVal == r_)
            {
                h = 60 * fmod(((g_ - b_) / delta), 6);
            }
            else if (maxVal == g_)
            {
                h = 60 * (((b_ - r_) / delta) + 2);
            }
            else
            {
                h = 60 * (((r_ - g_) / delta) + 4);
            }
            if (h < 0)
            {
                h += 360;
            }
        }
    }
    float getHue() const
    {
        float h, s, l;
        getHSL(h, s, l);
        return h;
    }
    float getSaturation() const
    {
        float h, s, l;
        getHSL(h, s, l);
        return s;
    }
};

LogicColor makeLogicColor(string name, int r, int g, int b)
{
    return LogicColor{name, rgbToHex(r, g, b), r, g, b};
}

LogicColor hexToLogicColor(string name, string hex)
{
    string cleanedHex = (hex.length() > 0 && hex[0] == '#') ? hex.substr(1) : hex;
    if (cleanedHex.length() > 6)
    {
        cleanedHex = cleanedHex.substr(0, 6);
    }
    else if (cleanedHex.length() < 6)
    {
        cleanedHex.resize(6, '0');
    }
    for (char &c : cleanedHex)
    {
        c = toupper(c);
    }

    int r = 0, g = 0, b = 0;
    if (cleanedHex.length() >= 2)
    {
        r = hexToDec(cleanedHex[0]) * 16 + hexToDec(cleanedHex[1]);
    }
    if (cleanedHex.length() >= 4)
    {
        g = hexToDec(cleanedHex[2]) * 16 + hexToDec(cleanedHex[3]);
    }
    if (cleanedHex.length() >= 6)
    {
        b = hexToDec(cleanedHex[4]) * 16 + hexToDec(cleanedHex[5]);
    }

    string finalName = name;
    if (finalName.empty() || finalName == "Hex Color")
    {
        finalName = getClosestColorName(r, g, b);
    }
    return LogicColor{finalName, "#" + cleanedHex, r, g, b};
}

struct Action
{
    int type;
    int index;
    LogicColor color, oldColor;
    LogicColor paletteState[MAX_PALETTE_SIZE]; // Array instead of Vector
    int stateCount;                            // Keeps track of snapshot size
};

class SimpleUndoRedo
{
    Action undoStack[100], redoStack[100];
    int undoTop, redoTop;

public:
    SimpleUndoRedo() : undoTop(-1), redoTop(-1) {}
    void pushUndo(const Action &action)
    {
        if (undoTop < 99)
        {
            undoStack[++undoTop] = action;
        }
    }
    Action popUndo() { return (undoTop >= 0) ? undoStack[undoTop--] : Action(); }
    void pushRedo(const Action &action)
    {
        if (redoTop < 99)
        {
            redoStack[++redoTop] = action;
        }
    }
    Action popRedo() { return (redoTop >= 0) ? redoStack[redoTop--] : Action(); }
    void clearRedo() { redoTop = -1; }
    bool canUndo() const { return undoTop >= 0; }
    bool canRedo() const { return redoTop >= 0; }
};

struct Palette
{
    string id, name;
    LogicColor colors[MAX_PALETTE_SIZE]; // Array instead of vector
    int count;
    SimpleUndoRedo history;

    Palette() : id("P000"), name("Untitled Palette"), count(0) {}

    // Return: 0=Success, 1=Full, 2=Duplicate
    int addColor(const LogicColor &c)
    {
        if (count >= MAX_PALETTE_SIZE)
        {
            return 1;
        }

        // Check Duplicates
        for (int i = 0; i < count; i++)
        {
            if (colors[i].hex == c.hex)
            {
                return 2;
            }
        }

        colors[count] = c;
        Action action;
        action.type = 1;
        action.index = count;
        action.color = c;

        history.pushUndo(action);
        history.clearRedo();
        count++;
        return 0;
    }

    void removeAtIndex(int idx)
    {
        if (idx < 0 || idx >= count)
        {
            return;
        }
        LogicColor old = colors[idx];

        Action action;
        action.type = 2;
        action.index = idx;
        action.oldColor = old;

        history.pushUndo(action);
        history.clearRedo();
        for (int i = idx; i < count - 1; i++)
        {
            colors[i] = colors[i + 1];
        }
        count--;
    }

    void undo()
    {
        if (!history.canUndo())
        {
            return;
        }
        Action action = history.popUndo();

        if (action.type == 3)
        {
            // Sort - Restore Snapshot
            Action redoAction = action;
            redoAction.stateCount = count;
            for (int i = 0; i < count; i++)
            {
                redoAction.paletteState[i] = colors[i];
            }

            count = action.stateCount;
            for (int i = 0; i < count; i++)
            {
                colors[i] = action.paletteState[i];
            }

            history.pushRedo(redoAction);
        }
        else
        {
            history.pushRedo(action);
            if (action.type == 1)
            {
                if (count > 0)
                {
                    count--;
                }
            }
            else if (action.type == 2)
            {
                if (count >= MAX_PALETTE_SIZE)
                {
                    return;
                }
                for (int i = count; i > action.index; i--)
                {
                    colors[i] = colors[i - 1];
                }
                colors[action.index] = action.oldColor;
                count++;
            }
        }
    }

    void redo()
    {
        if (!history.canRedo())
        {
            return;
        }
        Action action = history.popRedo();

        if (action.type == 3)
        {
            // Sort - Restore Snapshot
            Action undoAction = action;
            undoAction.stateCount = count;
            for (int i = 0; i < count; i++)
            {
                undoAction.paletteState[i] = colors[i];
            }

            count = action.stateCount;
            for (int i = 0; i < count; i++)
            {
                colors[i] = action.paletteState[i];
            }

            history.pushUndo(undoAction);
        }
        else
        {
            history.pushUndo(action);
            if (action.type == 1)
            {
                if (count >= MAX_PALETTE_SIZE)
                {
                    return;
                }
                colors[count++] = action.color;
            }
            else if (action.type == 2)
            {
                for (int i = action.index; i < count - 1; i++)
                {
                    colors[i] = colors[i + 1];
                }
                count--;
            }
        }
    }

    void merge(int left, int mid, int right, int type)
    {
        int n1 = mid - left + 1;
        int n2 = right - mid;

        // Temporary arrays
        LogicColor L[MAX_PALETTE_SIZE];
        LogicColor R[MAX_PALETTE_SIZE];

        // Copy data to temp arrays
        for (int i = 0; i < n1; i++)
            L[i] = colors[left + i];
        for (int j = 0; j < n2; j++)
            R[j] = colors[mid + 1 + j];

        int i = 0;    // Initial index of first subarray
        int j = 0;    // Initial index of second subarray
        int k = left; // Initial index of merged subarray

        while (i < n1 && j < n2)
        {
            bool condition = false;

            // Direct comparison logic here instead of helper function
            if (type == 0) // Brightness
            {
                condition = (L[i].brightness() >= R[j].brightness()); // desc : brightest to darkesttt
              
                // condition = (L[i].brightness() <= R[j].brightness());
            }
            else if (type == 1) // Hue
            {  
                condition = (L[i].getHue() >= R[j].getHue());   // highest hue to lowest hue
            }
            else // Saturation
            {
                condition = (L[i].getSaturation() >= R[j].getSaturation());  // highly saturated to lowest
            }

            if (condition)
            {
                colors[k] = L[i];
                i++;
            }
            else
            {
                colors[k] = R[j];
                j++;
            }
            k++;
        }

        // Copy the remaining elements of L[], if there are any
        while (i < n1)
        {
            colors[k] = L[i];
            i++;
            k++;
        }

        // Copy the remaining elements of R[], if there are any
        while (j < n2)
        {
            colors[k] = R[j];
            j++;
            k++;
        }
    }

    void mergeSortRecursive(int left, int right, int type)
    {
        if (left < right)
        {
            int mid = left + (right - left) / 2;

            // Sort first and second halves
            mergeSortRecursive(left, mid, type);
            mergeSortRecursive(mid + 1, right, type);

            merge(left, mid, right, type);
        }
    }

    // --- MAIN SORT FUNCTIONS ---

    void saveStateAndSort(int sortType)
    {
        Action action;
        action.type = 3; // Sort
        action.stateCount = count;
        for (int i = 0; i < count; i++)
        {
            action.paletteState[i] = colors[i];
        }
        history.pushUndo(action);
        history.clearRedo();
    }

    void sortByBrightness()
    {
        saveStateAndSort(0);
        if (count > 0)
            mergeSortRecursive(0, count - 1, 0); // 0 = Brightness
    }

    void sortByHue()
    {
        saveStateAndSort(1);
        if (count > 0)
            mergeSortRecursive(0, count - 1, 1); // 1 = Hue
    }

    void sortBySat()
    {
        saveStateAndSort(2);
        if (count > 0)
            mergeSortRecursive(0, count - 1, 2); // 2 = Saturation
    }
};

// --- History System Updates ---
struct HistoryEntry
{
    string id;
    string name;
    string timestamp;
    string actionType;
    int colorCount;
    LogicColor colors[MAX_PALETTE_SIZE]; // Array
};

// --- NEW: User Library (Permanently stores all palettes) ---
class UserLibrary
{
    HistoryEntry palettes[MAX_LIBRARY_SIZE]; // Fixed Array
    int libCount = 0;                        // Counter

public:
    void saveOrUpdate(const Palette &p)
    {
        // 1. Check if Palette exists (Update it)
        for (int i = 0; i < libCount; i++)
        {
            if (palettes[i].id == p.id)
            {
                // Update Existing Entry
                palettes[i].name = p.name;
                palettes[i].timestamp = getCurrentTimeStr();
                palettes[i].actionType = "Edited";
                palettes[i].colorCount = p.count;

                // Copy Colors Manually
                for (int c = 0; c < p.count; c++)
                {
                    palettes[i].colors[c] = p.colors[c];
                }
                return; // Exit after updating
            }
        }

        // 2. If not found, Add New (if space allows)
        if (libCount < MAX_LIBRARY_SIZE)
        {
            int idx = libCount; // Current empty slot

            palettes[idx].id = p.id;
            palettes[idx].name = p.name;
            palettes[idx].timestamp = getCurrentTimeStr();
            palettes[idx].actionType = "Created";
            palettes[idx].colorCount = p.count;

            // Copy Colors Manually
            for (int c = 0; c < p.count; c++)
            {
                palettes[idx].colors[c] = p.colors[c];
            }

            libCount++; // Increment counter
        }
    }

    // Method: Deletes a palette and shifts the array
    void removeAtIndex(int index)
    {
        if (index >= 0 && index < libCount)
        {
            // Shift everything after 'index' one step to the left
            for (int i = index; i < libCount - 1; i++)
            {
                palettes[i] = palettes[i + 1];
            }

            // Decrease the total count
            libCount--;
        }
    }

    int getSize() const
    {
        return libCount;
    }

    HistoryEntry &getEntry(int i)
    {
        return palettes[i];
    }

    // Search by ID or Name
    int findIndex(const std::string &query)
    {
        for (int i = 0; i < libCount; i++)
        {
            if (palettes[i].id == query || palettes[i].name == query)
            {
                return i;
            }
        }
        return -1;
    }
};
UserLibrary userLibrary; // Global Instance

class RecentQueue
{
    HistoryEntry entries[5];
    int front = 0;
    int count = 0;

public:
    void save(const Palette &p)
    {
        for (int i = 0; i < count; i++)
        {
            int idx = (front + i) % 5;
            if (entries[idx].id == p.id)
            {
                entries[idx].name = p.name;
                entries[idx].timestamp = getCurrentTimeStr();
                entries[idx].actionType = "Edited";
                entries[idx].colorCount = p.count;
                for (int c = 0; c < p.count; c++)
                {
                    entries[idx].colors[c] = p.colors[c];
                }
                return;
            }
        }

        int index;
        if (count < 5)
        {
            index = (front + count) % 5;
            count++;
        }
        else
        {
            index = front;
            front = (front + 1) % 5;
        }

        entries[index].id = p.id;
        entries[index].name = p.name;
        entries[index].timestamp = getCurrentTimeStr();
        entries[index].actionType = "Created";
        entries[index].colorCount = p.count;
        for (int c = 0; c < p.count; c++)
        {
            entries[index].colors[c] = p.colors[c];
        }
    }

  void removeById(string id) {
    if (count == 0) return;

    // 1. Find the element to remove
    int removeOffset = -1;
    for (int i = 0; i < count; i++) {
        int currentIdx = (front + i) % 5;
        if (entries[currentIdx].id == id) {
            removeOffset = i;
            break;
        }
    }

    if (removeOffset == -1) return; // ID not found

    // 2. CASE A: Removing the FRONT element (No shifting needed!)
    if (removeOffset == 0) {
        front = (front + 1) % 5; // Just move the head forward
        count--;
    }
    // 3. CASE B: Removing Middle or End element (Must shift to fill gap)
    else {
        // Shift elements LEFT starting from the gap
        for (int i = removeOffset; i < count - 1; i++) {
            int currentIdx = (front + i) % 5;
            int nextIdx = (front + i + 1) % 5;
            entries[currentIdx] = entries[nextIdx];
        }
        count--;
        // Note: Do NOT move 'front' here.
    }
}

    int getSize() const
    { 
        return count; 
    }

    string getDisplayString(int i)
    {
        int idx = (front + i) % 5;
        return entries[idx].id + " (" + entries[idx].actionType + ") : " + entries[idx].name + " [" + entries[idx].timestamp + "]";
    }
};

struct Preset
{
    string title;
    LogicColor cols[5];
};
Preset globalPresets[PRESET_COUNT];
Palette globalPalette;
RecentQueue recentHistory;

void initGlobalPresets()
{
    for (int i = 0; i < PRESET_COUNT; i++)
    {
        globalPresets[i].title = "Theme " + to_string(i + 1);
        for (int j = 0; j < 5; j++)
        {
            globalPresets[i].cols[j] = makeLogicColor("R" + to_string(j), rand() % 255, rand() % 255, rand() % 255);
        }
    }
}

class SimpleButton
{
public:
    sf::RectangleShape shape;
    sf::Text text;
    bool clicked(sf::Vector2f mouse, bool click)
    {
        if (shape.getGlobalBounds().contains(mouse))
        {
            shape.setFillColor(Theme::BTN_HOVER);
            if (click)
            {
                shape.setFillColor(Theme::BTN_ACTIVE);
                return true;
            }
        }
        else
        {
            shape.setFillColor(Theme::OUTLINE);
        }
        return false;
    }
    void setup(float x, float y, float w, float h, string str, sf::Font &font)
    {
        shape.setSize({w, h});
        shape.setPosition(x, y);
        shape.setFillColor(Theme::OUTLINE);
        text.setFont(font);
        text.setString(str);
        text.setCharacterSize(14);
        text.setFillColor(sf::Color::White);
        sf::FloatRect b = text.getLocalBounds();
        text.setOrigin(b.width / 2, b.height / 2);
        text.setPosition(x + w / 2, y + h / 2 - 2);
    }
    void draw(sf::RenderWindow &win)
    {
        win.draw(shape);
        win.draw(text);
    }
};

class NavButton
{
    sf::RectangleShape shape;
    sf::Text label;
    float baseX, baseY, baseWidth;
    sf::Color originalColor;

public:
    float currentHeight;
    void init(float x, float width, string text, sf::Color color, sf::Font &font)
    {
        baseX = x;
        baseY = -100.0f;
        baseWidth = width;
        currentHeight = 60.0f;
        originalColor = color;

        shape.setSize(sf::Vector2f(baseWidth, currentHeight));
        shape.setPosition(baseX, baseY);
        shape.setFillColor(originalColor);

        label.setFont(font);
        label.setString(text);
        label.setCharacterSize(14);
        label.setFillColor(Theme::TEXT_DARK);
        sf::FloatRect b = label.getLocalBounds();
        label.setOrigin(b.width / 2, b.height / 2);
        label.setPosition(baseX + baseWidth / 2, baseY + currentHeight / 2 - 2);
    }

    bool update(sf::Vector2f mouse, bool click, float navY)
    {
        shape.setPosition(baseX, navY);
        label.setPosition(baseX + baseWidth / 2, navY + currentHeight / 2 - 2);

        if (shape.getGlobalBounds().contains(mouse))
        {
            currentHeight = lerp(currentHeight, 85.0f, 0.1f);
            shape.setFillColor(sf::Color(
                min(originalColor.r + 30, 255),
                min(originalColor.g + 30, 255),
                min(originalColor.b + 30, 255)));
            if (click)
            {
                return true;
            }
        }
        else
        {
            currentHeight = lerp(currentHeight, 60.0f, 0.1f);
            shape.setFillColor(originalColor);
        }

        shape.setSize(sf::Vector2f(baseWidth, currentHeight));
        return false;
    }

    void draw(sf::RenderWindow &w)
    {
        w.draw(shape);
        w.draw(label);
    }
};

class ConfirmationModal
{
    sf::RectangleShape panel;
    sf::Text title, message;
    SimpleButton btnConfirm, btnCancel;

    int actionType; // 0 = Delete Palette, 1 = Delete Color
    int targetIndex;
    std::string targetId;

public:
    bool isActive = false;

    void init(sf::Font &font)
    {
        float cx = SCREEN_WIDTH / 2;
        float cy = SCREEN_HEIGHT / 2;

        panel.setSize({400, 200});
        panel.setOrigin(200, 100);
        panel.setPosition(cx, cy);
        panel.setFillColor(Theme::BG_PANEL);
        panel.setOutlineThickness(2);
        panel.setOutlineColor(Theme::OUTLINE);

        title.setFont(font);
        title.setCharacterSize(22);
        title.setFillColor(Theme::TEXT_DARK);

        message.setFont(font);
        message.setCharacterSize(16);
        message.setFillColor(Theme::TEXT_MUTED);

        btnConfirm.setup(cx - 110, cy + 50, 100, 35, "Delete", font);
        btnConfirm.shape.setFillColor(Theme::DANGER);
        btnCancel.setup(cx + 10, cy + 50, 100, 35, "Cancel", font);
    }

    // Shows the modal with context
    void show(int type, int index, std::string id = "")
    {
        isActive = true;
        actionType = type;
        targetIndex = index;
        targetId = id;

        if (type == 0)
        {
            title.setString("Delete Palette?");
            message.setString("Are you sure you want to delete\nthis palette permanently?");
        }
        else
        {
            title.setString("Delete Color?");
            message.setString("Remove this color from the palette?");
        }

        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin(tb.width / 2, tb.height / 2);
        title.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 60);

        sf::FloatRect mb = message.getLocalBounds();
        message.setOrigin(mb.width / 2, mb.height / 2);
        message.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 10);
    }

    void update(sf::Vector2f mouse, bool click, UserLibrary &lib, RecentQueue &hist, Palette &globalPal, sf::Sound &sound)
    {
        if (!isActive)
            return;

        // Manual override for red button hover
        if (btnConfirm.shape.getGlobalBounds().contains(mouse))
        {
            btnConfirm.shape.setFillColor(sf::Color(255, 100, 100));
            if (click)
            {
                if (actionType == 0)
                { // Delete Palette
                    lib.removeAtIndex(targetIndex);
                    if (!targetId.empty())
                        hist.removeById(targetId);
                        sound.play();
                    globalNotify.show("Palette Deleted.");
                }
                else
                { // Delete Color
                    globalPal.removeAtIndex(targetIndex);
                    sound.play();
                    globalNotify.show("Color Removed.");
                }
                isActive = false;
            }
        }
        else
        {
            btnConfirm.shape.setFillColor(Theme::DANGER);
        }

        if (btnCancel.clicked(mouse, click))
            isActive = false;
    }

    void draw(sf::RenderWindow &w)
    {
        if (!isActive)
            return;
        w.draw(panel);
        w.draw(title);
        w.draw(message);
        btnConfirm.draw(w);
        btnCancel.draw(w);
    }
};

class PaletteWorkspace
{
    sf::RectangleShape panel;
    sf::Text header;
    sf::Font *fontPtr;
    SimpleButton btnAdd, btnUndo, btnRedo, btnSortB, btnSortH, btnSortS, btnSave, btnBack;
    SimpleButton btnAddHex;
    sf::Text nameInputText, hexInputText, namePrompt, hexPrompt;

public:
    sf::RectangleShape nameInputBox, hexInputBox; // Now Public
    bool isActive;
    string nameBuffer, hexBuffer;
    bool nameIsFocused, hexIsFocused;
    string currentMode;

    void init(sf::Font &font)
    {
        fontPtr = &font;
        isActive = false;

        // --- 1. DYNAMIC PANEL SIZING (75%) ---
        float panelW = SCREEN_WIDTH * 0.75f;
        float panelH = SCREEN_HEIGHT * 0.75f;

        panel.setSize({panelW, panelH});
        panel.setOrigin(panelW / 2, panelH / 2);
        panel.setFillColor(Theme::BG_PANEL);
        panel.setOutlineThickness(1);
        panel.setOutlineColor(Theme::OUTLINE);

        header.setFont(font);
        header.setCharacterSize(28);
        header.setFillColor(Theme::TEXT_DARK);

        // --- 2. RELATIVE POSITIONING ---
        float bottomBaseY = SCREEN_HEIGHT / 2 + panelH / 2;
        float fieldY = bottomBaseY - 140;
        float fieldX = SCREEN_WIDTH / 2 - 350;

        // --- Inputs setup ---
        namePrompt.setFont(font);
        namePrompt.setString("Palette Name:");
        namePrompt.setCharacterSize(16);
        namePrompt.setFillColor(Theme::TEXT_DARK);
        namePrompt.setPosition(fieldX, fieldY - 25);

        nameInputBox.setSize({250, 35});
        nameInputBox.setPosition(fieldX, fieldY);
        nameInputBox.setFillColor(sf::Color::White);
        nameInputBox.setOutlineThickness(1);
        nameInputBox.setOutlineColor(Theme::OUTLINE);

        nameInputText.setFont(font);
        nameInputText.setCharacterSize(16);
        nameInputText.setFillColor(Theme::TEXT_DARK);
        nameInputText.setPosition(fieldX + 5, fieldY + 7);

        nameBuffer = globalPalette.name;
        nameIsFocused = false;

        hexPrompt.setFont(font);
        hexPrompt.setString("Hex Code:");
        hexPrompt.setCharacterSize(16);
        hexPrompt.setFillColor(Theme::TEXT_DARK);
        hexPrompt.setPosition(fieldX + 270, fieldY - 25);

        hexInputBox.setSize({150, 35});
        hexInputBox.setPosition(fieldX + 270, fieldY);
        hexInputBox.setFillColor(sf::Color::White);
        hexInputBox.setOutlineThickness(1);
        hexInputBox.setOutlineColor(Theme::OUTLINE);

        hexInputText.setFont(font);
        hexInputText.setCharacterSize(16);
        hexInputText.setFillColor(Theme::TEXT_DARK);
        hexInputText.setPosition(fieldX + 275, fieldY + 7);

        hexBuffer = "";
        hexIsFocused = false;
        btnAddHex.setup(fieldX + 440, fieldY, 120, 35, "Add Hex", font);

        // --- 3. UPDATED BUTTON LAYOUT (FULL TEXT & CENTERED) ---
        float by = fieldY + 60;

        // Recalculate total width to center properly:
        // 140 (Add) + 70 (Undo) + 70 (Redo) + 130 (Bri) + 90 (Hue) + 130 (Sat) + 80 (Save) + 80 (Back)
        // Total Buttons = 790px | Total Gaps (7 * 10) = 70px | Total Width = 860px

        float currentX = SCREEN_WIDTH / 2 - 430;
        float gap = 10.0f;

        btnAdd.setup(currentX, by, 140, 40, "Add Random", font);
        currentX += 140 + gap;

        btnUndo.setup(currentX, by, 70, 40, "Undo", font);
        currentX += 70 + gap;

        btnRedo.setup(currentX, by, 70, 40, "Redo", font);
        currentX += 70 + gap;

        // Expanded width to 130 for full text
        btnSortB.setup(currentX, by, 130, 40, "Sort Brightness", font);
        currentX += 130 + gap;

        btnSortH.setup(currentX, by, 90, 40, "Sort Hue", font);
        currentX += 90 + gap;

        // Expanded width to 130 for full text
        btnSortS.setup(currentX, by, 130, 40, "Sort Saturation", font);
        currentX += 130 + gap;

        btnSave.setup(currentX, by, 80, 40, "Save", font);
        currentX += 80 + gap;

        btnBack.setup(currentX, by, 80, 40, "Back", font);
    }
    void show(string modeTitle)
    {
        isActive = true;
        currentMode = modeTitle;
        nameBuffer = globalPalette.name;
        header.setString(modeTitle + ": " + globalPalette.name);
        sf::FloatRect b = header.getLocalBounds();
        header.setOrigin(b.width / 2, b.height / 2);
        header.setStyle(sf::Text::Bold);
    }

    void update(sf::Vector2f mouse, bool click, bool enterPressed, ConfirmationModal &confirmModal, sf::Sound &sound)
    {
        if (!isActive)
        {
            return;
        }

        float panelW = SCREEN_WIDTH * 0.75f;
        float panelH = SCREEN_HEIGHT * 0.75f;
        panel.setSize({panelW, panelH});
        panel.setOrigin(panelW / 2, panelH / 2);

        if (currentMode.length() > 0)
        {
            header.setString(currentMode + ": " + nameBuffer);
            sf::FloatRect b = header.getLocalBounds();
            header.setOrigin(b.width / 2, b.height / 2);
        }

        panel.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
        header.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - panelH / 2 + 50);

        if (click)
        {
            bool clickedName = nameInputBox.getGlobalBounds().contains(mouse);
            bool clickedHex = hexInputBox.getGlobalBounds().contains(mouse);
            nameIsFocused = clickedName;
            hexIsFocused = clickedHex;
            if (!clickedName && !clickedHex)
            {
                globalPalette.name = nameBuffer;
            }
        }

        nameInputText.setString(nameBuffer + (nameIsFocused ? "|" : ""));
        hexInputText.setString(hexBuffer + (hexIsFocused ? "|" : ""));
        nameInputBox.setOutlineColor(nameIsFocused ? Theme::BTN_ACTIVE : Theme::OUTLINE);
        hexInputBox.setOutlineColor(hexIsFocused ? Theme::BTN_ACTIVE : Theme::OUTLINE);

        if (nameIsFocused && enterPressed)
        {
            nameIsFocused = false;
        }

        if (btnAdd.clicked(mouse, click))
        {
            int pIdx = rand() % 30;
            int cIdx = rand() % 5;
            LogicColor randomColor = globalPresets[pIdx].cols[cIdx];
            randomColor.name = "Random " + to_string(rand() % 1000);
            int res = globalPalette.addColor(randomColor);
            if (res == 1)
            {
                globalNotify.show("Palette is Full!");
            }
            else if (res == 2)
            {
                globalNotify.show("Color already in palette!");
            }
        }

        if (btnAddHex.clicked(mouse, click) || (hexIsFocused && enterPressed))
        {
            if (hexBuffer.length() >= 6)
            {
                string hexCode = hexBuffer.substr(hexBuffer.length() - 6);
                LogicColor newColor = hexToLogicColor("", hexCode);
                int res = globalPalette.addColor(newColor);
                if (res == 0)
                {
                    hexBuffer = "";
                }
                else if (res == 1)
                {
                    globalNotify.show("Palette is Full!");
                }
                else if (res == 2)
                {
                    globalNotify.show("Color already in palette!");
                }
            }
        }

        if (btnUndo.clicked(mouse, click))
        {
            globalPalette.undo();
        }
        if (btnRedo.clicked(mouse, click))
        {
            globalPalette.redo();
        }
        if (btnSortB.clicked(mouse, click))
        {
            globalPalette.sortByBrightness();
        }
        if (btnSortH.clicked(mouse, click))
        {
            globalPalette.sortByHue();
        }
        if (btnSortS.clicked(mouse, click))
        {
            globalPalette.sortBySat();
        }

        if (btnSave.clicked(mouse, click))
        {
            sound.play();
            globalPalette.name = nameBuffer;
            recentHistory.save(globalPalette);
            userLibrary.saveOrUpdate(globalPalette);
            isActive = false;
        }
        if (btnBack.clicked(mouse, click))
        {
            globalPalette.name = nameBuffer;
            isActive = false;
        }

        float gridTop = SCREEN_HEIGHT / 2 - 200;
        float gridBot = gridTop + 340;

        if (click && mouse.y > gridTop && mouse.y < gridBot)
        {
            float startX = SCREEN_WIDTH / 2 - 340;
            float startY = SCREEN_HEIGHT / 2 - 200;
            int cols = 8;
            for (int i = 0; i < globalPalette.count; i++)
            {
                float x = startX + (i % cols) * 85;
                float y = startY + (i / cols) * 85;
                sf::FloatRect box(x, y, 80, 80);
                if (box.contains(mouse))
                {
                    confirmModal.show(1, i, "");
                    break;
                }
            }
        }
    }

    void draw(sf::RenderWindow &w)
    {
        if (!isActive)
        {
            return;
        }
        w.draw(panel);
        w.draw(header);
        w.draw(namePrompt);
        w.draw(nameInputBox);
        w.draw(nameInputText);
        w.draw(hexPrompt);
        w.draw(hexInputBox);
        w.draw(hexInputText);
        btnAddHex.draw(w);
        btnAdd.draw(w);
        btnUndo.draw(w);
        btnRedo.draw(w);
        btnSortB.draw(w);
        btnSortH.draw(w);
        btnSortS.draw(w);
        btnSave.draw(w);
        btnBack.draw(w);

        float startX = SCREEN_WIDTH / 2 - 340;
        float startY = SCREEN_HEIGHT / 2 - 200;
        int cols = 8;

        for (int i = 0; i < globalPalette.count; i++)
        {
            float x = startX + (i % cols) * 85;
            float y = startY + (i / cols) * 85;
            sf::RectangleShape rect(sf::Vector2f(80, 80));
            rect.setPosition(x, y);
            rect.setFillColor(globalPalette.colors[i].toSFML());
            rect.setOutlineThickness(2);
            rect.setOutlineColor(Theme::OUTLINE);
            w.draw(rect);

            const LogicColor &color = globalPalette.colors[i];

            string rawName = color.name;
            string wrappedName = "";
            string currentLine = "";
            sf::Text tempText("", *fontPtr, 10);

            for (size_t k = 0; k < rawName.length(); ++k)
            {
                char c = rawName[k];
                tempText.setString(currentLine + c);
                if (tempText.getLocalBounds().width > 68.0f)
                {
                    wrappedName += currentLine + "\n";
                    currentLine = "";
                    if (c != ' ')
                    {
                        currentLine += c;
                    }
                }
                else
                {
                    currentLine += c;
                }
            }
            wrappedName += currentLine;

            sf::Text nameT(wrappedName, *fontPtr, 10);
            nameT.setPosition(x + 5, y + 5);
            if (color.brightness() < 128)
            {
                nameT.setFillColor(sf::Color(255, 255, 255, 200));
            }
            else
            {
                nameT.setFillColor(sf::Color(0, 0, 0, 180));
            }
            w.draw(nameT);

            sf::Text t(color.hex, *fontPtr, 10);
            t.setPosition(x + 5, y + 65);
            t.setFillColor(sf::Color(0, 0, 0, 150));
            w.draw(t);
        }
    }
};

class HistoryView
{
    sf::RectangleShape panel;
    sf::Text title;
    SimpleButton btnBack;
    sf::Font *fontRef;

public:
    bool isActive;
    void init(sf::Font &font)
    {
        fontRef = &font;
        isActive = false;

        float pW = SCREEN_WIDTH * 0.75f;
        float pH = SCREEN_HEIGHT * 0.75f;

        panel.setSize({pW, pH});
        panel.setOrigin(pW / 2, pH / 2);
        panel.setFillColor(Theme::BG_PANEL);
        panel.setOutlineThickness(1);
        panel.setOutlineColor(Theme::OUTLINE);

        title.setFont(font);
        title.setString("Recent Palettes");
        title.setCharacterSize(28);
        title.setFillColor(Theme::TEXT_DARK);
        title.setStyle(sf::Text::Bold);

        btnBack.setup(SCREEN_WIDTH / 2 - 50, SCREEN_HEIGHT / 2 + pH / 2 - 60, 100, 40, "Close", font);
    }
    void show() { isActive = true; }
    void update(sf::Vector2f mouse, bool click)
    {
        if (!isActive)
        {
            return;
        }
        panel.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
        float pH = panel.getSize().y;
        title.setPosition(SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT / 2 - pH / 2 + 40);
        if (btnBack.clicked(mouse, click))
        {
            isActive = false;
        }
    }
    void draw(sf::RenderWindow &w)
    {
        if (!isActive)
        {
            return;
        }
        w.draw(panel);
        w.draw(title);
        btnBack.draw(w);
        float startY = SCREEN_HEIGHT / 2 - 120;
        for (int i = 0; i < recentHistory.getSize(); i++)
        {
            sf::Text line(recentHistory.getDisplayString(i), *fontRef, 18);
            line.setFillColor(Theme::TEXT_DARK);
            line.setPosition(SCREEN_WIDTH / 2 - 200, startY + i * 40);
            w.draw(line);
        }
    }
};

class PaletteExplorer;

class LoadPaletteModal
{
    sf::RectangleShape panel, inputBox;
    sf::Text title, prompt, inputText;
    SimpleButton btnLoad, btnCancel;

public:
    bool isActive = false;
    string buffer;

    void init(sf::Font &font)
    {
        float cx = SCREEN_WIDTH / 2;
        float cy = SCREEN_HEIGHT / 2;

        panel.setSize({500, 250});
        panel.setOrigin(250, 125);
        panel.setPosition(cx, cy);
        panel.setFillColor(Theme::BG_PANEL);
        panel.setOutlineThickness(1);
        panel.setOutlineColor(Theme::OUTLINE);

        title.setFont(font);
        title.setString("Load Palette to Edit");
        title.setCharacterSize(24);
        title.setFillColor(Theme::TEXT_DARK);
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin(tb.width / 2, tb.height / 2);
        title.setPosition(cx, cy - 70);

        prompt.setFont(font);
        prompt.setString("Enter Palette ID or Name:");
        prompt.setCharacterSize(16);
        prompt.setFillColor(Theme::TEXT_MUTED);
        prompt.setPosition(cx - 150, cy - 30);

        inputBox.setSize({300, 40});
        inputBox.setPosition(cx - 150, cy);
        inputBox.setFillColor(sf::Color::White);
        inputBox.setOutlineThickness(1);
        inputBox.setOutlineColor(Theme::OUTLINE);

        inputText.setFont(font);
        inputText.setCharacterSize(16);
        inputText.setFillColor(Theme::TEXT_DARK);
        inputText.setPosition(cx - 145, cy + 8);

        btnLoad.setup(cx - 110, cy + 60, 100, 35, "Load", font);
        btnCancel.setup(cx + 10, cy + 60, 100, 35, "Cancel", font);
    }

    void show()
    {
        isActive = true;
        buffer = "";
    }

    void update(sf::Vector2f mouse, bool click, bool enterPressed, UserLibrary &library, Palette &globalPal, PaletteWorkspace &ws, sf::Sound &sound)
    {
        if (!isActive)
        {
            return;
        }

        inputText.setString(buffer + "|");

        if (btnLoad.clicked(mouse, click) || enterPressed)
        {
            sound.play();
            int idx = library.findIndex(buffer);
            if (idx != -1)
            {
                HistoryEntry entry = library.getEntry(idx);
                globalPal = Palette();
                globalPal.id = entry.id;
                globalPal.name = entry.name;
                for (int i = 0; i < entry.colorCount; i++)
                {
                    globalPal.addColor(entry.colors[i]);
                }

                ws.show("Edit ");
                isActive = false;
                globalNotify.show("Palette Loaded!");
            }
            else
            {
                globalNotify.show("Palette not found in Library!");
            }
        }

        if (btnCancel.clicked(mouse, click))
        {
            isActive = false;
        }
    }

    void draw(sf::RenderWindow &w)
    {
        if (!isActive)
        {
            return;
        }
        w.draw(panel);
        w.draw(title);
        w.draw(prompt);
        w.draw(inputBox);
        w.draw(inputText);
        btnLoad.draw(w);
        btnCancel.draw(w);
    }
};

class AddColorModal
{
    sf::RectangleShape panel, inputBox;
    sf::Text title, prompt, inputText, textOr;
    SimpleButton btnCreateNew, btnSelectExisting;
    SimpleButton btnConfirmAdd, btnBack;
    SimpleButton btnCancel;

    LogicColor targetColor;
    int state;

public:
    bool isActive = false;
    string buffer;

    void init(sf::Font &font)
    {
        float cx = SCREEN_WIDTH / 2;
        float cy = SCREEN_HEIGHT / 2;

        panel.setSize({500, 300});
        panel.setOrigin(250, 150);
        panel.setPosition(cx, cy);
        panel.setFillColor(Theme::BG_PANEL);
        panel.setOutlineThickness(1);
        panel.setOutlineColor(Theme::OUTLINE);

        title.setFont(font);
        title.setCharacterSize(22);
        title.setFillColor(Theme::TEXT_DARK);

        btnCreateNew.setup(cx - 120, cy - 30, 240, 40, "Create New Palette", font);
        btnSelectExisting.setup(cx - 120, cy + 30, 240, 40, "Add to Existing Palette", font);

        prompt.setFont(font);
        prompt.setString("Enter Palette ID or Name:");
        prompt.setCharacterSize(16);
        prompt.setFillColor(Theme::TEXT_MUTED);
        prompt.setPosition(cx - 150, cy - 40);

        inputBox.setSize({300, 40});
        inputBox.setPosition(cx - 150, cy - 10);
        inputBox.setFillColor(sf::Color::White);
        inputBox.setOutlineThickness(1);
        inputBox.setOutlineColor(Theme::OUTLINE);

        inputText.setFont(font);
        inputText.setCharacterSize(16);
        inputText.setFillColor(Theme::TEXT_DARK);
        inputText.setPosition(cx - 145, cy - 2);

        btnConfirmAdd.setup(cx - 110, cy + 60, 100, 35, "Add Color", font);
        btnBack.setup(cx + 10, cy + 60, 100, 35, "Back", font);

        btnCancel.setup(cx - 50, cy + 110, 100, 30, "Cancel", font);
    }

    void show(const LogicColor &c)
    {
        isActive = true;
        state = 0;
        targetColor = c;
        buffer = "";

        title.setString("Add Color: " + c.name);
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin(tb.width / 2, tb.height / 2);
        title.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 110);
    }

    void draw(sf::RenderWindow &w)
    {
        if (!isActive)
        {
            return;
        }
        w.draw(panel);
        w.draw(title);

        if (state == 0)
        {
            btnCreateNew.draw(w);
            btnSelectExisting.draw(w);
        }
        else
        {
            w.draw(prompt);
            w.draw(inputBox);
            w.draw(inputText);
            btnConfirmAdd.draw(w);
            btnBack.draw(w);
        }
        btnCancel.draw(w);
    }

    void update(sf::Vector2f mouse, bool click, bool enterPressed, UserLibrary &library, RecentQueue &history, Palette &globalPal, PaletteWorkspace &ws, PaletteExplorer &explorer);
};

class PaletteExplorer
{
    sf::Font *fontRef;
    int currentPage, itemsPerPage, totalPages;
    sf::RectangleShape container;
    SimpleButton btnNext, btnPrev, btnBack, btnToggleFav;
    sf::Text pageIndicator;
    bool showFavoritesOnly;
    // Replaced set<int> with bool array
    bool isFavorite[PRESET_COUNT];
    LogicColor selectedColor;
    bool hasSelection;
    SimpleButton btnAddSel, btnCopySel;

public:
    bool isActive;
    bool requestLoadWorkspace;

    void init(sf::Font &font)
    {
        fontRef = &font;
        isActive = false;
        requestLoadWorkspace = false;
        currentPage = 0;
        itemsPerPage = 4;
        totalPages = 30 / itemsPerPage;
        showFavoritesOnly = false;
        hasSelection = false;

        for (int i = 0; i < PRESET_COUNT; i++)
        {
            isFavorite[i] = false;
        }

        float pW = SCREEN_WIDTH * 0.75f;
        float pH = SCREEN_HEIGHT * 0.75f;

        container.setSize({pW, pH});
        container.setOrigin(pW / 2, pH / 2);
        container.setFillColor(Theme::BG_PANEL);
        container.setOutlineThickness(1);
        container.setOutlineColor(Theme::OUTLINE);

        float cx = SCREEN_WIDTH / 2;
        float cy = SCREEN_HEIGHT / 2;
        float bottomY = cy + pH / 2 - 60;

        btnPrev.setup(cx - 250, bottomY, 80, 40, "< Prev", font);
        btnNext.setup(cx + 170, bottomY, 80, 40, "Next >", font);
        btnBack.setup(cx - 50, bottomY, 80, 40, "Close", font);
        btnToggleFav.setup(cx + pW / 2 - 100, cy - pH / 2 + 20, 80, 30, "Favs: Off", font);

        btnAddSel.setup(cx - 100, bottomY - 50, 120, 30, "Add to Palette", font);
        btnCopySel.setup(cx + 30, bottomY - 50, 100, 30, "Copy Hex", font);

        pageIndicator.setFont(font);
        pageIndicator.setFillColor(Theme::TEXT_MUTED);
        pageIndicator.setCharacterSize(16);
    }

    void update(sf::Vector2f mouse, bool click, AddColorModal &modal, sf::Sound &sound, sf::Sound &sound2)
    {
        if (!isActive)
        {
            return;
        }
        container.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);

        if (btnToggleFav.clicked(mouse, click))
        {
            showFavoritesOnly = !showFavoritesOnly;
            btnToggleFav.text.setString(showFavoritesOnly ? "Favs: On" : "Favs: Off");
            currentPage = 0;
        }

        if (!showFavoritesOnly)
        {
            if (btnNext.clicked(mouse, click))
            {
                if (currentPage < totalPages)
                {
                    sound.play();
                    currentPage++;
                }
            }
            if (btnPrev.clicked(mouse, click))
            {
                if (currentPage > 0)
                {
                    sound.play();
                    currentPage--;
                }
            }
        }

        if (btnBack.clicked(mouse, click))
        {
            isActive = false;
            hasSelection = false;
        }

        // Replacing vector with array
        int displayIndices[PRESET_COUNT];
        int displayCount = 0;

        if (showFavoritesOnly)
        {
            for (int i = 0; i < PRESET_COUNT; i++)
            {
                if (isFavorite[i])
                {
                    displayIndices[displayCount++] = i;
                }
            }
        }
        else
        {
            for (int i = 0; i < PRESET_COUNT; i++)
            {
                displayIndices[displayCount++] = i;
            }
        }

        int startIdx = currentPage * itemsPerPage;
        float startX = container.getPosition().x - 250;
        float startY = container.getPosition().y - 180;

        for (int i = 0; i < itemsPerPage; i++)
        {
            int listIdx = startIdx + i;
            if (listIdx >= displayCount)
            {
                break;
            }
            int realIdx = displayIndices[listIdx];

            float px = startX + (i % 2) * 320;
            float py = startY + (i / 2) * 160;

            sf::FloatRect loadRect(px, py + 90, 80, 25);
            sf::FloatRect favRect(px + 90, py + 90, 60, 25);

            bool hoverLoad = loadRect.contains(mouse);
            if (hoverLoad && click)
            {
                globalPalette = Palette();
                globalPalette.id = generateNextPaletteID();
                globalPalette.name = globalPresets[realIdx].title;
                for (int c = 0; c < 5; c++)
                {
                    globalPalette.addColor(globalPresets[realIdx].cols[c]);
                }
                requestLoadWorkspace = true;
                isActive = false;
                return;
            }

            bool hoverFav = favRect.contains(mouse);
            if (hoverFav && click)
            {
                         sound2.play();
                isFavorite[realIdx] = !isFavorite[realIdx];
            }

            for (int j = 0; j < 5; j++)
            {
                sf::FloatRect swatchRect(px + (j * 52), py, 50, 80);
                if (swatchRect.contains(mouse) && click)
                {
                    selectedColor = globalPresets[realIdx].cols[j];
                    hasSelection = true;
                }
            }
        }

        if (hasSelection)
        {
            if (btnAddSel.clicked(mouse, click))
            {
                modal.show(selectedColor);
            }
            if (btnCopySel.clicked(mouse, click))
            {
                sf::Clipboard::setString(selectedColor.hex);
                globalNotify.show("Hex Copied!");
            }
        }
    }

    void draw(sf::RenderWindow &w)
    {
        if (!isActive)
        {
            return;
        }
        w.draw(container);

        int displayIndices[PRESET_COUNT];
        int displayCount = 0;

        if (showFavoritesOnly)
        {
            for (int i = 0; i < PRESET_COUNT; i++)
            {
                if (isFavorite[i])
                {
                    displayIndices[displayCount++] = i;
                }
            }
        }
        else
        {
            for (int i = 0; i < PRESET_COUNT; i++)
            {
                displayIndices[displayCount++] = i;
            }
        }

        int startIdx = currentPage * itemsPerPage;
        float startX = container.getPosition().x - 250;
        float startY = container.getPosition().y - 180;

        for (int i = 0; i < itemsPerPage; i++)
        {
            int listIdx = startIdx + i;
            if (listIdx >= displayCount)
            {
                break;
            }
            int realIdx = displayIndices[listIdx];

            float px = startX + (i % 2) * 320;
            float py = startY + (i / 2) * 160;

            sf::Text title(globalPresets[realIdx].title, *fontRef, 18);
            title.setFillColor(Theme::TEXT_DARK);
            title.setPosition(px, py - 30);
            w.draw(title);

            for (int j = 0; j < 5; j++)
            {
                sf::RectangleShape swatch(sf::Vector2f(50, 80));
                swatch.setPosition(px + (j * 52), py);
                swatch.setFillColor(globalPresets[realIdx].cols[j].toSFML());
                swatch.setOutlineThickness(1);
                if (hasSelection && selectedColor.hex == globalPresets[realIdx].cols[j].hex)
                {
                    swatch.setOutlineColor(Theme::BTN_ACTIVE);
                }
                else
                {
                    swatch.setOutlineColor(sf::Color(200, 200, 200));
                }
                w.draw(swatch);
            }

            sf::RectangleShape loadBtn({80, 25});
            loadBtn.setPosition(px, py + 90);
            loadBtn.setFillColor(Theme::OUTLINE);
            w.draw(loadBtn);
            sf::Text loadTx("Load", *fontRef, 12);
            loadTx.setPosition(px + 25, py + 95);
            w.draw(loadTx);

            sf::RectangleShape favBtn({60, 25});
            favBtn.setPosition(px + 90, py + 90);
            bool isFav = isFavorite[realIdx];
            favBtn.setFillColor(isFav ? Theme::BTN_ACTIVE : Theme::OUTLINE);
            w.draw(favBtn);
            sf::Text favTx(isFav ? "Starred" : "Star", *fontRef, 12);
            favTx.setPosition(px + 105, py + 95);
            w.draw(favTx);
        }

        if (!showFavoritesOnly)
        {
            btnNext.draw(w);
            btnPrev.draw(w);
            pageIndicator.setString("Page " + to_string(currentPage + 1));
            pageIndicator.setPosition(container.getPosition().x - 20, container.getPosition().y - container.getSize().y / 2 + 30);
            w.draw(pageIndicator);
        }
        btnBack.draw(w);
        btnToggleFav.draw(w);

        if (hasSelection)
        {
            sf::RectangleShape panel({400, 60});
            panel.setOrigin(200, 30);
            panel.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 200);
            panel.setFillColor(sf::Color(250, 250, 250));
            panel.setOutlineThickness(2);
            panel.setOutlineColor(Theme::BTN_ACTIVE);
            w.draw(panel);
            sf::RectangleShape selSwatch({40, 40});
            selSwatch.setPosition(SCREEN_WIDTH / 2 - 180, SCREEN_HEIGHT / 2 + 180);
            selSwatch.setFillColor(selectedColor.toSFML());
            selSwatch.setOutlineThickness(1);
            selSwatch.setOutlineColor(sf::Color::Black);
            w.draw(selSwatch);
            sf::Text info(selectedColor.name + "\n" + selectedColor.hex, *fontRef, 14);
            info.setFillColor(Theme::TEXT_DARK);
            info.setPosition(SCREEN_WIDTH / 2 - 130, SCREEN_HEIGHT / 2 + 180);
            w.draw(info);
            btnAddSel.draw(w);
            btnCopySel.draw(w);
        }
    }
    void show()
    {
        isActive = true;
        currentPage = 0;
        hasSelection = false;
        requestLoadWorkspace = false;
    }
};

void AddColorModal::update(sf::Vector2f mouse, bool click, bool enterPressed, UserLibrary &library, RecentQueue &history, Palette &globalPal, PaletteWorkspace &ws, PaletteExplorer &explorer)
{
    if (!isActive)
    {
        return;
    }

    if (btnCancel.clicked(mouse, click))
    {
        isActive = false;
        return;
    }

    if (state == 0)
    {
        if (btnCreateNew.clicked(mouse, click))
        {
            Palette p;
            p.id = generateNextPaletteID();
            p.name = "New Palette " + to_string(rand() % 1000);
            p.addColor(targetColor);
            library.saveOrUpdate(p);
            history.save(p);

            globalPal = p;
            ws.show("Edit ");
            isActive = false;
            explorer.isActive = false;
            globalNotify.show("Created & Editing!");
        }
        else if (btnSelectExisting.clicked(mouse, click))
        {
            state = 1;
            buffer = "";
        }
    }
    else if (state == 1)
    {
        inputText.setString(buffer + "|");

        if (btnConfirmAdd.clicked(mouse, click) || enterPressed)
        {
            int idx = library.findIndex(buffer);
            if (idx != -1)
            {
                HistoryEntry &entry = library.getEntry(idx);
                Palette p;
                p.id = entry.id;
                p.name = entry.name;
                for (int c = 0; c < entry.colorCount; c++)
                {
                    p.addColor(entry.colors[c]);
                }

                int res = p.addColor(targetColor);

                if (res == 0)
                {
                    library.saveOrUpdate(p);
                    history.save(p);
                    globalNotify.show("Added to " + p.name + "!");
                    isActive = false;
                }
                else if (res == 1)
                {
                    globalNotify.show("Palette Full!");
                }
                else if (res == 2)
                {
                    globalNotify.show("Color Exists!");
                }
            }
            else
            {
                globalNotify.show("Palette Not Found!");
            }
        }

        if (btnBack.clicked(mouse, click))
        {
            state = 0;
        }
    }
}

class MyPalettesView
{
    sf::Font *fontRef;
    int currentPage, itemsPerPage;
    sf::RectangleShape container;
    SimpleButton btnNext, btnPrev, btnBack;
    sf::Text pageIndicator;
    bool requestLoadWorkspace;

public:
    bool isActive;

    void init(sf::Font &font)
    {
        fontRef = &font;
        isActive = false;
        requestLoadWorkspace = false;
        currentPage = 0;
        itemsPerPage = 4;

        float pW = SCREEN_WIDTH * 0.75f;
        float pH = SCREEN_HEIGHT * 0.75f;

        container.setSize({pW, pH});
        container.setOrigin(pW / 2, pH / 2);
        container.setFillColor(Theme::BG_PANEL);
        container.setOutlineThickness(1);
        container.setOutlineColor(Theme::OUTLINE);

        float cx = SCREEN_WIDTH / 2;
        float cy = SCREEN_HEIGHT / 2;
        float bottomY = cy + pH / 2 - 60;

        btnPrev.setup(cx - 200, bottomY, 100, 40, "< Prev", font);
        btnNext.setup(cx + 100, bottomY, 100, 40, "Next >", font);
        btnBack.setup(cx - 50, bottomY, 100, 40, "Close", font);

        pageIndicator.setFont(font);
        pageIndicator.setFillColor(Theme::TEXT_MUTED);
        pageIndicator.setCharacterSize(16);
    }

    void update(sf::Vector2f mouse, bool click, UserLibrary &lib, Palette &globalPal, PaletteWorkspace &ws, ConfirmationModal &confirmModal)
    {
        if (!isActive)
        {
            return;
        }
        container.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);

        int totalItems = lib.getSize();
        int totalPages = (totalItems + itemsPerPage - 1) / itemsPerPage;
        if (totalPages == 0)
        {
            totalPages = 1;
        }

        if (btnNext.clicked(mouse, click))
        {
            if (currentPage < totalPages - 1)
            {
                currentPage++;
            }
        }
        if (btnPrev.clicked(mouse, click))
        {
            if (currentPage > 0)
            {
                currentPage--;
            }
        }
        if (btnBack.clicked(mouse, click))
        {
            isActive = false;
        }

        int startIdx = currentPage * itemsPerPage;
        float startX = container.getPosition().x - 250;
        float startY = container.getPosition().y - 180;

        for (int i = 0; i < itemsPerPage; i++)
        {
            int idx = startIdx + i;
            if (idx >= totalItems)
            {
                break;
            }

            HistoryEntry &entry = lib.getEntry(idx);

            float px = startX + (i % 2) * 320;
            float py = startY + (i / 2) * 160;

            sf::FloatRect cardRect(px, py - 30, 260, 140);
            sf::FloatRect delRect(px + 230, py - 35, 25, 25);
            if (delRect.contains(mouse) && click)
            {
                confirmModal.show(0, idx, entry.id);
                return;
            }

            if (cardRect.contains(mouse) && click)
            {
                globalPal = Palette();
                globalPal.id = entry.id;
                globalPal.name = entry.name;
                for (int c = 0; c < entry.colorCount; c++)
                {
                    globalPal.addColor(entry.colors[c]);
                }

                ws.show("Edit ");
                isActive = false;
                globalNotify.show("Palette Loaded!");
            }
        }
    }

    void draw(sf::RenderWindow &w, UserLibrary &lib)
    {
        if (!isActive)
        {
            return;
        }
        w.draw(container);

        int totalItems = lib.getSize();
        int totalPages = (totalItems + itemsPerPage - 1) / itemsPerPage;
        if (totalPages == 0)
        {
            totalPages = 1;
        }

        int startIdx = currentPage * itemsPerPage;
        float startX = container.getPosition().x - 250;
        float startY = container.getPosition().y - 180;

        if (totalItems == 0)
        {
            sf::Text emptyMsg("No Palettes Created Yet.", *fontRef, 20);
            emptyMsg.setFillColor(Theme::TEXT_MUTED);
            sf::FloatRect b = emptyMsg.getLocalBounds();
            emptyMsg.setOrigin(b.width / 2, b.height / 2);
            emptyMsg.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
            w.draw(emptyMsg);
        }

        for (int i = 0; i < itemsPerPage; i++)
        {
            int idx = startIdx + i;
            if (idx >= totalItems)
            {
                break;
            }

            HistoryEntry &entry = lib.getEntry(idx);
            float px = startX + (i % 2) * 320;
            float py = startY + (i / 2) * 160;

            sf::Text title(entry.name + " (" + entry.id + ")", *fontRef, 18);
            title.setFillColor(Theme::TEXT_DARK);
            title.setPosition(px, py - 30);
            w.draw(title);

            sf::RectangleShape delBtn(sf::Vector2f(25, 25));
            delBtn.setPosition(px + 230, py - 35);
            delBtn.setFillColor(Theme::DANGER); // Uses the Red color defined in Theme
            delBtn.setOutlineThickness(1);
            delBtn.setOutlineColor(Theme::OUTLINE);
            w.draw(delBtn);

            sf::Text xText("X", *fontRef, 14);
            xText.setFillColor(sf::Color::White);
            sf::FloatRect xb = xText.getLocalBounds();
            xText.setOrigin(xb.width / 2, xb.height / 2);
            // Center the X inside the box
            xText.setPosition(px + 230 + 12.5f, py - 35 + 10.0f);
            w.draw(xText);

            for (int j = 0; j < 5; j++)
            {
                if (j >= entry.colorCount)
                {
                    break;
                }
                sf::RectangleShape swatch(sf::Vector2f(50, 80));
                swatch.setPosition(px + (j * 52), py);
                swatch.setFillColor(entry.colors[j].toSFML());
                swatch.setOutlineThickness(1);
                swatch.setOutlineColor(sf::Color(200, 200, 200));
                w.draw(swatch);
            }
        }

        btnNext.draw(w);
        btnPrev.draw(w);
        btnBack.draw(w);
        pageIndicator.setString("Page " + to_string(currentPage + 1) + " / " + to_string(totalPages));
        pageIndicator.setPosition(container.getPosition().x - 40, container.getPosition().y - container.getSize().y / 2 + 30);
        w.draw(pageIndicator);
    }

    void show()
    {
        isActive = true;
        currentPage = 0;
    }
};

struct ColorDrop
{
    sf::CircleShape shape;
    sf::Vector2f velocity;
    sf::Color color;
    bool active, hasMixed;
    ColorDrop() : active(false) {}
    void spawn(float x, float y, sf::Color c)
    {
        active = true;
        hasMixed = false;
        color = c;
        shape.setRadius(12.0f);
        shape.setOrigin(12, 12);
        shape.setPosition(x, y);
        shape.setFillColor(c);
        shape.setOutlineThickness(2);
        shape.setOutlineColor(sf::Color(255, 255, 255, 150));
        velocity.x = (rand() % 40 - 20) / 20.0f;
        velocity.y = 0;
    }
    void update()
    {
        velocity.y += 0.25f;
        shape.move(velocity);
    }
};

struct Bubble
{
    sf::CircleShape shape;
    float speed, wobble;
    void spawn(float x, float y)
    {
        float r = (rand() % 40) / 10.0f + 2.0f;
        shape.setRadius(r);
        shape.setOrigin(r, r);
        shape.setPosition(x, y);
        shape.setFillColor(sf::Color(255, 255, 255, 100));
        speed = (rand() % 10 + 5) / 40.0f;
        wobble = (rand() % 100) / 10.0f;
    }
    void update()
    {
        shape.move(0, speed);
        shape.move(sin(shape.getPosition().y * 0.05f + wobble) * 0.5f, 0);
    }
};

class MixingGlass
{
    sf::RectangleShape body, straw, highlight;
    sf::Vertex liquidVerts[100];
    sf::CircleShape eyeL, eyeR, blushL, blushR, mouth;
    Bubble bubbles[MAX_BUBBLES];
    int bubbleCount;
    float x, y, width, height, fillLevel;
    sf::Color liquidColor;
    float currentY, targetY;

    float lastBubbleTime;

public:
    MixingGlass(float startX, float startY) : x(startX), y(startY), currentY(startY), targetY(startY),
                                              width(160), height(220), fillLevel(0.0f), liquidColor(Theme::LIQUID_BASE), bubbleCount(0), lastBubbleTime(0.0f)
    {
        body.setSize({width, height});
        body.setOrigin(width / 2, height);
        body.setFillColor(sf::Color(255, 255, 255, 40));
        body.setOutlineThickness(4.0f);
        body.setOutlineColor(Theme::OUTLINE);
        highlight.setSize({10, height - 20});
        highlight.setFillColor(sf::Color(255, 255, 255, 100));
        straw.setSize({20, 300});
        straw.setOrigin(10, 300);
        straw.setRotation(12);
        straw.setFillColor(sf::Color(255, 170, 190));

        eyeL.setRadius(5);
        eyeL.setOrigin(5, 5);
        eyeL.setFillColor(Theme::OUTLINE);
        eyeR.setRadius(5);
        eyeR.setOrigin(5, 5);
        eyeR.setFillColor(Theme::OUTLINE);
        blushL.setRadius(9);
        blushL.setOrigin(9, 9);
        blushL.setFillColor(sf::Color(255, 160, 180, 180));
        blushR.setRadius(9);
        blushR.setOrigin(9, 9);
        blushR.setFillColor(sf::Color(255, 160, 180, 180));
        mouth.setRadius(6);
        mouth.setOrigin(6, 0);
        mouth.setScale(1.0f, 0.5f);
        mouth.setFillColor(Theme::OUTLINE);
    }
    void addLiquid(sf::Color c)
    {
        if (fillLevel < 0.85f)
        {
            fillLevel += 0.02f;
        }

        sf::Uint8 r = (liquidColor.r + c.r) / 2;
        sf::Uint8 g = (liquidColor.g + c.g) / 2;
        sf::Uint8 b = (liquidColor.b + c.b) / 2;
        liquidColor = sf::Color(r, g, b);
    }
    void dropDown() { targetY = SCREEN_HEIGHT + 400.0f; }
    void update(float time)
    {
        currentY = lerp(currentY, targetY, 0.05f);

        if (fillLevel > 0.05f && bubbleCount < MAX_BUBBLES)
        {
            if (time - lastBubbleTime > 0.4f)
            {
                float spawnY = currentY - (height * 0.9f);
                bubbles[bubbleCount++].spawn((x - width / 2 + 10) + rand() % (int)(width - 20), spawnY);
                lastBubbleTime = time;
            }
        }

        float surfaceY = currentY - (height * fillLevel);
        for (int i = 0; i <= 20; i++)
        {
            float ratio = (float)i / 20;
            float px = (x - width / 2) + ratio * width;
            float wave = (fillLevel < 0.05f) ? 0 : sin(time * 6.0f + ratio * 5.0f) * 4.0f;
            liquidVerts[i * 2] = sf::Vertex(sf::Vector2f(px, surfaceY + wave), sf::Color(255, 255, 255, 100));
            liquidVerts[i * 2 + 1] = sf::Vertex(sf::Vector2f(px, currentY), liquidColor);
        }

        for (int i = 0; i < bubbleCount;)
        {
            bubbles[i].update();
            if (bubbles[i].shape.getPosition().y > currentY - 5)
            {
                bubbles[i] = bubbles[bubbleCount - 1];
                bubbleCount--;
            }
            else
            {
                i++;
            }
        }

        body.setPosition(x, currentY);
        highlight.setPosition(x + width / 2 - 25, currentY - height + 10);
        straw.setPosition(x + 30, currentY - height + 50);

        float faceY = currentY - height / 2 + 10;
        eyeL.setPosition(x - 30, faceY);
        eyeR.setPosition(x + 30, faceY);
        blushL.setPosition(x - 45, faceY + 10);
        blushR.setPosition(x + 45, faceY + 10);
        mouth.setPosition(x, faceY + 5);
    }
    void draw(sf::RenderWindow &w)
    {
        w.draw(straw);
        w.draw(liquidVerts, 42, sf::PrimitiveType::TriangleStrip);
        for (int i = 0; i < bubbleCount; i++)
        {
            w.draw(bubbles[i].shape);
        }
        w.draw(body);
        w.draw(highlight);
        w.draw(blushL);
        w.draw(blushR);
        w.draw(eyeL);
        w.draw(eyeR);
        w.draw(mouth);
    }
    float getSurfaceY() { return currentY - (height * fillLevel); }
    float getFill() { return fillLevel; }
    float getY() { return currentY; }
};

class WebsiteUI
{
    sf::RectangleShape topBar, shadow;
    float navY;
    sf::Text heroTitle, heroDesc;
    sf::RectangleShape heroCard;

    

public:
    NavButton buttons[6];

    void init(sf::Font &font)
    {
        navY = -100.0f;
        topBar.setSize({(float)SCREEN_WIDTH, 60.0f});
        topBar.setFillColor(Theme::NAV_BAR);
        shadow.setSize({(float)SCREEN_WIDTH, 5.0f});
        shadow.setFillColor(sf::Color(0, 0, 0, 20));
        string texts[6] = {"CREATE", "EDIT", "HISTORY", "EXPLORE", "MY PALETTES", "EXIT"};
        for (int i = 0; i < 6; i++)
        {
            buttons[i].init(i * (SCREEN_WIDTH / 6.0f), SCREEN_WIDTH / 6.0f, texts[i], MENU_COLORS[i], font);
        }
        heroCard.setSize({600, 320});
        heroCard.setOrigin(300, 160);
        heroCard.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
        heroCard.setFillColor(sf::Color(255, 255, 255, 200));
        heroCard.setOutlineThickness(1);
        heroCard.setOutlineColor(Theme::OUTLINE);
        heroTitle.setFont(font);
        heroTitle.setCharacterSize(32);
        heroTitle.setFillColor(Theme::TEXT_DARK);
        heroTitle.setStyle(sf::Text::Bold);
        heroDesc.setFont(font);
        heroDesc.setCharacterSize(18);
        heroDesc.setFillColor(Theme::TEXT_MUTED);
        heroDesc.setLineSpacing(1.2f);

        updateHeroContent(-1);
    }

    int update(sf::Vector2f mouse, bool click, bool isOpen, sf::Sound &sound)
    {
        navY = lerp(navY, isOpen ? 0.0f : -100.0f, 0.08f);
        topBar.setPosition(0, navY);
        shadow.setPosition(0, navY + 60);
        int clickedIndex = -1;
        int hoverIndex = -1;
        for (int i = 0; i < 6; i++)
        {
            if (buttons[i].update(mouse, click, navY))
            {
                clickedIndex = i;
                sound.setPitch(1.0f);
                sound.play();
            }
        }
        for (int i = 0; i < 6; i++)
        {
            if (buttons[i].currentHeight > 80)
            {

                hoverIndex = i;

            }
        }
        updateHeroContent(hoverIndex);
        return clickedIndex;
    }

    void updateHeroContent(int index)
    {
        string t = "Welcome, Designer", d = "Select a tool from the menu above.";
        if (index == 0)
        {
            t = "Create Palette";
            d = "Name your palette & add colors using random generation or hex codes.";
        }
        else if (index == 1)
        {
            t = "Edit Existing";
            d = "Modify current palette. Use Undo/Redo Stacks.";
        }
        else if (index == 2)
        {
            t = "History";
            d = "View recent palettes (Queue).";
        }
        else if (index == 3)
        {
            t = "Explore";
            d = "Browse 30+ predefined templates.";
        }
        else if (index == 4)
        {
            t = "My Palettes";
            d = "View your saved palette collection.";
        }
        heroTitle.setString(t);
        sf::FloatRect b1 = heroTitle.getLocalBounds();
        heroTitle.setOrigin(b1.width / 2, b1.height / 2);
        heroTitle.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 50);
        heroDesc.setString(d);
        sf::FloatRect b2 = heroDesc.getLocalBounds();
        heroDesc.setOrigin(b2.width / 2, b2.height / 2);
        heroDesc.setPosition(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 20);
    }

    void draw(sf::RenderWindow &w)
    {
        if (navY > -90)
        {
            w.draw(heroCard);
            w.draw(heroTitle);
            w.draw(heroDesc);
            w.draw(topBar);
            w.draw(shadow);
            for (int i = 0; i < 6; i++)
            {
                buttons[i].draw(w);
            }
        }
    }
};

int main()
{
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    SCREEN_WIDTH = desktop.width;
    SCREEN_HEIGHT = desktop.height;
    sf::ContextSettings settings;
    settings.antialiasingLevel = 8;
    sf::RenderWindow window(desktop, "Palette Generator", sf::Style::Fullscreen, settings);
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.loadFromFile("arial.ttf"))
    {
        return -1;
    }
    sf::Texture bgTex;
    sf::Sprite bgSprite;
    bool hasBg = false;
    if (bgTex.loadFromFile("background.jpg"))
    {
        hasBg = true;
        bgSprite.setTexture(bgTex);
        float sX = (float)SCREEN_WIDTH / bgTex.getSize().x;
        float sY = (float)SCREEN_HEIGHT / bgTex.getSize().y;
        bgSprite.setScale(max(sX, sY), max(sX, sY));
    }

   // --- AUDIO SETUP ---
    sf::SoundBuffer popBuffer;
    sf::Sound popSound;

    // Make sure "pop.wav" is in the same folder as your .cpp file!
    if (popBuffer.loadFromFile("Sounds/pop.wav")) 
    {
        popSound.setBuffer(popBuffer);
        popSound.setVolume(70.0f); // Adjust volume (0 to 100)
    }
    else 
    {
        cout << "Error: Could not load pop.wav" << endl;
    }

    sf::SoundBuffer clickBuffer;
    sf::Sound click;
      if (clickBuffer.loadFromFile("Sounds/click.wav")) 
    {
        click.setBuffer(clickBuffer);
        click.setVolume(70.0f); // Adjust volume (0 to 100)
    }
    else 
    {
        cout << "Error: Could not load click.wav" << endl;
    }
    sf::SoundBuffer selectBuffer;
    sf::Sound select;
      if (selectBuffer.loadFromFile("Sounds/select.wav")) 
    {
        select.setBuffer(selectBuffer);
        select.setVolume(70.0f); // Adjust volume (0 to 100)
    }
    else 
    {
        cout << "Error: Could not load select.wav" << endl;
    }
    sf::SoundBuffer saveBuffer;
    sf::Sound save;
      if (saveBuffer.loadFromFile("Sounds/save.wav")) 
    {
    
        save.setBuffer(saveBuffer);
        save.setVolume(70.0f); // Adjust volume (0 to 100)
    }
    else 
    {
        cout << "Error: Could not load save.wav" << endl;
    }


     sf::SoundBuffer dltBuffer;
    sf::Sound dlt;
      if (dltBuffer.loadFromFile("Sounds/delete.wav")) 
    {
    
        dlt.setBuffer(dltBuffer);
        dlt.setVolume(70.0f); // Adjust volume (0 to 100)
    }
    else 
    {
        cout << "Error: Could not load delete.wav" << endl;
    }



    sf::RectangleShape overlay(sf::Vector2f(SCREEN_WIDTH, SCREEN_HEIGHT));
    overlay.setFillColor(sf::Color(255, 255, 255, 140));

    srand((unsigned)time(0));
    initGlobalPresets();
    MixingGlass glass(SCREEN_WIDTH / 2, SCREEN_HEIGHT * 0.65f);
    WebsiteUI website;
    website.init(font);

    // Init notification system first
    globalNotify.init(font);
    sf::Clock deltaClock;

    // Init Modals first
    LoadPaletteModal loadModal;
    loadModal.init(font);

    AddColorModal addColorModal;
    addColorModal.init(font);

    ConfirmationModal confirmModal;
    confirmModal.init(font); // Init confirm modal

    // Init Main Scenes
    PaletteExplorer explorer;
    explorer.init(font);
    PaletteWorkspace workspace;
    workspace.init(font);
    HistoryView history;
    history.init(font);
    MyPalettesView myPalettesView;
    myPalettesView.init(font);

    ColorDrop drops[MAX_DROPS];
    int dropCount = 0;

    // --- UPDATED LOADING & WELCOME TEXT ---
    sf::Text loading("mixing colors...", font, 20);
    loading.setFillColor(Theme::TEXT_DARK);
    sf::FloatRect lb = loading.getLocalBounds();
    loading.setOrigin(lb.width / 2, lb.height / 2);
    loading.setPosition(SCREEN_WIDTH / 2, glass.getY() + 40);

    // --- SPLIT TEXT FOR CENTER ALIGNMENT ---
    sf::Text welcome1("WELCOME TO", font, 24); // Slightly smaller top line
    welcome1.setStyle(sf::Text::Bold);
    sf::FloatRect b1 = welcome1.getLocalBounds();
    welcome1.setOrigin(b1.width / 2, b1.height / 2);

    sf::Text welcome2("PALETTE GENERATOR", font, 24); // Main text
    welcome2.setStyle(sf::Text::Bold);
    sf::FloatRect b2 = welcome2.getLocalBounds();
    welcome2.setOrigin(b2.width / 2, b2.height / 2);

    // Start Invisible
    sf::Color wc = Theme::GRAY;
    wc.a = 0;
    welcome1.setFillColor(wc);
    welcome2.setFillColor(wc);

    // Base Y Position (Under the glass)
    float textBaseY = glass.getY() + 50;
    enum State
    {
        STATE_SPLASH,
        STATE_MENU
    };
    State state = STATE_SPLASH;
    sf::Clock clock, spawnTimer;
    bool mixed = false;

    while (window.isOpen())
    {
        float time = clock.getElapsedTime().asSeconds();
        float dt = deltaClock.restart().asSeconds();
        globalNotify.update(dt);

        sf::Vector2f mousePos((float)sf::Mouse::getPosition(window).x, (float)sf::Mouse::getPosition(window).y);
        bool clicked = false;
        bool enterPressed = false; // Reset every frame

        sf::Event ev;
        while (window.pollEvent(ev))
        {
            if (ev.type == sf::Event::Closed)
            {
                window.close();
            }
            if (ev.type == sf::Event::KeyPressed && ev.key.code == sf::Keyboard::Escape)
            {
                if (workspace.isActive)
                {
                    workspace.isActive = false;
                }
                else if (explorer.isActive)
                {
                    explorer.isActive = false;
                }
                else if (history.isActive)
                {
                    history.isActive = false;
                }
                else if (myPalettesView.isActive)
                {
                    myPalettesView.isActive = false;
                }
                else if (loadModal.isActive)
                {
                    loadModal.isActive = false;
                }
                else if (addColorModal.isActive)
                {
                    addColorModal.isActive = false;
                }
                else if (confirmModal.isActive)
                {
                    confirmModal.isActive = false;
                }
                else
                {
                    window.close();
                }
            }
            if (ev.type == sf::Event::MouseButtonPressed)
            {
                clicked = true;
            }
            if (ev.type == sf::Event::KeyPressed && ev.key.code == sf::Keyboard::Enter)
            {
                enterPressed = true;
            }

            // --- PASTE SUPPORT (Ctrl+V) ---
            if (ev.type == sf::Event::KeyPressed && ev.key.code == sf::Keyboard::V && ev.key.control)
            {
                if (workspace.isActive)
                {
                    string clip = sf::Clipboard::getString().toAnsiString();
                    if (workspace.hexIsFocused)
                    {
                        for (char c : clip)
                        {
                            if (workspace.hexBuffer.length() < 7 && (isxdigit(c) || c == '#'))
                            {
                                workspace.hexBuffer += c;
                            }
                        }
                    }
                    else if (workspace.nameIsFocused)
                    {
                        for (char c : clip)
                        {
                            if (workspace.nameBuffer.length() < 30 && (isalnum(c) || c == ' '))
                            {
                                workspace.nameBuffer += c;
                            }
                        }
                    }
                }
            }

            // --- RIGHT CLICK PASTE ---
            if (ev.type == sf::Event::MouseButtonPressed && ev.mouseButton.button == sf::Mouse::Right)
            {
                if (workspace.isActive)
                {
                    sf::Vector2f mPos((float)ev.mouseButton.x, (float)ev.mouseButton.y);
                    if (workspace.hexInputBox.getGlobalBounds().contains(mPos))
                    {
                        workspace.hexIsFocused = true;
                        workspace.nameIsFocused = false;
                        string clip = sf::Clipboard::getString().toAnsiString();
                        for (char c : clip)
                        {
                            if (workspace.hexBuffer.length() < 7 && (isxdigit(c) || c == '#'))
                            {
                                workspace.hexBuffer += c;
                            }
                        }
                    }
                    else if (workspace.nameInputBox.getGlobalBounds().contains(mPos))
                    {
                        workspace.nameIsFocused = true;
                        workspace.hexIsFocused = false;
                        string clip = sf::Clipboard::getString().toAnsiString();
                        for (char c : clip)
                        {
                            if (workspace.nameBuffer.length() < 30 && (isalnum(c) || c == ' '))
                            {
                                workspace.nameBuffer += c;
                            }
                        }
                    }
                }
            }

            // --- TEXT INPUT HANDLING ---
            if (ev.type == sf::Event::TextEntered && ev.text.unicode < 128)
            {
                char typedChar = static_cast<char>(ev.text.unicode);

                // 1. WORKSPACE INPUTS
                if (workspace.isActive)
                {
                    if (ev.text.unicode == '\b')
                    {
                        if (workspace.hexIsFocused && !workspace.hexBuffer.empty())
                        {
                            workspace.hexBuffer.pop_back();
                        }
                        else if (workspace.nameIsFocused && !workspace.nameBuffer.empty())
                        {
                            workspace.nameBuffer.pop_back();
                        }
                    }
                    else if (ev.text.unicode != '\r' && ev.text.unicode != '\n')
                    {
                        if (workspace.hexIsFocused)
                        {
                            if (workspace.hexBuffer.length() < 7 && (isxdigit(typedChar) || typedChar == '#'))
                            {
                                workspace.hexBuffer += typedChar;
                            }
                        }
                        else if (workspace.nameIsFocused)
                        {
                            if (workspace.nameBuffer.length() < 30 && (isalnum(typedChar) || typedChar == ' '))
                            {
                                workspace.nameBuffer += typedChar;
                            }
                        }
                    }
                }
                // 2. LOAD MODAL INPUTS
                else if (loadModal.isActive)
                {
                    if (ev.text.unicode == '\b')
                    {
                        if (!loadModal.buffer.empty())
                        {
                            loadModal.buffer.pop_back();
                        }
                    }
                    else if (ev.text.unicode != '\r' && ev.text.unicode != '\n')
                    {
                        if (loadModal.buffer.length() < 20)
                        {
                            loadModal.buffer += typedChar;
                        }
                    }
                }
                // 3. ADD COLOR MODAL INPUTS
                else if (addColorModal.isActive)
                {
                    if (ev.text.unicode == '\b')
                    {
                        if (!addColorModal.buffer.empty())
                        {
                            addColorModal.buffer.pop_back();
                        }
                    }
                    else if (ev.text.unicode != '\r' && ev.text.unicode != '\n')
                    {
                        if (addColorModal.buffer.length() < 20)
                        {
                            addColorModal.buffer += typedChar;
                        }
                    }
                }
            }
        }

        if (state == STATE_SPLASH)
        {
            // --- 1. ANIMATION LOGIC (Bobbing Up & Down) ---
            float bobOffset = std::sin(time * 3.0f) * 5.0f;
            welcome1.setPosition(SCREEN_WIDTH / 2, textBaseY + bobOffset);
            welcome2.setPosition(SCREEN_WIDTH / 2, textBaseY + 35 + bobOffset);

            if (!mixed)
            {
                if (glass.getFill() < 0.85f && spawnTimer.getElapsedTime().asSeconds() > 0.1f)
                {
                    if (dropCount < MAX_DROPS)
                    {
                        drops[dropCount++].spawn(SCREEN_WIDTH / 2 + (rand() % 60 - 30), -50, INGREDIENTS[rand() % 5]);
                    }
                    spawnTimer.restart();
                }
                else if (glass.getFill() >= 0.85f)
                {
                    mixed = true;
                }

                float s = 1.0f + std::sin(time * 5.0f) * 0.05f;
                loading.setScale(s, s);
            }

            if (mixed)
            {
                // Fade out Loading
                sf::Color lc = loading.getFillColor();
                if (lc.a > 5)
                {
                    lc.a -= 5;
                    loading.setFillColor(lc);
                }

                // Fade in Welcome (Both lines)
                sf::Color c = welcome1.getFillColor();
                if (c.a < 250)
                {
                    c.a += 2;
                    welcome1.setFillColor(c);
                    welcome2.setFillColor(c);
                }

                if (c.a > 50 && clicked)
                {
                    click.play();
                    state = STATE_MENU;
                }
            }
        }
        else if (state == STATE_MENU)
        {
            glass.dropDown();

            // Fade out Welcome Text if switching state
            sf::Color c = welcome1.getFillColor();
            if (c.a > 0)
            {
                c.a -= 10;
                welcome1.setFillColor(c);
                welcome2.setFillColor(c);

                // Keep bobbing animation while fading out for smoothness
                float bobOffset = std::sin(time * 3.0f) * 5.0f;
                welcome1.setPosition(SCREEN_WIDTH / 2, textBaseY + bobOffset);
                welcome2.setPosition(SCREEN_WIDTH / 2, textBaseY + 35 + bobOffset);
            }

            if (confirmModal.isActive)
            {
                confirmModal.update(mousePos, clicked, userLibrary, recentHistory, globalPalette, dlt);


            }
            // Update active overlay
            else if (loadModal.isActive)
            {

                loadModal.update(mousePos, clicked, enterPressed, userLibrary, globalPalette, workspace,select);

            }
            else if (addColorModal.isActive)
            {
                                

                addColorModal.update(mousePos, clicked, enterPressed, userLibrary, recentHistory, globalPalette, workspace, explorer);

            }
            else if (workspace.isActive)
            {

                workspace.update(mousePos, clicked, enterPressed, confirmModal, save);

            }
            else if (explorer.isActive)
            {

                explorer.update(mousePos, clicked, addColorModal,select,save);

                if (explorer.requestLoadWorkspace)
                {
                    workspace.show("Edit ");
                }
            }
            else if (history.isActive)
            {
                                

                history.update(mousePos, clicked);

            }
            else if (myPalettesView.isActive)
            {

                myPalettesView.update(mousePos, clicked, userLibrary, globalPalette, workspace, confirmModal);

            }
            else
            {
                int action = website.update(mousePos, clicked, true,click);
                if (action == 0)
                {
                    globalPalette = Palette();
                    globalPalette.id = generateNextPaletteID();
                    globalPalette.name = "New Palette " + to_string(rand() % 1000);
                    workspace.nameBuffer = globalPalette.name;
                    workspace.show("Create ");
                }
                else if (action == 1)
                {
                    loadModal.show();
                }
                else if (action == 2)
                {
                    history.show();
                }
                else if (action == 3)
                {
                    explorer.show();
                }
                else if (action == 4)
                {
                    myPalettesView.show();
                }
                else if (action == 5)
                {
                    window.close();
                }
            }
        }

        for (int i = 0; i < dropCount; i++)
        {
            if (drops[i].active)
            {
                drops[i].update();
                if (drops[i].shape.getPosition().y >= glass.getSurfaceY())
                {
                    drops[i].active = false;
                    if (!drops[i].hasMixed)
                    {
                        glass.addLiquid(drops[i].color);
                        drops[i].hasMixed = true;

                        float dynamicPitch = 1.0f + (glass.getFill() * 0.5f); 
                        popSound.setPitch(dynamicPitch);
                        popSound.play();
                    }
                }
            }
        }
        glass.update(time);

        window.clear(Theme::LIQUID_BASE);
        if (hasBg)
        {
            window.draw(bgSprite);
            window.draw(overlay);
        }
        glass.draw(window);
        for (int i = 0; i < dropCount; i++)
        {
            if (drops[i].active)
            {
                window.draw(drops[i].shape);
            }
        }

        // Draw Text states
        if (state == STATE_SPLASH)
        {
            window.draw(loading);
            window.draw(welcome1);
            window.draw(welcome2);
        }
        else if (state == STATE_MENU)
        {
            // Draw welcome as it fades out
            if (welcome1.getFillColor().a > 0)
            {
                window.draw(welcome1);
                window.draw(welcome2);
            }
        }

        bool overlayActive = workspace.isActive || explorer.isActive || history.isActive || loadModal.isActive || myPalettesView.isActive || addColorModal.isActive;
        if (!overlayActive)
        {
            website.draw(window);
        }

        // FIX 1: Drawing Logic - Ensure Modals Draw ON TOP
        if (workspace.isActive)
        {
            workspace.draw(window);
        }
        else if (explorer.isActive)
        {
            explorer.draw(window);
        }
        else if (history.isActive)
        {
            history.draw(window);
        }
        else if (myPalettesView.isActive)
        {
            myPalettesView.draw(window, userLibrary);
        }

        // Draw Modals AFTER main views
        if (loadModal.isActive)
        {
            loadModal.draw(window);
        }
        if (addColorModal.isActive)
        {
            addColorModal.draw(window);
        }
        if (confirmModal.isActive)
        {
            confirmModal.draw(window);
        }

        globalNotify.draw(window);

        window.display();
    }
    return 0;
}