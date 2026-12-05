#pragma once
// Built-in CustomSpellIcons extension (see Ext_CustomSpellIcons.cpp): the icon a script gave a spell, if any.
class MagicItem;

// The path under Textures\Menus\Icons\ a script assigned to this spell, or 0 when it has none.
const char* CustomSpellIcon(MagicItem* apItem);

// The assigned icon, else afallback (the costliest effect's icon, as the game picks it).
inline const char* CustomSpellIconOr(MagicItem* apItem, const char* apFallback)
{
    const char* picon = CustomSpellIcon(apItem);
    return picon ? picon : apFallback;
}
