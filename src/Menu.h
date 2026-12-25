#pragma once

#include "TrainerState.h"

enum MenuPage {
    PAGE_MAIN = 0,
    PAGE_FAVORITES,
    PAGE_VEHICLE_SEARCH,
    PAGE_VEHICLES,
    PAGE_VEHICLE_CATEGORIES,
    PAGE_VEHICLE_LIST,
    PAGE_PLAYER,
    PAGE_WEAPONS,
    PAGE_WORLD,
    PAGE_WEATHER,
    PAGE_STATUS,
};

class TrainerMenu {
public:
    TrainerMenu(TrainerState& state);

    bool IsOpen() const { return m_open; }
    void ToggleOpen();
    void Close();

    // Handles edge-triggered keys only when the game window is foreground.
    void UpdateInput(u32 playerIdx, u32 ped);

    // Draws the native GTA IV HUD menu for the current frame.
    void Draw(const char* versionStr, u32 episode, bool playerOk);

private:
    struct MenuItem {
        const char* label;
        const char* rightTag;
        const char* favKey;     // NULL if item is not favoritable
        int actionId;
        int payload;
    };

    static constexpr int kMaxVisibleRows = 10;
    static constexpr int kMaxItems = 200;

    void BuildPageItems(const char* versionStr, u32 episode, bool playerOk);
    void ExecuteItem(int actionId, int payload, u32 playerIdx, u32 ped);
    void UpdateSearchTyping();
    bool WasKeyJustPressed(int vk);

    void DrawTextLine(f32 x, f32 y, f32 scaleX, f32 scaleY,
                      u8 r, u8 g, u8 b, u8 a,
                      bool center, bool dropShadow, const char* text);

    TrainerState& m_state;
    bool m_open = false;
    MenuPage m_page = PAGE_MAIN;
    MenuPage m_searchReturnPage = PAGE_MAIN;
    int m_selectedCategory = 0;
    int m_selected = 0;
    int m_scroll = 0;
    int m_itemCount = 0;
    MenuItem m_items[kMaxItems];

    // Live vehicle search query
    char m_searchQuery[32] = { 0 };
    int m_searchLen = 0;

    // Backing buffers for dynamic row strings (kept alive for Draw).
    char m_dynLabel[48][64];
    char m_dynTag[48][24];
    int m_dynCount = 0;

    char m_statusBuf[8][64];

    // Edge-trigger key state tracking.
    bool m_keyPrev[256] = { false };
};
