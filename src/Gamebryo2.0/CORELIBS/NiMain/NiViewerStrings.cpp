// File src: OR PDB (W:/Altar/Oblivion/Sources/Gamebryo2.0/CORELIBS/NiMain/NiViewerStrings.cpp).
#include "Gamebryo2.0/CORELIBS/NiMain/NiCloningProcess.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiMainSDM.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiObject.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiRTTI.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiStream.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiViewerStrings.h"
#include "Gamebryo2.0/CORELIBS/NiSystem/NiSystem.h"
#include <string.h>

// Name & args src: Gamebryo 1.2.2.6. Locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070F910 XB1.2.1 0x826026F0 PC1.2 0x008DAF70 PC1.1 0x0070BEA0 PC1.0 0x0070C080 XB1.0 ?.
char* NiGetViewerString(const char* pRttiName)
{
    size_t uiLen = strlen(pRttiName) + 9;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "--- %s ---", pRttiName);
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070F950 XB1.2.1 0x82602758 PC1.2 0x008DAFB0 PC1.1 0x0070BEE0 PC1.0 0x0070C0C0 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, bool bValue)
{
    size_t uiLen = strlen(pcPrefix) + 9;
    char* pcString = new char[uiLen];
    if (bValue)
        NiSprintf(pcString, uiLen, "%s = true", pcPrefix);
    else
        NiSprintf(pcString, uiLen, "%s = false", pcPrefix);
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070F9B0 XB1.2.1 0x826027E8 PC1.2 0x008DB010 PC1.1 0x0070BF40 PC1.0 0x0070C120 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, char cValue)
{
    size_t uiLen = strlen(pcPrefix) + 5;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %c", pcPrefix, cValue);
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FA00 XB1.2.1 0x82602858 PC1.2 0x008DB060 PC1.1 0x0070BF80 PC1.0 0x0070C160 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, unsigned char ucValue)
{
    size_t uiLen = strlen(pcPrefix) + 7;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %u", pcPrefix, static_cast<unsigned int>(ucValue));
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FA50 XB1.2.1 0x826028C8 PC1.2 0x008DB0B0 PC1.1 0x0070BFC0 PC1.0 0x0070C1A0 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, short sValue)
{
    size_t uiLen = strlen(pcPrefix) + 10;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %hd", pcPrefix, sValue);
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FAA0 XB1.2.1 0x82602938 PC1.2 0x008DB100 PC1.1 0x0070C000 PC1.0 0x0070C1E0 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, unsigned short usValue)
{
    size_t uiLen = strlen(pcPrefix) + 9;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %hu", pcPrefix, usValue);
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FAF0 XB1.2.1 0x826029A8 PC1.2 0x008DB150 PC1.1 0x0070C040 PC1.0 0x0070C220 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, int iValue)
{
    size_t uiLen = strlen(pcPrefix) + 15;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %d", pcPrefix, iValue);
    return pcString;
}

// Name & args src: Gamebryo 1.2.2.6. Locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FB40 XB1.2.1 0x82602A18 PC1.2 0x008DB1A0 PC1.1 0x0070C080 PC1.0 0x0070C260 XB1.0 ?.
char* NiGetViewerString(const char* pPrefix, unsigned int uiValue)
{
    size_t uiLen = strlen(pPrefix) + 14;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %u", pPrefix, uiValue);
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FB90 XB1.2.1 0x82602A88 PC1.2 0x008DB1F0 PC1.1 0x0070C0C0 PC1.0 0x0070C2A0 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, float fValue)
{
    size_t uiLen = strlen(pcPrefix) + 20;
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %g", pcPrefix, fValue);
    return pcString;
}

// Name & args src: Gamebryo 1.2.2.6. Locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FBE0 XB1.2.1 0x82602B08 PC1.2 0x008DB240 PC1.1 0x0070C110 PC1.0 0x0070C2F0 XB1.0 ?.
char* NiGetViewerString(const char* pPrefix, const void* pValue)
{
    size_t uiLen = strlen(pPrefix) + (sizeof(void*) > 4 ? 24 : 16);
    char* pcString = new char[uiLen];
    NiSprintf(pcString, uiLen, "%s = %p", pPrefix, pValue);
    return pcString;
}

// Name src: Gamebryo 1.2.2.6. Args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0070FC30 XB1.2.1 0x82602B78 PC1.2 0x008DB290 PC1.1 0x0070C150 PC1.0 0x0070C330 XB1.0 ?.
char* NiGetViewerString(const char* pcPrefix, const char* pcValue)
{
    char* pcString;
    if (pcValue) {
        size_t uiLen = strlen(pcPrefix) + strlen(pcValue) + 4;
        pcString = new char[uiLen];
        NiSprintf(pcString, uiLen, "%s = %s", pcPrefix, pcValue);
    } else {
        size_t uiLen = strlen(pcPrefix) + 8;
        pcString = new char[uiLen];
        NiSprintf(pcString, uiLen, "%s = NULL", pcPrefix);
    }
    return pcString;
}
