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
#include "TESShared/TESObject.h"
#ifdef TES4_OBSE
#include "OBSE/Ext_CustomSpellIcons.h"
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>

// Our own layout: everything hangs off qw_center (the screen's middle); Open and Animate place it in wheel units
// (the art is 512 across) times fScale. The art (vib_wheel_*.dds, toolchain/tools/make_wheel_art.py, which shares the
// geometry below) ships beside the binary with the button glyphs (GamepadUI::GlyphTexture). Text on the parchment uses
// the menus' brown; text over the scene uses the shadowed font.
static const char kacXML[] = R"XML(
<menu name="QuickWheelMenu">
	<class> 1031 </class>
	<stackingtype> &no_click_past; </stackingtype>
	<locus> &true; </locus>
	<explorefade> 0.12 </explorefade>
	<user0> </user0>
	<user1> </user1>
	<user2> </user2>
	<rect name="qw_center">
		<id> 1 </id>
		<locus> &true; </locus>
		<depth> 20 </depth>
		<user0> <copy src="screen()" trait="height"/> </user0>
		<user1> <copy src="screen()" trait="width"/> </user1>
		<x> <copy src="screen()" trait="width"/> <div> 2 </div> </x>
		<y> <copy src="screen()" trait="height"/> <div> 2 </div> </y>
		<image name="qw_vignette">
			<id> 6 </id>
			<filename> Menus\vib_wheel_vignette.dds </filename>
			<depth> 0 </depth>
		</image>
		<image name="qw_bg">
			<id> 2 </id>
			<filename> Menus\vib_wheel_bg.dds </filename>
			<depth> 1 </depth>
		</image>
		<image name="qw_hub_icon">
			<id> 7 </id>
			<filename> <copy src="QuickWheelMenu" trait="user2"/> </filename>
			<depth> 3 </depth>
		</image>
		<text name="qw_name">
			<id> 3 </id>
			<string> <copy src="QuickWheelMenu" trait="user0"/> </string>
			<font> 1 </font>
			<justify> &center; </justify>
			<red> 92 </red> <green> 48 </green> <blue> 26 </blue> <alpha> 255 </alpha>
			<depth> 3 </depth>
			<x> 0 </x>
			<y> <copy src="me()" trait="height"/> <mul> -0.5 </mul> <add src="me()" trait="user0"/> </y>
		</text>
		<text name="qw_detail">
			<id> 4 </id>
			<string> <copy src="QuickWheelMenu" trait="user1"/> </string>
			<font> 3 </font>
			<justify> &center; </justify>
			<red> 117 </red> <green> 59 </green> <blue> 33 </blue> <alpha> 255 </alpha>
			<depth> 3 </depth>
			<x> 0 </x>
			<y> <copy src="me()" trait="height"/> <mul> -0.5 </mul> <add src="me()" trait="user0"/> </y>
		</text>
		<rect name="qw_hints">
			<id> 5 </id>
			<locus> &true; </locus>
			<depth> 3 </depth>
			<image name="qw_hint_a">
				<filename> Menus\Icons\icon_xbox_a_large.dds </filename>
				<width> 46 </width> <height> 46 </height> <zoom> 72 </zoom>
				<depth> 1 </depth>
				<x> -116 </x> <y> 0 </y>
			</image>
			<text name="qw_hint_a_text">
				<string> Use </string>
				<font> 2 </font>
				<red> 242 </red> <green> 234 </green> <blue> 214 </blue> <alpha> 255 </alpha>
				<depth> 1 </depth>
				<x> -68 </x> <y> <copy> 46 </copy> <sub src="me()" trait="height"/> <div> 2 </div> </y>
			</text>
			<image name="qw_hint_b">
				<filename> Menus\Icons\icon_xbox_b_large.dds </filename>
				<width> 46 </width> <height> 46 </height> <zoom> 72 </zoom>
				<depth> 1 </depth>
				<x> 6 </x> <y> 0 </y>
			</image>
			<text name="qw_hint_b_text">
				<string> Close </string>
				<font> 2 </font>
				<red> 242 </red> <green> 234 </green> <blue> 214 </blue> <alpha> 255 </alpha>
				<depth> 1 </depth>
				<x> 54 </x> <y> <copy> 46 </copy> <sub src="me()" trait="height"/> <div> 2 </div> </y>
			</text>
		</rect>
	</rect>
	<template name="qw_slot">
		<rect name="qw_slot">
			<locus> &true; </locus>
			<depth> 2 </depth>
			<user0> </user0>
			<user1> </user1>
			<user2> </user2>
			<image name="qw_slot_sel">
				<filename> <copy src="parent()" trait="user1"/> </filename>
				<depth> 1 </depth>
				<alpha> 0 </alpha>
			</image>
			<image name="qw_slot_icon">
				<filename> <copy src="parent()" trait="user0"/> </filename>
				<depth> 2 </depth>
			</image>
			<image name="qw_slot_badge">
				<filename> Menus\vib_wheel_badge.dds </filename>
				<depth> 3 </depth>
				<alpha> 0 </alpha>
			</image>
			<text name="qw_slot_count">
				<string> <copy src="parent()" trait="user2"/> </string>
				<font> 3 </font>
				<justify> &center; </justify>
				<red> 240 </red> <green> 228 </green> <blue> 200 </blue> <alpha> 255 </alpha>
				<depth> 4 </depth>
				<y> <copy src="me()" trait="height"/> <mul> -0.5 </mul> <add src="me()" trait="user0"/> </y>
			</text>
		</rect>
	</template>
</menu>
)XML";

// make_wheel_art.py's geometry, in wheel units
static const float kfArt = 512.0f;          // vib_wheel_bg.dds: 1024 px for the whole wheel
static const float kfArtPx = 1024.0f;
static const float kfSelSpan = 256.0f;      // vib_wheel_sel_<i>.dds: 512 px, centred kfSelCentre out
static const float kfSelPx = 512.0f;
static const float kfSelCentre = 182.0f;
static const float kfRing = 171.5f;         // the icons' distance from the centre (the slices run 111..232)
static const float kfPop = 9.0f;            // the selected slice moves out this much
static const float kfIcon = 72.0f;          // item and spell icons (64 px)
static const float kfIconPx = 64.0f;
static const float kfIconGrow = 0.12f;      // the selected icon grows by this
static const float kfBadge = 34.0f;         // vib_wheel_badge.dds (64 px): the count, near the slice's outer corner
static const float kfBadgePx = 64.0f;
static const float kfBadgeRing = 205.0f;
static const float kfBadgeAngle = 0.30f;    // radians clockwise of the slot's middle
static const float kfHubIcon = 54.0f;
static const float kfHubIconY = -50.0f;
static const float kfNameY = 4.0f;
static const float kfDetailY = 50.0f;
static const float kfNameWrap = 172.0f;
static const float kfHintsY = 268.0f;       // below the wheel (its brass rim is at 245)
static const float kfVignettePx = 256.0f;
static const float kfStickOn = 0.45f;       // a stick past this picks the slot it points at
static const UInt32 kuiHoldMs = 400;        // View held this long: Wait

static QuickWheelMenu* s_pOpen;
static SInt32 s_iLastSlot;   // the wheel opens on it

QuickWheelMenu::QuickWheelMenu()
{
    pCenter = pBackground = pName = pDetail = pHints = pVignette = pHubIcon = 0;
    memset(apSlots, 0, sizeof(apSlots));
    memset(apGlow, 0, sizeof(apGlow));
    memset(apIcon, 0, sizeof(apIcon));
    memset(apBadge, 0, sizeof(apBadge));
    memset(apCount, 0, sizeof(apCount));
    memset(afGlow, 0, sizeof(afGlow));
    memset(aacIcon, 0, sizeof(aacIcon));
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
    case 6: pVignette = apTile; break;
    case 7: pHubIcon = apTile; break;
    }
}

bool QuickWheelMenu::IsOpen()
{
    return s_pOpen != 0;
}

// An image tile showing its whole afPx-pixel texture afSize UI units square, centred on (afX, afY).
static void PlaceImage(Tile* apTile, float afPx, float afSize, float afX, float afY)
{
    if (!apTile)
        return;
    apTile->Set(Tile::eWidth, afSize);
    apTile->Set(Tile::eHeight, afSize);
    apTile->Set(Tile::eZoom, afSize / afPx * 100.0f);
    apTile->Set(Tile::eX, afX - afSize / 2.0f);
    apTile->Set(Tile::eY, afY - afSize / 2.0f);
}

// The child of apParent with the given name.
static Tile* Child(Tile* apParent, const char* apName)
{
    return apParent ? apParent->GetChildByName(apName) : 0;
}

// The direction of slot i (clockwise from up, as the d-pad's eight directions), as a unit vector, y down.
static void SlotDir(SInt32 aiSlot, float afExtra, float& rfX, float& rfY)
{
    float fAngle = aiSlot * 0.78539816f + afExtra;
    rfX = sinf(fAngle);
    rfY = -cosf(fAngle);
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

// How many of a quick key's item the player carries (0 for a spell or nothing).
static SInt32 SlotCount(TESForm* apForm)
{
    if (!apForm || !pPlayer || dynamic_cast<SpellItem*>(apForm))
        return 0;
    TESBoundObject* pObject = dynamic_cast<TESBoundObject*>(apForm);
    return pObject ? pPlayer->GetItemCountinContainer(pObject) : 0;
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
    float fScreenW = pMenu->pCenter->GetFloat(Tile::eUser1);
    float s = fScreenH > 0.0f ? fScreenH * 0.6f / kfArt : 1.0f;
    if (s > 1.25f)
        s = 1.25f;
    pMenu->fScale = s;
    float fSide = fScreenW > fScreenH ? fScreenW : fScreenH;
    PlaceImage(pMenu->pVignette, kfVignettePx, fSide > 0.0f ? fSide * 1.05f : 2048.0f, 0.0f, 0.0f);
    PlaceImage(pMenu->pBackground, kfArtPx, kfArt * s, 0.0f, 0.0f);
    char acSel[64];
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
    {
        Tile* pSlot = pMenu->RenderTemplate(pMenu->pCenter, "qw_slot", 0);
        if (!pSlot)
            break;
        pMenu->apSlots[i] = pSlot;
        _snprintf(acSel, sizeof(acSel) - 1, "Menus\\vib_wheel_sel_%d.dds", i);
        acSel[sizeof(acSel) - 1] = 0;
        pSlot->Set(Tile::eUser1, acSel);
        pMenu->apGlow[i] = Child(pSlot, "qw_slot_sel");
        pMenu->apIcon[i] = Child(pSlot, "qw_slot_icon");
        pMenu->apBadge[i] = Child(pSlot, "qw_slot_badge");
        pMenu->apCount[i] = Child(pSlot, "qw_slot_count");
        float fX, fY;
        SlotDir(i, 0.0f, fX, fY);
        PlaceImage(pMenu->apGlow[i], kfSelPx, kfSelSpan * s, fX * kfSelCentre * s, fY * kfSelCentre * s);
    }
    PlaceImage(pMenu->pHubIcon, kfIconPx, kfHubIcon * s, 0.0f, kfHubIconY * s);
    if (pMenu->pName)
    {
        pMenu->pName->Set(Tile::eWrapWidth, kfNameWrap * s);
        pMenu->pName->Set(Tile::eUser0, kfNameY * s);
    }
    if (pMenu->pDetail)
        pMenu->pDetail->Set(Tile::eUser0, kfDetailY * s);
    if (pMenu->pHints)
        pMenu->pHints->Set(Tile::eY, kfHintsY * s);
    pMenu->Fill();
    pBase->PrepForVisibility(0);
    s_pOpen = pMenu;
    pMenu->uiLastTick = GetTickCount();
    pMenu->Select(s_iLastSlot);   // the slot last used from the wheel
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
        pMenu->afGlow[i] = i == pMenu->iSelected ? 1.0f : 0.0f;
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
        pMenu->PlaceSlot(i);
    pMenu->Animate();
    InterfaceManager::PlayMenuSound(MENU_SOUND_WHIR_CLICK);
    return true;
}

void QuickWheelMenu::Fill()
{
    char acCount[16];
    for (SInt32 i = 0; i < NUM_SLOTS; i++)
    {
        if (!apSlots[i])
            continue;
        TESForm* pForm = QuickKeyList[i].m_pkHead ? QuickKeyList[i].m_pkHead->m_element : 0;
        SlotIcon(pForm, aacIcon[i], sizeof(aacIcon[i]));
        apSlots[i]->Set(Tile::eUser0, aacIcon[i][0] ? aacIcon[i] : " ");
        SInt32 iCount = SlotCount(pForm);
        _snprintf(acCount, sizeof(acCount) - 1, "%d", iCount);
        acCount[sizeof(acCount) - 1] = 0;
        apSlots[i]->Set(Tile::eUser2, iCount > 1 ? acCount : " ");
        if (apBadge[i])
            apBadge[i]->Set(Tile::eAlpha, iCount > 1 ? 255.0f : 0.0f);
        if (apCount[i])
            apCount[i]->Set(Tile::eAlpha, iCount > 1 ? 255.0f : 0.0f);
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
    }
    else
        _snprintf(acName, sizeof(acName) - 1, "Empty");
    _snprintf(acDetail, sizeof(acDetail) - 1, "Quick Key %d", aiSlot + 1);
    acName[sizeof(acName) - 1] = 0;
    acDetail[sizeof(acDetail) - 1] = 0;
    if (GetMenuTile())
    {
        GetMenuTile()->Set(Tile::eUser0, acName);
        GetMenuTile()->Set(Tile::eUser1, acDetail);
        GetMenuTile()->Set(Tile::eUser2, aacIcon[aiSlot][0] ? aacIcon[aiSlot] : " ");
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

// One slot's icon and badge, moved out with its slice as the highlight fades in.
void QuickWheelMenu::PlaceSlot(SInt32 aiSlot)
{
    float g = afGlow[aiSlot], s = fScale;
    float fX, fY;
    SlotDir(aiSlot, 0.0f, fX, fY);
    float fR = (kfRing + kfPop * g) * s;
    PlaceImage(apIcon[aiSlot], kfIconPx, kfIcon * (1.0f + kfIconGrow * g) * s, fX * fR, fY * fR);
    SlotDir(aiSlot, kfBadgeAngle, fX, fY);
    fR = (kfBadgeRing + kfPop * g) * s;
    PlaceImage(apBadge[aiSlot], kfBadgePx, kfBadge * s, fX * fR, fY * fR);
    if (apCount[aiSlot])
    {
        apCount[aiSlot]->Set(Tile::eX, fX * fR);
        apCount[aiSlot]->Set(Tile::eUser0, fY * fR);
    }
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
        float fWas = rGlow;
        rGlow += (fTarget - rGlow) * (fStep < 1.0f ? fStep : 1.0f);
        if (fabsf(fTarget - rGlow) < 0.01f)
            rGlow = fTarget;
        if (apGlow[i])
            apGlow[i]->Set(Tile::eAlpha, rGlow * 255.0f);
        if (rGlow != fWas)
            PlaceSlot(i);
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
