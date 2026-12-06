// File src: OR PDB (W:/Altar/Oblivion/Sources/Oblivion/AI/Character.h).
#ifndef TESSHARED_CHARACTER_H
#define TESSHARED_CHARACTER_H

#include "Oblivion/AI/Actor.h"
#include "TESShared/IOManager.h"
#include "TESShared/BipedAnimDef.h"

namespace AiFormulas { SInt32 WantsEngageCombat(SInt32 disposition, SInt32 aiDispTowardTargetCombatant, SInt32 value, float distance, bool abTargetInCombat, bool abCreature, bool abIsACrime, SInt32 aiResponsibility); }
namespace AiFormulas { SInt32 GetActorDispositiontoTarget(SInt32 aiPersonActor, SInt32 aiPersonTarget, SInt32 aiResponActor, SInt32 aiFameTarget, SInt32 aiInfamyTarget,
                    SInt32 aiBountyTarget, SInt32 aiRaceReactionTarget, SInt32 aiFactionReactionTarget, SInt32 aiFactionRankTarget, SInt32 aiWeaponStatusTarget, SInt32 aiDiseaseStatusTarget, SInt32 aiTargetMod, bool abCreature); }

// GLOBAL PC1.2.1 0x00B3A4C0 XB1.2.1 0x82A74B6C PC1.2 0x00B3A4C0 PC1.1 0x00AFA258 PC1.0 0x00AE0FB8 XB1.0 ?. Name src: OR PDB
extern SettingT<GameSettingCollection> fPathPointTurningSpeed;

class NiAVObject;
class BSFaceGenModel;
class TESModel;

// Item worn in one body part slot.
// Type location src: inferred.
// CLASS BIPOBJECT. Name src: OR PDB
struct BIPOBJECT
{
    TESForm* pParent;              // 00. Name src: OR PDB
    TESModel* pPart;            // 04. Name src: OR PDB
    NiAVObject* pPartClone;         // 08. Name src: OR PDB
    bool bSkinned;              // 0C. Name src: OR PDB
    UInt8 pad0D[3];             // 0D. Name src: inferred
};

// Node of one body part.
// Type location src: inferred.
// CLASS BIPBONE. Name src: OR PDB
struct BIPBONE
{
    UInt8 cFlags;                // 00 bit 0: bone found. Name src: OR PDB
    UInt8 pad01[3];             // 01. Name src: inferred
    NiNode* pParent;         // 04. Name src: OR PDB
};

#include "TESShared/BipedAnim.h"

// Scratch buffer cleared with every BipedAnim.
// GLOBAL PC1.2.1 0x00B33C80 XB1.2.1 0x82AEF838 PC1.2 0x00B33C80 PC1.1 0x00AEE680 PC1.0 0x00AD7C80 XB1.0 ?. Name src: inferred
extern BIPOBJECT g_aucSavedBipObjects[16];

// A humanoid actor (NPC or the player).
// CLASS Character. Name src: EXE
// Keeps the actors that talk to each other.
class LipSyncBackgroundManager;

// Type location src: OR PDB.
class Character : public Actor
{
    friend class QueuedCharacter;
    friend class TESNPC;
public:
    // Starts watching a fight.
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060F250 XB1.2.1 0x823A0830 PC1.2 0x0060EF00 PC1.1 0x005FF5C0 PC1.0 0x005FF6B0 XB1.0 ?.
    virtual void InitiateAlarm(Crime* apCrime, SInt32 aiProcedureIndex, bool abSendAlarm, Actor* apActor);
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E8D0 XB1.2.1 0x8239F8E8 PC1.2 0x0060E580 PC1.1 0x005FDDD0 PC1.0 0x005FDED0 XB1.0 ?.
    virtual void InitiateSpectator(SpectatorEvent* apEvent);
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00612110 XB1.2.1 0x823A5218 PC1.2 0x00611DC0 PC1.1 0x005FEED0 PC1.0 0x005FEFC0 XB1.0 ?.
    virtual void Revert(UInt32 arg);
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E390 XB1.2.1 0x823A5290 PC1.2 0x0060E030 PC1.1 0x005FEF10 PC1.0 0x005FF000 XB1.0 ?.
    virtual void InitLoadGame(UInt32 aiFlags, UInt32 aiOldFlags);
    // Name src: EXE. Args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E430 XB1.2.1 0x823A53A0 PC1.2 0x0060E0D0 PC1.1 0x005FEFB0 PC1.0 0x005FF0A0 XB1.0 ?.
    virtual void Set3D(NiAVObject* node);
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E320 XB1.2.1 0x823A47F8 PC1.2 0x0060DFC0 PC1.1 0x005FEAF0 PC1.0 0x005FEBF0 XB1.0 ?.
    virtual bool IsTresPassing();
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00612220 XB1.2.1 0x8239F368 PC1.2 0x00611ED0 PC1.1 0x005FF040 PC1.0 0x005FF130 XB1.0 ?.
    virtual NiAVObject* Get3D();
    // Name & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x00611CE0 XB1.2.1 0x823A48C0 PC1.2 0x00611990 PC1.1 0x005FEB70 PC1.0 0x005FEC70 XB1.0 ?.
    virtual bool IsFeeding();
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00611B00 XB1.2.1 0x823A4538 PC1.2 0x006117B0 PC1.1 0x006017E0 PC1.0 0x006018D0 XB1.0 ?.
    virtual void SetBiped(BipedAnim* info);
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E260 XB1.2.1 0x8239F6B0 PC1.2 0x0060DF00 PC1.1 0x005FDD20 PC1.0 0x005FDE20 XB1.0 ?.
    virtual void ResetArmorRating();
    // Name & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E3D0 XB1.2.1 0x823A5300 PC1.2 0x0060E070 PC1.1 0x005FEF50 PC1.0 0x005FF040 XB1.0 ?.
    virtual TESSkill* GetHighestSkill();
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E7C0 XB1.2.1 0x8239F780 PC1.2 0x0060E470 PC1.1 0x005FF270 PC1.0 0x005FF360 XB1.0 ?.
    virtual ItemChange* GetBestWeapon(WEAPON_TYPE aetype);
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E8A0 XB1.2.1 0x82374EC8 PC1.2 0x0060E550 PC1.1 0x005FDDA0 PC1.0 0x005FDEA0 XB1.0 ?.
    virtual ItemChange* GetBestAmmo();
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x006116D0 XB1.2.1 0x823A3E40 PC1.2 0x00611380 PC1.1 0x005FE5A0 PC1.0 0x005FE6A0 XB1.0 ?.
    virtual void EndDialogue();
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x0060EEE0 XB1.2.1 0x823A0330 PC1.2 0x0060EB90 PC1.1 0x005FE150 PC1.0 0x005FE250 XB1.0 ?.
    virtual bool InitiateDialogue(Actor* apTarget, bool bflag, TESTopic* pTopic);
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x006100B0 XB1.2.1 0x823A1FC0 PC1.2 0x0060FD60 PC1.1 0x006002D0 PC1.0 0x006003C0 XB1.0 ?.
    virtual void StealAlarm(TESObjectREFR* apRef, TESBoundObject* apObj, SInt32 ainumb, SInt32 aiTotal, TESForm* apowner);
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00610540 XB1.2.1 0x823A25B8 PC1.2 0x006101F0 PC1.1 0x00600740 PC1.0 0x00600830 XB1.0 ?.
    virtual void PickpocketAlarm(TESObjectREFR* apTarget, TESBoundObject* apItem, SInt32 aiQuantity);
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x006113B0 XB1.2.1 0x823A3A80 PC1.2 0x00611060 PC1.1 0x006014F0 PC1.0 0x006015E0 XB1.0 ?.
    virtual SInt32 TrespassAlarm(TESObjectREFR* apTarget, TESForm* apOwner, SInt32 aiCrimeID);
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x0060FD20 XB1.2.1 0x823A1A38 PC1.2 0x0060F9D0 PC1.1 0x005FFF40 PC1.0 0x00600030 XB1.0 ?.
    virtual void StealHorseAlarm(TESObjectREFR* apHorse);
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x00610930 XB1.2.1 0x823A2C28 PC1.2 0x006105E0 PC1.1 0x00600AF0 PC1.0 0x00600BE0 XB1.0 ?.
    virtual void AttackAlarm(TESObjectREFR* apRef, bool bModdispthis);
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00610EB0 XB1.2.1 0x823A33A8 PC1.2 0x00610B60 PC1.1 0x00601030 PC1.0 0x00601120 XB1.0 ?.
    virtual void MurderAlarm(TESObjectREFR* apRef);
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x00611EB0 XB1.2.1 0x823A4EF0 PC1.2 0x00611B60 PC1.1 0x00601AD0 PC1.0 0x00601B70 XB1.0 ?.
    virtual void SetHorse(Creature* apHorse);
    // FUNCTION PC1.2.1 0x0060E4F0 XB1.2.1 0x8239F1D8 PC1.2 0x0060E190 PC1.1 0x005FF000 PC1.0 0x005FF0F0 XB1.0 ?.
    Character();
    // Args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E540 XB1.2.1 ? PC1.2 0x0060E1F0 PC1.1 0x005FDCE0 PC1.0 0x005FDDE0 XB1.0 ?.
    Character(bool abadd);
    // FUNCTION PC1.2.1 0x00612150 XB1.2.1 0x8239F2B8 PC1.2 0x00611E00 PC1.1 0x00601B90 PC1.0 0x00601C30 XB1.0 ?.
    virtual ~Character();
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E360 XB1.2.1 0x823A5200 PC1.2 0x0060E000 PC1.1 0x005FEEA0 PC1.0 0x005FEF90 XB1.0 ?.
    virtual UInt16 GetSaveSize(UInt32 mask);                // 13
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E370 XB1.2.1 0x823A5208 PC1.2 0x0060E010 PC1.1 0x005FEEB0 PC1.0 0x005FEFA0 XB1.0 ?.
    virtual void SaveGame(UInt32 mask);                     // 14
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E380 XB1.2.1 0x823A5210 PC1.2 0x0060E020 PC1.1 0x005FEEC0 PC1.0 0x005FEFB0 XB1.0 ?.
    virtual void LoadGame(UInt32 mask, UInt32 unk);         // 15
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x004349A0 XB1.2.1 0x821599E0 PC1.2 0x00434870 PC1.1 0x005168F0 PC1.0 0x00516E80 XB1.0 ?.
    virtual BipedAnim* GetBiped();                                 // 5A
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00612240 XB1.2.1 0x823A4990 PC1.2 0x00611EF0 PC1.1 0x00601820 PC1.0 0x00601910 XB1.0 ?.
    virtual void InitiateMountHorsePackage(Creature* apHorse); // 8B
    // Name & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x00611D70 XB1.2.1 0x823A4D78 PC1.2 0x00611A20 PC1.1 0x005FEBF0 PC1.0 0x005FECF0 XB1.0 ?.
    virtual void InitiateDisMountHorsePackage();                      // 8C
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00611D00 XB1.2.1 0x823A48E8 PC1.2 0x006119B0 PC1.1 0x005FEB90 PC1.0 0x005FEC90 XB1.0 ?.
    virtual float GetScale();                               // 3B
    // Name & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x0060FBC0 XB1.2.1 0x823A1840 PC1.2 0x0060F870 PC1.1 0x005FE4D0 PC1.0 0x005FE5D0 XB1.0 ?.
    virtual float GetCrimeGold();
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060FC20 XB1.2.1 0x823A18D0 PC1.2 0x0060F8D0 PC1.1 0x005FE500 PC1.0 0x005FE600 XB1.0 ?.
    virtual void ModCrimeGold(float afAmount);
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E2E0 XB1.2.1 0x823A02B8 PC1.2 0x0060DF80 PC1.1 0x005FE120 PC1.0 0x005FE220 XB1.0 ?.
    void ApplyVampirismEffect(float afAmount);
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00611B40 XB1.2.1 0x823A4588 PC1.2 0x006117F0 PC1.1 0x005FE9A0 PC1.0 0x005FEAA0 XB1.0 ?.
    virtual void OpponentYields(Actor* apTarget);
    // Name & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E270 XB1.2.1 0x8239F6C0 PC1.2 0x0060DF10 PC1.1 0x005FDD30 PC1.0 0x005FDE30 XB1.0 ?.
    virtual SInt32 GetAttackDamage();                        // D3
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00612100 XB1.2.1 0x823A51F0 PC1.2 0x00611DB0 PC1.1 0x005FEE90 PC1.0 0x005FEF80 XB1.0 ?.
    virtual float GetTurningSpeed();                         // 96
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 F0x0091FEA0 XB1.2.1 ? PC1.2 F0x0060E1E0 PC1.1 F0x00818790 PC1.0 F0x0063A1D0 XB1.0 ?.
    virtual ACTOR_TYPE GetActorType() { return ACTOR_TYPE_NPC; } // 9F
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00611BD0 XB1.2.1 0x823A4690 PC1.2 0x00611880 PC1.1 0x005FEA30 PC1.0 0x005FEB30 XB1.0 ?.
    virtual bool WouldAcceptYield(Actor* apTarget);         // DC
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E350 XB1.2.1 0x823A4EE8 PC1.2 0x0060DFF0 PC1.1 0x005FED20 PC1.0 F0x00613E30 XB1.0 ?.
    virtual Creature* GetHorse();                           // E0
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x0060E580 XB1.2.1 0x8239F3A0 PC1.2 0x0060E230 PC1.1 0x005FF060 PC1.0 0x005FF150 XB1.0 ?.
    virtual float GetArmorRating();                         // D2
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060EC60 XB1.2.1 0x8239FF00 PC1.2 0x0060E910 PC1.1 0x005FF350 PC1.0 0x005FF440 XB1.0 ?.
    virtual void InitiateVampireFeedPackage(Actor* apTarget, TESObjectREFR* apfurniture, FurnitureMark* aMarker, UInt8 auiIndex); // C0
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00611C80 XB1.2.1 0x823A4818 PC1.2 0x00611930 PC1.1 0x005FEB20 PC1.0 0x005FEC20 XB1.0 ?.
    virtual bool IsProcessingTresPassAlarm();               // D7
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x0060EAF0 XB1.2.1 0x8239FC70 PC1.2 0x0060E7A0 PC1.1 0x005FDFD0 PC1.0 0x005FE0D0 XB1.0 ?.
    virtual void InitiateTresPassPackage(TrespassPackage* apPackage); // BF

protected:
    BipedAnim* pBiped;        // 104. Name src: OR PDB
    float fArmorRating;                   // 108. Name src: OR PDB
public:
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00611FA0 XB1.2.1 0x823A5010 PC1.2 0x00611C50 PC1.1 0x005FED30 PC1.0 0x005FEE20 XB1.0 ?.
    float GetClothingValue();
};

#endif
