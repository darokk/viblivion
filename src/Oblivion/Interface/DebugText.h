// File src: OR PDB (W:/Altar/Oblivion/Sources/Oblivion/Interface/DebugText.h).
#ifndef OBLIVION_DEBUGTEXT_H
#define OBLIVION_DEBUGTEXT_H

#include "Gamebryo2.0/CORELIBS/NiMain/NiExtraData.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiNode.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiRefObject.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiRTTI.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiSmartPointer.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTList.h"
#include "TESShared/BSString.h"
#include "Types.h"

class NiNode;

// The on-screen debug text lines.
// CLASS DebugText. Name src: OR PDB
class NiObjectNET;
class DebugTextExtraData;
// Type location src: OR PDB.
class DebugText
{
public:
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00571BD0 XB1.2.1 ? PC1.2 0x00571AF0 PC1.1 0x00564AB0 PC1.0 0x00564C90 XB1.0 ?.
    static class DebugTextExtraData* GetFloatingText(NiNode* apTarget, const char* apString, SInt32 aiHeight, SInt32& aiOldCenter);
    // One line of on-screen debug text. Only the members used so far are declared.
    // Type location src: OR PDB.
    // CLASS DebugTextData. Name src: OR PDB
    struct DebugTextData
    {
        // FUNCTION PC1.2.1 0x00571D40 XB1.2.1 ? PC1.2 0x00571C60 PC1.1 0x00564C30 PC1.0 0x00564E10 XB1.0 ?.
        DebugTextData();
        // FUNCTION PC1.2.1 0x00571DF0 XB1.2.1 ? PC1.2 0x00571D10 PC1.1 0x00564CD0 PC1.0 0x00564EB0 XB1.0 ?.
        ~DebugTextData();

        // Name src: inferred.
        // FUNCTION PC1.2.1 INLINEE XB1.2.1 ? PC1.2 INLINEE PC1.1 INLINEE PC1.0 INLINEE XB1.0 ?.
        void Reset()
        {
            fX = 0.0f;
            fY = 0.0f;
            iJustify = 0;
            spNode = 0;
            pText.Free();
            fDie = -1.0f;
        }

        float fX;  // 00. Name src: OR PDB
        float fY;  // 04. Name src: OR PDB
        SInt32 iJustify;                       // 08. Name src: OR PDB
        NiPointer<NiNode> spNode;  // 0C. Name src: OR PDB
        BSStringT<char> pText;                    // 10. Name src: OR PDB
        float fDie;  // 18. Name src: OR PDB
    };

    // FUNCTION PC1.2.1 0x00571E80 XB1.2.1 ? PC1.2 0x00571DA0 PC1.1 0x00564D50 PC1.0 0x00564F30 XB1.0 ?.
    DebugText();
    // FUNCTION PC1.2.1 0x00572010 XB1.2.1 ? PC1.2 0x00571F30 PC1.1 0x005652D0 PC1.0 0x005654B0 XB1.0 ?.
    ~DebugText();
    // Returns the debug text owner, creating it when asked.
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00571F90 XB1.2.1 ? PC1.2 0x00571EB0 PC1.1 0x00565250 PC1.0 0x00565430 XB1.0 ?.
    static DebugText* Instance(bool abCreate);
    static void DrawFrameCounter();
    // Deletes the debug text owner.
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00572D90 XB1.2.1 ? PC1.2 0x00572CB0 PC1.1 0x00566030 PC1.0 0x00566210 XB1.0 ?.
    static void Free();
    // Text of the debug line at a screen position.
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x00571720 XB1.2.1 ? PC1.2 0x00571640 PC1.1 0x00564A50 PC1.0 0x00564C30 XB1.0 ?.
    const char* GetDebugText(float afX, float afY, SInt32 aiJustify);
    // Name & args & locals src: OR PDB.
    // FUNCTION PC1.2.1 0x00571660 XB1.2.1 ? PC1.2 0x00571580 PC1.1 0x005649A0 PC1.0 0x00564B80 XB1.0 ?.
    bool GetDebugText(char* apBuf, float afX, float afY, SInt32 aiJustify);
    // Adds a line of debug text.
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x005723E0 XB1.2.1 ? PC1.2 0x00572300 PC1.1 0x005656A0 PC1.0 0x00565880 XB1.0 ?.
    SInt32 Print(const char* apText, float afX, float afY, SInt32 aiJustify, SInt32 aiLine_num,
                        float afDie, SInt32 aiFont);
    // Creates a node holding a debug text at a screen position.
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00571900 XB1.2.1 ? PC1.2 0x00571820 PC1.1 0x00564F10 PC1.0 0x005650F0 XB1.0 ?.
    NiNode* CreateDebugText(const char* apText, float afX, float afY, SInt32 aiJustify, SInt32 aiFont);
    // Counts down the debug text lines.
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00572170 XB1.2.1 ? PC1.2 0x00572090 PC1.1 0x00565440 PC1.0 0x00565620 XB1.0 ?.
    static void Idle();
    // Shows a floating debug text over an object.
    // Name & args src: OR PDB.
    // FUNCTION PC1.2.1 0x00572850 XB1.2.1 ? PC1.2 0x00572770 PC1.1 0x00565AF0 PC1.0 0x00565CD0 XB1.0 ?.
    static bool AddFloatingText(NiNode* apTarget, const char* apString, SInt32 aiHeight, float afDie);
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 0x00571820 XB1.2.1 ? PC1.2 0x00571740 PC1.1 0x00564E30 PC1.0 0x00565010 XB1.0 ?.
    void DeleteAllDebugText();

private:
    DebugText::DebugTextData pDebugTextList[200];  // 0000. Name src: OR PDB
    NiTList<DebugText::DebugTextData*> xFloatingTextList;  // 15E0. Name src: OR PDB
    // GLOBAL PC1.2.1 0x00B3A6A4 XB1.2.1 ? PC1.2 0x00B3A6A4 PC1.1 0x00AFA82C PC1.0 0x00AE12DC XB1.0 ?. Name src: OR PDB
    static DebugText* pInstance;
};

// Adds a line of debug text when the interface is up.

// Type location src: OR PDB.
// CLASS DebugTextExtraData. Name src: EXE
class DebugTextExtraData : public NiExtraData
{
public:
    // Name src: Gamebryo 1.2.2.6.
    // FUNCTION PC1.2.1 0x00571CD0 XB1.2.1 ? PC1.2 0x00571BF0 PC1.1 0x00564C20 PC1.0 0x00564E00 XB1.0 ?.
    NiDeclareRTTI;
    // FUNCTION PC1.2.1 0x00571C50 XB1.2.1 ? PC1.2 0x00571B70 PC1.1 0x00564BA0 PC1.0 0x00564D80 XB1.0 ?.
    DebugTextExtraData(NiNode* apBillboard, const char* apText, SInt32 aiHeight, SInt32 aiOldCenter);

    // Inlined NiIsKindOf of this class.
    // Name src: OR PDB.
    // FUNCTION PC1.2.1 INLINEE XB1.2.1 ? PC1.2 INLINEE PC1.1 INLINEE PC1.0 INLINEE XB1.0 ?.
    static bool IsKindOf(NiExtraData* extra)
    {
        if (!extra)
            return false;
        for (const NiRTTI* rtti = extra->GetRTTI(); rtti; rtti = rtti->GetBaseRTTI())
        {
            if (rtti == &ms_RTTI)
                return true;
        }
        return false;
    }

    NiNode* pBillboard;                   // 0C. Name src: OR PDB
    BSStringT<char> xString;                // 10. Name src: OR PDB
    SInt32 iHeight;                   // 18. Name src: OR PDB
    SInt32 iOldCenter;                   // 1C. Name src: OR PDB
};

class NiObjectNET;
// Finds the debug text extra data of an object with the given key; stores the unk1C value of
// every debug text extra data visited.
class NiNode;

// FUNCTION PC1.2.1 0x00571DF0 XB1.2.1 ? PC1.2 0x00571D10 PC1.1 0x00564CD0 PC1.0 0x00564EB0 XB1.0 ?.
inline DebugText::DebugTextData::~DebugTextData()
{
    pText.Free(0);
}

// FUNCTION PC1.2.1 0x00571D40 XB1.2.1 ? PC1.2 0x00571C60 PC1.1 0x00564C30 PC1.0 0x00564E10 XB1.0 ?.
inline DebugText::DebugTextData::DebugTextData()
{
    fX = 0.0f;
    fY = 0.0f;
    iJustify = 0;
    spNode = 0;
    pText.Free();
    fDie = -1.0f;
}

#endif
