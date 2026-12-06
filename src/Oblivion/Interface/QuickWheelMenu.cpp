// Quick key wheel for the pad; see QuickWheelMenu.h.
#include "Oblivion/Interface/QuickWheelMenu.h"

#ifdef TES4_GAMEPAD_UI
#include "Oblivion/AI/PlayerCharacter.h"
#include "Oblivion/Interface/Interface.h"
#include "Oblivion/Interface/InterfaceManager.h"
#include "Oblivion/Interface/Menus/QuickKeysMenu.h"
#include "Oblivion/Interface/Tile.h"
#include "Oblivion/Interface/TileMenu.h"
#include "Oblivion/Misc/Main.h"
#include "Port/Platform.h"
#include "TESShared/Magic/EffectItem.h"
#include "TESShared/Magic/EffectSetting.h"
#include "TESShared/Magic/SpellItem.h"
#include "TESShared/TESFullName.h"
#ifdef TES4_OBSE
#include "OBSE/Ext_CustomSpellIcons.h"
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>

// Our own layout: everything hangs off qw_center (the screen's middle); Open and Fill place it in art pixels times
// fScale. The art (vib_wheel_*.dds) ships beside the binary with the button glyphs (GamepadUI::GlyphTexture).
static const char kacXML[] = R"XML(
<menu name="QuickWheelMenu">
	<class> 1031 </class>
	<stackingtype> &no_click_past; </stackingtype>
	<locus> &true; </locus>
	<explorefade> 0.12 </explorefade>
	<user0> </user0>
	<user1> </user1>
	<rect name="qw_center">
		<id> 1 </id>
		<locus> &true; </locus>
		<depth> 20 </depth>
		<user0> <copy src="screen()" trait="height"/> </user0>
		<x> <copy src="screen()" trait="width"/> <div> 2 </div> </x>
		<y> <copy src="screen()" trait="height"/> <div> 2 </div> </y>
		<image name="qw_bg">
			<id> 2 </id>
			<filename> Menus\vib_wheel_bg.dds </filename>
			<depth> 1 </depth>
		</image>
		<text name="qw_name">
			<id> 3 </id>
			<string> <copy src="QuickWheelMenu" trait="user0"/> </string>
			<font> 2 </font>
			<justify> &center; </justify>
			<red> 242 </red> <green> 234 </green> <blue> 214 </blue> <alpha> 255 </alpha>
			<depth> 6 </depth>
			<x> 0 </x>
		</text>
		<text name="qw_detail">
			<id> 4 </id>
			<string> <copy src="QuickWheelMenu" trait="user1"/> </string>
			<font> 1 </font>
			<red> 190 </red> <green> 182 </green> <blue> 162 </blue> <alpha> 255 </alpha>
			<depth> 6 </depth>
			<x> <copy> 0 </copy> <sub src="me()" trait="width"/> <div> 2 </div> </x>
		</text>
		<rect name="qw_hints">
			<id> 5 </id>
			<locus> &true; </locus>
			<depth> 6 </depth>
			<image name="qw_hint_a">
				<filename> Menus\Icons\icon_xbox_a_large.dds </filename>
				<width> 38 </width> <height> 38 </height> <zoom> 59 </zoom>
				<depth> 1 </depth>
				<x> -100 </x> <y> 0 </y>
			</image>
			<text name="qw_hint_a_text">
				<string> Use </string>
				<font> 1 </font>
				<red> 242 </red> <green> 234 </green> <blue> 214 </blue> <alpha> 255 </alpha>
				<depth> 1 </depth>
				<x> -60 </x> <y> <copy> 38 </copy> <sub src="me()" trait="height"/> <div> 2 </div> </y>
			</text>
			<image name="qw_hint_b">
				<filename> Menus\Icons\icon_xbox_b_large.dds </filename>
				<width> 38 </width> <height> 38 </height> <zoom> 59 </zoom>
				<depth> 1 </depth>
				<x> 6 </x> <y> 0 </y>
			</image>
			<text name="qw_hint_b_text">
				<string> Close </string>
				<font> 1 </font>
				<red> 242 </red> <green> 234 </green> <blue> 214 </blue> <alpha> 255 </alpha>
				<depth> 1 </depth>
				<x> 46 </x> <y> <copy> 38 </copy> <sub src="me()" trait="height"/> <div> 2 </div> </y>
			</text>
		</rect>
	</rect>
	<template name="qw_slot">
		<rect name="qw_slot">
			<locus> &true; </locus>
			<depth> 2 </depth>
			<user0> </user0>
			<image name="qw_slot_bg">
				<filename> Menus\vib_wheel_slot.dds </filename>
				<depth> 1 </depth>
			</image>
			<image name="qw_slot_glow">
				<filename> Menus\vib_wheel_slot_sel.dds </filename>
				<depth> 2 </depth>
				<alpha> 0 </alpha>
			</image>
			<image name="qw_slot_icon">
				<filename> <copy src="parent()" trait="user0"/> </filename>
				<depth> 3 </depth>
			</image>
		</rect>
	</template>
</menu>
)XML";

static const float kfArt = 512.0f;          // vib_wheel_bg.dds
static const float kfSlotArt = 128.0f;      // vib_wheel_slot(_sel).dds
static const float kfRing = 190.0f;         // the slots' distance from the centre, in art pixels
static const float kfIcon = 64.0f;          // item and spell icons
static const float kfStickOn = 0.45f;       // a stick past this picks the slot it points at
static const UInt32 kuiHoldMs = 400;        // View held this long: Wait

static QuickWheelMenu* s_pOpen;
static SInt32 s_iLastSlot;   // the wheel opens on it

QuickWheelMenu::QuickWheelMenu()
{
    pCenter = pBackground = pName = pDetail = pHints = 0;
    memset(apSlots, 0, sizeof(apSlots));
    memset(apGlow, 0, sizeof(apGlow));
    memset(afGlow, 0, sizeof(afGlow));
    iSelected = 0;
    uiLastTick = 0;
    fScale = 1.0f;
}

QuickWheelMenu::~QuickWheelMenu()
{
    if (s_pOpen == this)
        s_pOpen = 0;
}

void QuickWheelMenu::AttachTileByID(SInt32 aiID, Tile* apTile)
{
    switch (aiID)
    {
    case 1: pCenter = apTile; break;
    case 2: pBackground = apTile; break;
    case 3: pName = apTile; break;
    case 4: pDetail = apTile; break;
    case 5: pHints = apTile; break;
    }
}

bool QuickWheelMenu::IsOpen()
{
    return s_pOpen != 0;
}

// An image tile showing its whole texture at afSize UI units square, centred on (afX, afY).
static void PlaceImage(Tile* apTile, float afArt, float afScale, float afX, float afY)
{
    if (!apTile)
        return;
    float fSize = afArt * afScale;
    apTile->Set(Tile::eWidth, fSize);
    apTile->Set(Tile::eHeight, fSize);
    apTile->Set(Tile::eZoom, afScale * 100.0f);
    apTile->Set(Tile::eX, afX - fSize / 2.0f);
    apTile->Set(Tile::eY, afY - fSize / 2.0f);
}

// The child of apParent with the given name.
static Tile* Child(Tile* apParent, const char* apName)
{
    return apParent ? apParent->GetChildByName(apName) : 0;
}

// The icon a quick key shows (as QuickKeysMenu draws its own), "" for none.
static void SlotIcon(TESForm* apForm, char* apOut, UInt32 auiSize)
{
    apOut[0] = 0;
    if (!apForm)
        return;
    const char* pIcon = 0;
    if (SpellItem* pSpell = dynamic_cast<SpellItem*>(apForm))
    {
        EffectItem* pEffect = pSpell->GetCostliestEffect((MagicSystem::Range)3, false);
        pIcon = pEffect && pEffect->GetEffectSetting() ? pEffect->GetEffectSetting()->GetTextureName() : 0;
#ifdef TES4_OBSE
        pIcon = CustomSpellIconOr(pSpell, pIcon);
#endif
    }
    else
        pIcon = QuickKeysMenu::GetIconOne(apForm);
    if (pIcon && *pIcon)
        _snprintf(apOut, auiSize - 1, "Menus\\Icons\\%s", pIcon);
    apOut[auiSize - 1] = 0;
}

bool QuickWheelMenu::Open()
{
    if (s_pOpen || Interface::GetMenuMode())
        return false;
    InterfaceManager* pim = InterfaceManager::Instance(false, true);
    if (!pim || !pim->GetMenusRoot())
        return false;
    QuickKeysMenu::CheckForItemsGone();
    QuickKeysMenu::HideSelectionMenu();
    float fDepth = Tile::GetMaximumDepth();
    Tile* pTile = pim->GetMenusRoot()->ReadXMLText("QuickWheelMenu.xml", kacXML);
    Menu* pBase = pTile ? pTile->GetMenu() : 0;
    if (!pBase || pBase->GetClass() != CLASS)
        return false;
    pBase->SetMenuTile(dynamic_cast<TileMenu*>(pTile));
    QuickWheelMenu* pMenu = (QuickWheelMenu*)pBase;
    if (!pMenu->pCenter || !pMenu->pBackground)
    {
        delete pMenu;
        return false;
    }
    pTile->Set(Tile::eDepth, fDepth);
    pTile->UpdateChildren(false);
    // about 60% of the screen's height, whatever the UI scale
    float fScreenH = pMenu->pCenter->GetFloat(Tile::eUser0);
    pMenu->fScale = fScreenH > 0.0f ? fScreenH * 0.6f / kfArt : 1.0f;
    if (pMenu->fScale > 1.25f)
        pMenu->fScale = 1.25f;
    PlaceImage(pMenu->pBackground, kfArt, pMenu->fScale, 0.0f, 0.0f);
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
    {
        Tile* pSlot = pMenu->RenderTemplate(pMenu->pCenter, "qw_slot", 0);
        if (!pSlot)
            break;
        pMenu->apSlots[i] = pSlot;
        float fAngle = i * 0.78539816f;   // clockwise from up, as the d-pad's eight directions
        float fX = sinf(fAngle) * kfRing * pMenu->fScale;
        float fY = -cosf(fAngle) * kfRing * pMenu->fScale;
        PlaceImage(Child(pSlot, "qw_slot_bg"), kfSlotArt, pMenu->fScale, fX, fY);
        pMenu->apGlow[i] = Child(pSlot, "qw_slot_glow");
        PlaceImage(pMenu->apGlow[i], kfSlotArt, pMenu->fScale, fX, fY);
        PlaceImage(Child(pSlot, "qw_slot_icon"), kfIcon, pMenu->fScale, fX, fY);
    }
    float fHub = 260.0f * pMenu->fScale;
    if (pMenu->pName)
    {
        pMenu->pName->Set(Tile::eWrapWidth, fHub);
        pMenu->pName->Set(Tile::eY, -66.0f * pMenu->fScale);
    }
    if (pMenu->pDetail)
        pMenu->pDetail->Set(Tile::eY, -8.0f * pMenu->fScale);
    if (pMenu->pHints)
        pMenu->pHints->Set(Tile::eY, 34.0f * pMenu->fScale);
    pMenu->Fill();
    pBase->PrepForVisibility(0);
    s_pOpen = pMenu;
    pMenu->uiLastTick = GetTickCount();
    pMenu->Select(s_iLastSlot);   // the slot last used from the wheel
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
        pMenu->afGlow[i] = i == pMenu->iSelected ? 1.0f : 0.0f;
    pMenu->Animate();
    InterfaceManager::PlayMenuSound(MENU_SOUND_WHIR_CLICK);
    return true;
}

void QuickWheelMenu::Fill()
{
    char acIcon[MAX_PATH];
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
    {
        if (!apSlots[i])
            continue;
        TESForm* pForm = QuickKeyList[i].m_pkHead ? QuickKeyList[i].m_pkHead->m_element : 0;
        SlotIcon(pForm, acIcon, sizeof(acIcon));
        apSlots[i]->Set(Tile::eUser0, acIcon[0] ? acIcon : " ");
    }
}

void QuickWheelMenu::Close(bool abSound)
{
    if (s_pOpen == this)
        s_pOpen = 0;
    if (abSound)
        InterfaceManager::PlayMenuSound(MENU_SOUND_CANCEL);
    if (GetMenuTile())
    {
        GetMenuTile()->Set(0x1772, 2.0f);
        StartFadeOut();
    }
}

void QuickWheelMenu::Select(SInt32 aiSlot)
{
    if (aiSlot < 0 || aiSlot >= NUM_SLOTS)
        return;
    if (aiSlot != iSelected && s_pOpen == this)
        InterfaceManager::PlayMenuSound(MENU_SOUND_FOCUS);
    iSelected = aiSlot;
    const NiTPointerList<TESForm*>& rList = QuickKeyList[aiSlot];
    char acName[256];
    char acDetail[64];
    acName[0] = 0;
    if (rList.m_pkHead && rList.m_pkHead->m_element)
    {
        const char* pName = TESFullName::GetFullName(rList.m_pkHead->m_element);
        if (rList.m_uiCount > 1)
            _snprintf(acName, sizeof(acName) - 1, "%s +%u", pName ? pName : "", rList.m_uiCount - 1);
        else
            _snprintf(acName, sizeof(acName) - 1, "%s", pName ? pName : "");
        _snprintf(acDetail, sizeof(acDetail) - 1, "Quick Key %d", aiSlot + 1);
    }
    else
    {
        _snprintf(acName, sizeof(acName) - 1, "Empty");
        _snprintf(acDetail, sizeof(acDetail) - 1, "Quick Key %d", aiSlot + 1);
    }
    acName[sizeof(acName) - 1] = 0;
    acDetail[sizeof(acDetail) - 1] = 0;
    if (GetMenuTile())
    {
        GetMenuTile()->Set(Tile::eUser0, acName);
        GetMenuTile()->Set(Tile::eUser1, acDetail);
    }
}

// The stick's direction picks the slot it points at; back inside the dead zone the selection stays.
void QuickWheelMenu::UpdateSelection()
{
    float fX = port::InputPadAxisRaw(0, 3), fY = port::InputPadAxisRaw(0, 5);   // the right stick, y down
    if (fX * fX + fY * fY < kfStickOn * kfStickOn)
    {
        fX = port::InputPadAxisRaw(0, 1);
        fY = port::InputPadAxisRaw(0, 2);
    }
    if (fX * fX + fY * fY < kfStickOn * kfStickOn)
        return;
    float fDeg = atan2f(fX, -fY) * 57.29578f;   // clockwise from up
    if (fDeg < 0.0f)
        fDeg += 360.0f;
    Select((SInt32)(fDeg / 45.0f + 0.5f) % NUM_SLOTS);
}

// The highlight follows the selection quickly but smoothly (about 70 ms).
void QuickWheelMenu::Animate()
{
    UInt32 uiNow = GetTickCount();
    float fDt = (uiNow - uiLastTick) / 1000.0f;
    uiLastTick = uiNow;
    if (fDt > 0.1f)
        fDt = 0.1f;
    float fStep = fDt * 14.0f;
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
    {
        float fTarget = i == iSelected ? 1.0f : 0.0f;
        float& rGlow = afGlow[i];
        rGlow += (fTarget - rGlow) * (fStep < 1.0f ? fStep : 1.0f);
        if (fabsf(fTarget - rGlow) < 0.01f)
            rGlow = fTarget;
        if (apGlow[i])
            apGlow[i]->Set(Tile::eAlpha, rGlow * 255.0f);
    }
}

// Every frame the menu is up (DoGamepad's per-frame call only comes while the pad drives the menus).
void QuickWheelMenu::DoIdle()
{
    if (s_pOpen != this)
        return;
    UpdateSelection();
    Animate();
}

bool QuickWheelMenu::DoGamepad(Interface::enumGamepadButtons aiButton, float afValue)
{
    if (s_pOpen != this)
        return false;
    switch (aiButton)
    {
    case Interface::eButtonNone:   // the sticks and the highlight run in DoIdle
        return true;
    case Interface::eButtonDPadUp:
        Select(0);
        return true;
    case Interface::eButtonDPadRight:
        Select(2);
        return true;
    case Interface::eButtonDPadDown:
        Select(4);
        return true;
    case Interface::eButtonDPadLeft:
        Select(6);
        return true;
    case Interface::eButtonA:
    {
        SInt32 iKey = iSelected;
        s_iLastSlot = iKey;
        bool bFilled = !QuickKeyList[iKey].IsEmpty();
        Close(!bFilled);
        if (bFilled)
            QuickKeysMenu::UseQuickKey(iKey);
        return true;
    }
    case Interface::eButtonB:   // B, and View (the pad UI reads Back as B)
        Close(true);
        return true;
    default:
        return true;   // nothing else reaches the game while the wheel is up
    }
}

void QuickWheelMenu::HarnessSelect(SInt32 aiSlot)
{
    if (s_pOpen)
        s_pOpen->Select(aiSlot);
}

void QuickWheelMenu::HarnessUse()
{
    if (s_pOpen)
        s_pOpen->DoGamepad(Interface::eButtonA, 1.0f);
}

bool QuickWheelMenu::ViewButton(Controls* apControls, bool abCanOpen)
{
    static bool s_bWasDown;
    static bool s_bArmed;
    static UInt32 s_uiDownTime;
    bool bDown = apControls && (apControls->GetButtonStateChecked(7) & 8) != 0;   // View (Back)
    bool bRest = false;
    if (bDown && !s_bWasDown)
    {
        s_bArmed = true;
        s_uiDownTime = GetTickCount();
    }
    else if (bDown && s_bArmed && GetTickCount() - s_uiDownTime >= kuiHoldMs)
    {
        s_bArmed = false;
        bRest = true;
    }
    else if (!bDown && s_bWasDown && s_bArmed)
    {
        s_bArmed = false;
        if (abCanOpen)
            Open();
    }
    s_bWasDown = bDown;
    return bRest;
}
#endif
