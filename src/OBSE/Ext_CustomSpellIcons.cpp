#include "OBSE/obse_prefix.h"
// CustomSpellIcons (statttis, 2010) as a built-in extension. Druid Mod Remade and Paladin Mod shipped its 32-bit DLL to
// give their spells their own icons. This registers the same plugin name, opcode base (0x25F0) and commands in the same
// order, so their compiled scripts run unchanged. The menus ask CustomSpellIcon() before falling back to the costliest
// effect's icon. Assignments are not saved: the plugin kept them in memory, and its users set them again on every
// load (under GetGameLoaded).
#include "OBSE/PluginAPI.h"
#include "OBSE/CommandTable.h"
#include "OBSE/ParamInfos.h"
#include "OBSE/GameAPI.h"
#include "OBSE/Ext_CustomSpellIcons.h"
#include "TESShared/Magic/SpellItem.h"
#include "Oblivion/AI/PlayerCharacter.h"
#include "Oblivion/Interface/Interface.h"
#include <string>
#include <unordered_map>

namespace
{
    std::unordered_map<UInt32, std::string> s_kIcons;   // spell form ID -> path under Textures\Menus\Icons\

    // The HUD shows the selected spell's icon from SetSelectedSpell, which runs before the mods assign theirs.
    void RefreshHUDIcon(SpellItem* apSpell)
    {
        if (!pPlayer || (MagicItem*)apSpell != pPlayer->GetSelectedSpell())
            return;
        char acIcon[MAX_PATH];
        _snprintf(acIcon, sizeof(acIcon) - 1, "Icons\\%s", s_kIcons[apSpell->GetFormID()].c_str());
        acIcon[sizeof(acIcon) - 1] = 0;
        Interface::SetHUDMagicIcon(acIcon);
    }

    ParamInfo kParams_SpellIcon[2] =
    {
        { "spell", kParamType_SpellItem, 0 },
        { "path", kParamType_String, 0 },
    };
    ParamInfo kParams_Spell[1] =
    {
        { "spell", kParamType_SpellItem, 0 },
    };

    bool AssignIcon(COMMAND_ARGS, bool abOverwrite)
    {
        result = 0;
        TESForm* pform = 0;
        char acPath[512] = { 0 };
        if (!ExtractArgs(PASS_EXTRACT_ARGS, &pform, acPath))
            return true;
        SpellItem* pspell = pform ? dynamic_cast<SpellItem*>(pform) : 0;
        if (!pspell || !acPath[0])
            return true;
        auto it = s_kIcons.find(pspell->GetFormID());
        if (it != s_kIcons.end() && !abOverwrite)
            return true;
        s_kIcons[pspell->GetFormID()] = acPath;
        result = 1;
        RefreshHUDIcon(pspell);
        return true;
    }

    bool Cmd_ClearSpellIcon_Execute(COMMAND_ARGS)
    {
        result = 0;
        TESForm* pform = 0;
        if (ExtractArgs(PASS_EXTRACT_ARGS, &pform) && pform)
            result = s_kIcons.erase(pform->GetFormID()) ? 1 : 0;
        return true;
    }

    bool Cmd_OverwriteSpellIcon_Execute(COMMAND_ARGS) { return AssignIcon(PASS_COMMAND_ARGS, true); }
    bool Cmd_SetSpellIcon_Execute(COMMAND_ARGS) { return AssignIcon(PASS_COMMAND_ARGS, false); }

    bool Cmd_HasAssignedIcon_Execute(COMMAND_ARGS)
    {
        result = 0;
        TESForm* pform = 0;
        if (ExtractArgs(PASS_EXTRACT_ARGS, &pform) && pform)
            result = s_kIcons.count(pform->GetFormID()) ? 1 : 0;
        return true;
    }

    DEFINE_COMMAND(ClearSpellIcon, "Clear any assigned icon from the spell.", 0, 1, kParams_Spell);
    DEFINE_COMMAND(OverwriteSpellIcon, "Set icon to the given path, overwriting any previously assigned icon.", 0, 2, kParams_SpellIcon);
    DEFINE_COMMAND(SetSpellIcon, "Set icon to the given path, if the spell has no assigned icon.", 0, 2, kParams_SpellIcon);
    DEFINE_COMMAND(HasAssignedIcon, "Returns true if spell has been assigned an icon.", 0, 1, kParams_Spell);

    bool CustomSpellIcons_Query(const OBSEInterface* apObse, PluginInfo* apInfo)
    {
        apInfo->infoVersion = PluginInfo::kInfoVersion;
        apInfo->name = "CustomSpellIcons";
        apInfo->version = 1;
        return !apObse->isEditor;
    }

    bool CustomSpellIcons_Load(const OBSEInterface* apObse)
    {
        apObse->SetOpcodeBase(0x25F0);   // the DLL's base: SetSpellIcon is 0x25F2 in the mods' compiled scripts
        apObse->RegisterCommand(&kCommandInfo_ClearSpellIcon);
        apObse->RegisterCommand(&kCommandInfo_OverwriteSpellIcon);
        apObse->RegisterCommand(&kCommandInfo_SetSpellIcon);
        apObse->RegisterCommand(&kCommandInfo_HasAssignedIcon);
        return true;
    }
}

OBSE_REGISTER_EXTENSION(CustomSpellIcons_Query, CustomSpellIcons_Load);

const char* CustomSpellIcon(MagicItem* apItem)
{
    if (!apItem || s_kIcons.empty())
        return 0;
    TESForm* pform = dynamic_cast<TESForm*>(apItem);
    if (!pform)
        return 0;
    auto it = s_kIcons.find(pform->GetFormID());
    return it != s_kIcons.end() ? it->second.c_str() : 0;
}
