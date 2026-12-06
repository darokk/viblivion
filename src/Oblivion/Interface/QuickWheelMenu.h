// Quick key wheel for the pad (TES4_GAMEPAD_UI): its key (iQuickWheelKey:Controls, G by default; on the Deck a back
// button bound to it in Steam Input) opens the eight quick keys as a wheel in the middle of the screen (the game pauses
// as for any menu), the right stick (or the left, or the d-pad) picks a slot, A uses it and B or the key again closes.
// The slots sit where the d-pad's directions do: up is key 1.
#ifndef OBLIVION_INTERFACE_QUICKWHEELMENU_H
#define OBLIVION_INTERFACE_QUICKWHEELMENU_H

#ifdef TES4_GAMEPAD_UI
#include "Oblivion/Interface/Menu.h"
#include "Types.h"

class Controls;

class QuickWheelMenu : public Menu
{
public:
    // A free slot in the menu IDs (between the class and skills menus).
    enum { CLASS = 0x407, NUM_SLOTS = 8 };

    QuickWheelMenu();
    virtual ~QuickWheelMenu();
    virtual void AttachTileByID(SInt32 aiID, Tile* apTile);
    virtual SInt32 GetClass() { return CLASS; }
    virtual bool DoGamepad(Interface::enumGamepadButtons aiButton, float afValue);
    virtual void DoIdle();

    // The wheel's key as a DirectInput scan code. Controls::PollPads skips it when deciding whether the keyboard
    // took the menus from the pad, and reports its presses here.
    static UInt32 Key();
    static void KeyPressed();
    // PlayerCharacter::Update, out of menu mode: the key just pressed opens the wheel.
    static void CheckKey(bool abCanOpen);
    static bool IsOpen();
    // The harness (no pad of its own under Steam): opens the wheel, moves its selection.
    static bool HarnessOpen() { return Open(); }
    static void HarnessSelect(SInt32 aiSlot);
    static void HarnessUse();

private:
    static bool Open();
    void Close(bool abSound);
    void Select(SInt32 aiSlot);
    void UpdateSelection();
    void Animate();
    void Fill();

    void PlaceSlot(SInt32 aiSlot);

    Tile* pCenter;              // the wheel's centre: everything is placed around it
    Tile* pBackground;
    Tile* pName;                // the selected slot's contents, or "Empty"
    Tile* pHints;
    Tile* pVignette;
    Tile* pHubIcon;             // the selected slot's icon, large in the hub
    Tile* apSlots[NUM_SLOTS];
    Tile* apGlow[NUM_SLOTS];    // the slot's selected slice (lit, popped out, gilt edged)
    Tile* apIcon[NUM_SLOTS];
    Tile* apBadge[NUM_SLOTS];   // the item count, for a stack
    Tile* apCount[NUM_SLOTS];
    float afGlow[NUM_SLOTS];    // the highlight's fade, 0..1
    char aacIcon[NUM_SLOTS][260];
    SInt32 iSelected;
    UInt32 uiLastTick;
    float fScale;               // UI units per wheel art pixel
};
#endif

#endif
