// Fixed-function emulation for the Vulkan backend: GLSL generators for the D3D9 fixed-function vertex pipeline
// (transform, lighting, texture coordinate generation, vertex fog) and texture stage blending (see VkFixedFunction.h).
//
// The D3D9 semantics (lighting model, texcoord padding/count/projection quirks, stage blending formulas, the
// "stage 0 TEMP" and "unbound texture ends the cascade" rules) are ported from DXVK v2.7.1
// (src/d3d9/d3d9_fixed_function.cpp, d3d9_device.cpp, d3d9_state.h), which carries this licence:
//
//   Copyright (c) 2017 Philip Rebohle
//   Copyright (c) 2019 Joshua Ashton
//
//   zlib/libpng license
//
//   This software is provided 'as-is', without any express or implied warranty. In no event will the authors be
//   held liable for any damages arising from the use of this software.
//
//   Permission is granted to anyone to use this software for any purpose, including commercial applications, and
//   to alter it and redistribute it freely, subject to the following restrictions:
//
//   - The origin of this software must not be misrepresented; you must not claim that you wrote the original
//     software. If you use this software in a product, an acknowledgment in the product documentation would be
//     appreciated but is not required.
//   - Altered source versions must be plainly marked as such, and must not be misrepresented as being the
//     original software.
//   - This notice may not be removed or altered from any source distribution.
//
// Altered: re-expressed as GLSL text generation against this project's shader interface (VkShaderInterface.h).
#include "RHI/Vulkan/VkFixedFunction.h"

#include "RHI/Vulkan/VkShaderInterface.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

namespace rhi
{
namespace vk
{

// FFStateBlock must match the std140 GLSL block below (vec4 = 16 bytes, mat4 = 64, arrays of those tightly packed,
// FFLight = 7 vec4 with a stride of 112).
static_assert(sizeof(FFLight) == 112, "FFLight layout");
static_assert(offsetof(FFStateBlock, worldView) == 0, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, normalMatrix) == 64, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, projection) == 128, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, worldViewProj) == 192, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, textureTransforms) == 256, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, materialDiffuse) == 768, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, materialAmbient) == 784, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, materialSpecular) == 800, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, materialEmissive) == 816, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, materialPower) == 832, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, globalAmbient) == 848, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, textureFactor) == 864, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, stageConstants) == 880, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, viewportInvScale) == 1008, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, viewportInvOffset) == 1024, "FFStateBlock layout");
static_assert(offsetof(FFStateBlock, lights) == 1040, "FFStateBlock layout");
static_assert(sizeof(FFStateBlock) == 1936, "FFStateBlock layout");

namespace
{

const char kGlslFFStateBlock[] =
    "struct FFLight {\n"
    "    vec4 diffuse;\n"
    "    vec4 specular;\n"
    "    vec4 ambient;\n"
    "    vec4 position;   // view space\n"
    "    vec4 direction;  // view space, normalised, pointing from the light\n"
    "    vec4 params;     // range, falloff, attenuation0, attenuation1\n"
    "    vec4 params2;    // attenuation2, cos(theta / 2), cos(phi / 2), type\n"
    "};\n"
    "layout(set = 1, binding = 3, std140) uniform FFState {\n"
    "    mat4 worldView;\n"
    "    mat4 normalMatrix;\n"
    "    mat4 projection;\n"
    "    mat4 worldViewProj;\n"
    "    mat4 textureTransforms[8];\n"
    "    vec4 materialDiffuse;\n"
    "    vec4 materialAmbient;\n"
    "    vec4 materialSpecular;\n"
    "    vec4 materialEmissive;\n"
    "    vec4 materialPower;\n"
    "    vec4 globalAmbient;\n"
    "    vec4 textureFactor;\n"
    "    vec4 stageConstants[8];\n"
    "    vec4 viewportInvScale;\n"
    "    vec4 viewportInvOffset;\n"
    "    FFLight lights[8];\n"
    "} ff;\n";

// ---- keys --------------------------------------------------------------------------------------------------------
// Both keys are byte structs (no padding) copied into the opaque key arrays, so memcmp/hash on the arrays works.

enum : uint8_t
{
    kTciPassthru = 0,
    kTciCameraSpaceNormal = 1,
    kTciCameraSpacePosition = 2,
    kTciCameraSpaceReflection = 3,
    kTciSphereMap = 4,
};

struct VSStageKey
{
    uint8_t index;      // TEXCOORD n read by PASSTHRU
    uint8_t tci;        // kTci*
    uint8_t count;      // D3DTSS_TEXTURETRANSFORMFLAGS & 7 (without PROJECTED)
    uint8_t projected;  // D3DTTFF_PROJECTED
    uint8_t srcCount;   // PASSTHRU: components of TEXCOORD<index> in the declaration (0 = absent)
};

struct VSKeyData
{
    uint8_t positionT;
    uint8_t hasNormal;
    uint8_t hasColor0;
    uint8_t hasColor1;
    uint8_t hasPSize;
    uint8_t lighting;
    uint8_t normalizeNormals;
    uint8_t localViewer;
    uint8_t lightCount;
    uint8_t diffuseSource;  // D3DMCS_*, already masked by COLORVERTEX / the colours present
    uint8_t ambientSource;
    uint8_t specularSource;
    uint8_t emissiveSource;
    uint8_t lightTypes[8];  // D3DLIGHTTYPE
    VSStageKey stages[8];
};
static_assert(sizeof(VSKeyData) <= sizeof(FFVSKey::data), "FFVSKey too small");

struct PSStageKey
{
    uint8_t colorOp;      // D3DTOP_*; 0 = past the last active stage
    uint8_t colorArg[3];  // D3DTA_* incl. modifiers; arguments the op does not read are 0
    uint8_t alphaOp;
    uint8_t alphaArg[3];
    uint8_t resultTemp;   // D3DTSS_RESULTARG == D3DTA_TEMP
    uint8_t texType;      // DxsoSamplerType of the texture sampled by this stage (None = not sampled)
    uint8_t projected;    // D3DTTFF_PROJECTED (only when sampled)
};

struct PSKeyData
{
    PSStageKey stages[8];
    uint8_t stageCount;
    uint8_t specular;  // D3DRS_SPECULARENABLE
};
static_assert(sizeof(PSKeyData) <= sizeof(FFPSKey::data), "FFPSKey too small");

// ---- small helpers -----------------------------------------------------------------------------------------------

std::string Str(uint32_t v)
{
    return std::to_string(v);
}

uint32_t DeclTypeCount(uint32_t type)
{
    switch (type)
    {
    case D3DDECLTYPE_FLOAT1:
        return 1;
    case D3DDECLTYPE_FLOAT2:
    case D3DDECLTYPE_SHORT2:
    case D3DDECLTYPE_SHORT2N:
    case D3DDECLTYPE_USHORT2N:
    case D3DDECLTYPE_FLOAT16_2:
        return 2;
    case D3DDECLTYPE_FLOAT3:
    case D3DDECLTYPE_UDEC3:
    case D3DDECLTYPE_DEC3N:
        return 3;
    case D3DDECLTYPE_UNUSED:
        return 0;
    default:
        return 4;
    }
}

// Which of arg0/arg1/arg2 (bits 0..2) an op reads.
uint32_t OpArgMask(uint32_t op)
{
    switch (op)
    {
    case D3DTOP_DISABLE:
    case D3DTOP_BUMPENVMAP:
    case D3DTOP_BUMPENVMAPLUMINANCE:
        return 0;
    case D3DTOP_SELECTARG1:
    case D3DTOP_PREMODULATE:
        return 2;
    case D3DTOP_SELECTARG2:
        return 4;
    case D3DTOP_MULTIPLYADD:
    case D3DTOP_LERP:
        return 7;
    default:
        return 6;
    }
}

bool OpReadsTexture(uint32_t op)
{
    return op == D3DTOP_BLENDTEXTUREALPHA || op == D3DTOP_BLENDTEXTUREALPHAPM || op == D3DTOP_BUMPENVMAP ||
           op == D3DTOP_BUMPENVMAPLUMINANCE;
}

bool IsBumpOp(uint32_t op)
{
    return op == D3DTOP_BUMPENVMAP || op == D3DTOP_BUMPENVMAPLUMINANCE;
}

const char* const kOpNames[] = {"?", "DISABLE", "SELECTARG1", "SELECTARG2", "MODULATE", "MODULATE2X", "MODULATE4X",
                                "ADD", "ADDSIGNED", "ADDSIGNED2X", "SUBTRACT", "ADDSMOOTH", "BLENDDIFFUSEALPHA",
                                "BLENDTEXTUREALPHA", "BLENDFACTORALPHA", "BLENDTEXTUREALPHAPM", "BLENDCURRENTALPHA",
                                "PREMODULATE", "MODULATEALPHA_ADDCOLOR", "MODULATECOLOR_ADDALPHA",
                                "MODULATEINVALPHA_ADDCOLOR", "MODULATEINVCOLOR_ADDALPHA", "BUMPENVMAP",
                                "BUMPENVMAPLUMINANCE", "DOTPRODUCT3", "MULTIPLYADD", "LERP"};
const char* const kArgNames[] = {"DIFFUSE", "CURRENT", "TEXTURE", "TFACTOR", "SPECULAR", "TEMP", "CONSTANT"};
const char* const kTciNames[] = {"PASSTHRU", "CAMERASPACENORMAL", "CAMERASPACEPOSITION",
                                 "CAMERASPACEREFLECTIONVECTOR", "SPHEREMAP"};
const char* const kLightNames[] = {"?", "point", "spot", "directional"};

std::string OpName(uint32_t op)
{
    return op < sizeof(kOpNames) / sizeof(kOpNames[0]) ? kOpNames[op] : "?";
}

std::string ArgName(uint32_t a)
{
    std::string s = (a & 15) < 7 ? kArgNames[a & 15] : "?";
    if (a & D3DTA_COMPLEMENT)
        s += "|COMPLEMENT";
    if (a & D3DTA_ALPHAREPLICATE)
        s += "|ALPHAREPLICATE";
    return s;
}

// Parenthesise an expression unless it is a single operand (no spaces outside parentheses), so that a swizzle or
// binary operator can follow it.
std::string P(const std::string& e)
{
    int depth = 0;
    for (char c : e)
    {
        depth += c == '(' ? 1 : c == ')' ? -1 : 0;
        if (c == ' ' && depth == 0)
            return "(" + e + ")";
    }
    return e;
}

std::string Sat(const std::string& e)
{
    return "clamp(" + e + ", 0.0, 1.0)";
}

const char kSwz[] = "xyzw";

// ---- matrix helpers for FillFFStateBlock (D3D row-vector convention, m[row][col]) -----------------------------------

D3DMATRIX Identity()
{
    D3DMATRIX r;
    memset(&r, 0, sizeof(r));
    r.m[0][0] = r.m[1][1] = r.m[2][2] = r.m[3][3] = 1.0f;
    return r;
}

D3DMATRIX Mul(const D3DMATRIX& a, const D3DMATRIX& b)
{
    D3DMATRIX r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
    return r;
}

D3DMATRIX Transpose(const D3DMATRIX& a)
{
    D3DMATRIX r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r.m[i][j] = a.m[j][i];
    return r;
}

// General 4x4 inverse (cofactor expansion). Returns false (and identity) for a singular matrix.
bool Invert(const D3DMATRIX& a, D3DMATRIX& out)
{
    const float* m = &a.m[0][0];
    float inv[16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] +
             m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] -
             m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] +
             m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] -
              m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] -
             m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] +
             m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] -
             m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] +
              m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] +
             m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] -
             m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] +
              m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] -
              m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] -
             m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] +
             m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] -
              m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] +
              m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    const double det = double(m[0]) * inv[0] + double(m[1]) * inv[4] + double(m[2]) * inv[8] + double(m[3]) * inv[12];
    if (det == 0.0 || !isfinite(det))
    {
        out = Identity();
        return false;
    }
    const float rcp = float(1.0 / det);
    for (int i = 0; i < 16; i++)
        (&out.m[0][0])[i] = inv[i] * rcp;
    return true;
}

// D3D matrix memory is uploaded as-is: as a GLSL column-major mat4, M * v then equals D3D's v * M.
void StoreMatrix(float* dst, const D3DMATRIX& m)
{
    memcpy(dst, &m.m[0][0], 64);
}

void StoreColor(float* dst, const D3DCOLORVALUE& c)
{
    dst[0] = c.r, dst[1] = c.g, dst[2] = c.b, dst[3] = c.a;
}

// D3DCOLOR (A8R8G8B8) -> float RGBA.
void StoreD3DColor(float* dst, DWORD c)
{
    dst[0] = float((c >> 16) & 0xFF) / 255.0f;
    dst[1] = float((c >> 8) & 0xFF) / 255.0f;
    dst[2] = float(c & 0xFF) / 255.0f;
    dst[3] = float((c >> 24) & 0xFF) / 255.0f;
}

// Row vector (x, y, z, w) * M.
void TransformRow(const float v[4], const D3DMATRIX& m, float out[4])
{
    for (int j = 0; j < 4; j++)
        out[j] = v[0] * m.m[0][j] + v[1] * m.m[1][j] + v[2] * m.m[2][j] + v[3] * m.m[3][j];
}

// Reads the declaration (terminated by D3DDECL_END) into presence flags / texcoord component counts.
struct DeclInfo
{
    bool positionT = false, normal = false, psize = false, color[2] = {false, false};
    uint32_t texcoordCount[8] = {};
};

DeclInfo ScanDecl(const D3DVERTEXELEMENT9* e)
{
    DeclInfo d;
    for (; e && e->Stream != 0xFF && e->Type != D3DDECLTYPE_UNUSED; e++)
    {
        const uint32_t idx = e->UsageIndex;
        switch (e->Usage)
        {
        case D3DDECLUSAGE_POSITIONT:
            if (idx == 0)
                d.positionT = true;
            break;
        case D3DDECLUSAGE_NORMAL:
            if (idx == 0)
                d.normal = true;
            break;
        case D3DDECLUSAGE_PSIZE:
            if (idx == 0)
                d.psize = true;
            break;
        case D3DDECLUSAGE_COLOR:
            if (idx < 2)
                d.color[idx] = true;
            break;
        case D3DDECLUSAGE_TEXCOORD:
            if (idx < 8)
                d.texcoordCount[idx] = DeclTypeCount(e->Type);
            break;
        default:
            break;
        }
    }
    return d;
}

}  // namespace

// Keys

void BuildFFVSKey(const FFInputs& in, FFVSKey& key)
{
    VSKeyData k;
    memset(&k, 0, sizeof(k));
    const DWORD* rs = in.renderStates;
    const DeclInfo decl = ScanDecl(in.vertexElements);

    k.positionT = decl.positionT;
    k.hasColor0 = decl.color[0];
    k.hasColor1 = decl.color[1];
    k.hasPSize = decl.psize;

    // Lighting (never for pre-transformed vertices). Without a normal D3D9 still lights, with a zero normal
    // (only ambient and emissive contribute).
    const bool lighting = rs[D3DRS_LIGHTING] != 0 && !decl.positionT;
    k.lighting = lighting;
    if (lighting)
    {
        // D3DRS_COLORVERTEX: a source naming a colour the declaration lacks falls back to the material.
        const uint32_t mask = rs[D3DRS_COLORVERTEX] ? (decl.color[0] ? D3DMCS_COLOR1 : 0) |
                                                          (decl.color[1] ? D3DMCS_COLOR2 : 0)
                                                    : 0;
        k.diffuseSource = uint8_t(rs[D3DRS_DIFFUSEMATERIALSOURCE] & mask);
        k.ambientSource = uint8_t(rs[D3DRS_AMBIENTMATERIALSOURCE] & mask);
        k.specularSource = uint8_t(rs[D3DRS_SPECULARMATERIALSOURCE] & mask);
        k.emissiveSource = uint8_t(rs[D3DRS_EMISSIVEMATERIALSOURCE] & mask);
        k.localViewer = rs[D3DRS_LOCALVIEWER] != 0;
        const uint32_t count = in.enabledLightCount < 8 ? in.enabledLightCount : 8;
        k.lightCount = uint8_t(count);
        for (uint32_t i = 0; i < count; i++)
        {
            const uint32_t t = in.lights ? uint32_t(in.lights[i].Type) : 0;
            k.lightTypes[i] = uint8_t(t >= D3DLIGHT_POINT && t <= D3DLIGHT_DIRECTIONAL ? t : D3DLIGHT_POINT);
        }
    }

    bool normalUsed = lighting;
    for (uint32_t i = 0; i < 8; i++)
    {
        VSStageKey& s = k.stages[i];
        const DWORD tci = in.textureStages[i][D3DTSS_TEXCOORDINDEX];
        const DWORD ttff = in.textureStages[i][D3DTSS_TEXTURETRANSFORMFLAGS];
        const uint32_t mode = tci >> 16;
        s.tci = uint8_t(mode <= kTciSphereMap ? mode : kTciPassthru);
        s.index = uint8_t(tci & 7);
        s.count = uint8_t(ttff & 7);
        s.projected = (ttff & D3DTTFF_PROJECTED) != 0;
        if (s.tci == kTciPassthru)
        {
            s.srcCount = uint8_t(decl.texcoordCount[s.index]);
            // A missing texcoord produces 0 whatever the transform flags say: normalise to keep the key stable.
            if (s.srcCount == 0)
                memset(&s, 0, sizeof(s));
        }
        else if (s.tci != kTciCameraSpacePosition)
            normalUsed = true;
    }
    if (normalUsed)
    {
        k.hasNormal = decl.normal;
        k.normalizeNormals = decl.normal && rs[D3DRS_NORMALIZENORMALS] != 0;
    }

    memset(key.data, 0, sizeof(key.data));
    memcpy(key.data, &k, sizeof(k));
}

void BuildFFPSKey(const FFInputs& in, FFPSKey& key)
{
    PSKeyData k;
    memset(&k, 0, sizeof(k));

    uint32_t n = 0;
    for (; n < 8; n++)
    {
        const DWORD* ts = in.textureStages[n];
        const DWORD colorOp = ts[D3DTSS_COLOROP];
        if (colorOp <= D3DTOP_DISABLE || colorOp > D3DTOP_LERP)
            break;
        const DWORD colorArgs[3] = {ts[D3DTSS_COLORARG0], ts[D3DTSS_COLORARG1], ts[D3DTSS_COLORARG2]};
        const DWORD alphaArgs[3] = {ts[D3DTSS_ALPHAARG0], ts[D3DTSS_ALPHAARG1], ts[D3DTSS_ALPHAARG2]};
        const bool bound = in.textureTypes[n] != DxsoSamplerType::None;

        // DXVK / wined3d: a stage whose colour operation reads TEXTURE with no texture bound ends the cascade.
        const uint32_t colorMask = OpArgMask(colorOp);
        if (!bound)
        {
            bool readsTex = false;
            for (int a = 0; a < 3; a++)
                readsTex |= ((colorMask >> a) & 1) && (colorArgs[a] & D3DTA_SELECTMASK) == D3DTA_TEXTURE;
            if (readsTex)
                break;
        }

        PSStageKey& s = k.stages[n];
        DWORD alphaOp = ts[D3DTSS_ALPHAOP];
        if (alphaOp < D3DTOP_DISABLE || alphaOp > D3DTOP_LERP)
            alphaOp = D3DTOP_DISABLE;
        const uint32_t alphaMask = OpArgMask(alphaOp);
        s.colorOp = uint8_t(colorOp);
        s.alphaOp = uint8_t(alphaOp);
        bool sample = OpReadsTexture(colorOp) || OpReadsTexture(alphaOp);
        for (int a = 0; a < 3; a++)
        {
            if ((colorMask >> a) & 1)
            {
                s.colorArg[a] = uint8_t(colorArgs[a] & 0x3F);
                sample |= (colorArgs[a] & D3DTA_SELECTMASK) == D3DTA_TEXTURE;
            }
            if ((alphaMask >> a) & 1)
            {
                s.alphaArg[a] = uint8_t(alphaArgs[a] & 0x3F);
                sample |= (alphaArgs[a] & D3DTA_SELECTMASK) == D3DTA_TEXTURE;
            }
        }
        s.resultTemp = ts[D3DTSS_RESULTARG] == D3DTA_TEMP;
        if (sample && bound)
        {
            s.texType = uint8_t(in.textureTypes[n]);
            s.projected = (ts[D3DTSS_TEXTURETRANSFORMFLAGS] & D3DTTFF_PROJECTED) != 0;
        }
    }
    k.stageCount = uint8_t(n);

    if (n > 0)
    {
        // Stage 0 writing TEMP with alpha disabled: alpha = diffuse alpha (DXVK).
        PSStageKey& s0 = k.stages[0];
        if (s0.resultTemp && s0.alphaOp == D3DTOP_DISABLE)
        {
            s0.alphaOp = D3DTOP_SELECTARG1;
            s0.alphaArg[1] = D3DTA_DIFFUSE;
        }
        // The last stage always writes CURRENT.
        k.stages[n - 1].resultTemp = 0;
    }
    k.specular = in.renderStates[D3DRS_SPECULARENABLE] != 0;

    memset(key.data, 0, sizeof(key.data));
    memcpy(key.data, &k, sizeof(k));
}

// State block

void FillFFStateBlock(const FFInputs& in, FFStateBlock& b)
{
    memset(&b, 0, sizeof(b));
    const D3DMATRIX world = in.world ? *in.world : Identity();
    const D3DMATRIX view = in.view ? *in.view : Identity();
    const D3DMATRIX proj = in.projection ? *in.projection : Identity();

    const D3DMATRIX worldView = Mul(world, view);
    D3DMATRIX inv;
    Invert(worldView, inv);
    StoreMatrix(b.worldView, worldView);
    StoreMatrix(b.normalMatrix, Transpose(inv));
    StoreMatrix(b.projection, proj);
    StoreMatrix(b.worldViewProj, Mul(worldView, proj));
    for (int i = 0; i < 8; i++)
        StoreMatrix(b.textureTransforms[i], in.textureTransforms ? in.textureTransforms[i] : Identity());

    if (in.material)
    {
        StoreColor(b.materialDiffuse, in.material->Diffuse);
        StoreColor(b.materialAmbient, in.material->Ambient);
        StoreColor(b.materialSpecular, in.material->Specular);
        StoreColor(b.materialEmissive, in.material->Emissive);
        b.materialPower[0] = in.material->Power;
    }
    StoreD3DColor(b.globalAmbient, in.renderStates[D3DRS_AMBIENT]);
    StoreD3DColor(b.textureFactor, in.renderStates[D3DRS_TEXTUREFACTOR]);
    for (int i = 0; i < 8; i++)
        StoreD3DColor(b.stageConstants[i], in.textureStages[i][D3DTSS_CONSTANT]);

    // Pre-transformed vertices: screen -> clip space. z is kept only with depth testing on (DXVK: avoids clipping
    // UI drawn with garbage z when the depth test is off).
    const float w = in.viewport.Width ? float(in.viewport.Width) : 1.0f;
    const float h = in.viewport.Height ? float(in.viewport.Height) : 1.0f;
    b.viewportInvScale[0] = 2.0f / w;
    b.viewportInvScale[1] = -2.0f / h;
    b.viewportInvScale[2] = in.renderStates[D3DRS_ZENABLE] != D3DZB_FALSE ? 1.0f : 0.0f;
    b.viewportInvScale[3] = 1.0f;
    b.viewportInvOffset[0] = -1.0f - 2.0f * float(in.viewport.X) / w;
    b.viewportInvOffset[1] = 1.0f + 2.0f * float(in.viewport.Y) / h;

    const uint32_t count = in.lights ? (in.enabledLightCount < 8 ? in.enabledLightCount : 8) : 0;
    for (uint32_t i = 0; i < count; i++)
    {
        const D3DLIGHT9& l = in.lights[i];
        FFLight& o = b.lights[i];
        StoreColor(o.diffuse, l.Diffuse);
        StoreColor(o.specular, l.Specular);
        StoreColor(o.ambient, l.Ambient);
        const float pos[4] = {l.Position.x, l.Position.y, l.Position.z, 1.0f};
        const float dir[4] = {l.Direction.x, l.Direction.y, l.Direction.z, 0.0f};
        TransformRow(pos, view, o.position);
        TransformRow(dir, view, o.direction);
        const float len = sqrtf(o.direction[0] * o.direction[0] + o.direction[1] * o.direction[1] +
                                o.direction[2] * o.direction[2]);
        if (len > 0.0f)
            o.direction[0] /= len, o.direction[1] /= len, o.direction[2] /= len;
        o.params[0] = l.Range;
        o.params[1] = l.Falloff;
        o.params[2] = l.Attenuation0;
        o.params[3] = l.Attenuation1;
        o.params2[0] = l.Attenuation2;
        o.params2[1] = cosf(l.Theta / 2.0f);
        o.params2[2] = cosf(l.Phi / 2.0f);
        o.params2[3] = float(l.Type);
    }
}

// Vertex shader

namespace
{

// Material colour source expression (D3DMCS_MATERIAL / COLOR1 / COLOR2).
std::string MaterialSource(uint32_t src, const char* material)
{
    if (src == D3DMCS_COLOR1)
        return "v" + Str(kFFLocColor0);
    if (src == D3DMCS_COLOR2)
        return "v" + Str(kFFLocColor1);
    return std::string("ff.") + material;
}

std::string LightFunction(bool localViewer)
{
    std::string s =
        "// D3D9 light i of the given D3DLIGHTTYPE (1 point, 2 spot, 3 directional); P, N in view space.\n"
        "void ff_light(int i, int type, vec3 P, vec3 N, inout vec4 amb, inout vec4 dif, inout vec4 spec) {\n"
        "    vec4 p = ff.lights[i].params, p2 = ff.lights[i].params2;\n"
        "    vec3 L;\n"
        "    float att = 1.0;\n"
        "    if (type == 3) {\n"
        "        L = normalize(-ff.lights[i].direction.xyz);\n"
        "    } else {\n"
        "        vec3 d = ff.lights[i].position.xyz - P;\n"
        "        float dist = length(d);\n"
        "        L = normalize(d);\n"
        "        att = dist > p.x ? 0.0 : min(1.0 / (p.z + dist * (p.w + dist * p2.x)), 3.402823466e+38);\n"
        "        if (type == 2) {\n"
        "            float rho = dot(-L, ff.lights[i].direction.xyz);\n"
        "            att *= rho > p2.y ? 1.0 : rho > p2.z ? pow(clamp((rho - p2.z) / (p2.y - p2.z), 0.0, 1.0), p.y) : 0.0;\n"
        "        }\n"
        "    }\n"
        "    float NdotL = clamp(dot(N, L), 0.0, 1.0);\n";
    s += localViewer ? "    vec3 H = normalize(L - normalize(P));\n" : "    vec3 H = normalize(L - vec3(0.0, 0.0, 1.0));\n";
    s += "    float NdotH = clamp(dot(N, H), 0.0, 1.0);\n"
         "    amb += ff.lights[i].ambient * att;\n"
         "    dif += ff.lights[i].diffuse * (NdotL * att);\n"
         "    if (NdotL > 0.0 && NdotH > 0.0)\n"
         "        spec += ff.lights[i].specular * (pow(NdotH, ff.materialPower.x) * att);\n"
         "}\n";
    return s;
}

const char kGlslVertexFog[] =
    "// D3D9 vertex fog factor (D3DRS_FOGVERTEXMODE) for fog distance d.\n"
    "float ff_vertex_fog(float d) {\n"
    "    if (rs.fogModes.z == 3) return clamp((rs.fogParams.y - d) * rs.fogParams.w, 0.0, 1.0);\n"
    "    float e = d * rs.fogParams.z;\n"
    "    if (rs.fogModes.z == 2) e *= e;\n"
    "    return exp(-e);\n"
    "}\n";

const char kGlslSphereMap[] =
    "vec4 ff_spheremap(vec3 P, vec3 N) {\n"
    "    vec3 r = reflect(normalize(P), N);\n"
    "    float m = 2.0 * length(r + vec3(0.0, 0.0, 1.0));\n"
    "    return vec4(r.xy / m + 0.5, 0.0, 1.0);\n"
    "}\n";

// Emits the texcoord output of one stage (DXVK's compileVS texcoord loop, evaluated at generation time).
void EmitTexcoord(const VSKeyData& k, uint32_t n, std::string& body)
{
    const VSStageKey& s = k.stages[n];
    const std::string out = "out_T" + Str(n);
    if (s.tci == kTciPassthru && s.srcCount == 0)
    {
        body += "    " + out + " = vec4(0.0);\n";
        return;
    }

    const uint32_t flags = s.count;
    // Passing COUNT > 4 / COUNT1 / 0 skips the matrix (DXVK: "D3D9 does not apply the transformation matrix").
    const bool applyTransform = flags > D3DTTFF_COUNT1 && flags <= D3DTTFF_COUNT4;
    const bool doTransform = applyTransform && !k.positionT;
    uint32_t count = flags < 4 ? flags : 4;
    uint32_t projIndex = count ? count - 1 : 4;
    uint32_t knownZero = 0;  // components statically known to be 0 (skips redundant zeroing)

    std::string comment = "    // stage " + Str(n) + ": " + kTciNames[s.tci];
    if (s.tci == kTciPassthru)
        comment += " TEXCOORD" + Str(s.index) + " (" + Str(s.srcCount) + " components)";
    if (flags)
        comment += ", COUNT" + Str(flags);
    if (s.projected)
        comment += ", PROJECTED";
    body += comment + "\n";

    std::string expr;
    switch (s.tci)
    {
    default:
    case kTciPassthru:
    {
        // Components the declaration does not provide read as 0 (including w, which Vulkan would default to 1);
        // with a transform the first missing component is 1 instead.
        const std::string v = "v" + Str(kFFLocTexcoord0 + s.index);
        const uint32_t src = s.srcCount;
        const uint32_t oneAt = doTransform && src < 4 ? src : 4;
        if (src == 4)
            expr = v;
        else
        {
            expr = "vec4(" + v + "." + std::string(kSwz, src);
            for (uint32_t c = src; c < 4; c++)
            {
                expr += c == oneAt ? ", 1.0" : ", 0.0";
                if (c != oneAt)
                    knownZero |= 1u << c;
            }
            expr += ")";
        }
        if (!doTransform && !applyTransform)
            count = src;  // COUNT0, COUNT1, COUNT > 4: the count comes from the declaration
        projIndex = count ? count - 1 : 4;
        break;
    }
    case kTciCameraSpaceNormal:
        expr = "vec4(nrm, 1.0)";
        break;
    case kTciCameraSpacePosition:
        expr = "vpos";
        break;
    case kTciCameraSpaceReflection:
        expr = "vec4(reflect(normalize(vpos.xyz), nrm), 1.0)";
        break;
    case kTciSphereMap:
        expr = "ff_spheremap(vpos.xyz, nrm)";
        knownZero = 4;
        break;
    }
    // Texgen without a (valid) transform count: 3 components, no projection. (DXVK skips this for SPHEREMAP,
    // which zeroes the whole output with D3DTTFF_DISABLE; here it is treated like the other modes.)
    if (s.tci != kTciPassthru && !applyTransform)
    {
        count = 3;
        projIndex = 4;
    }
    if (doTransform)
    {
        expr = "ff.textureTransforms[" + Str(n) + "] * " + expr;
        knownZero = 0;
    }
    body += "    " + out + " = " + expr + ";\n";

    // Projection: the divisor (the last counted component) goes to w, where the pixel side divides by it.
    const bool project = s.projected && projIndex < 4;
    if (project && projIndex != 3)
    {
        body += "    " + out + ".w = " + out + "." + kSwz[projIndex] + ";\n";
        knownZero &= ~8u;
    }
    // Components past the count are 0.
    std::string zero;
    for (uint32_t c = count; c < (project ? 3u : 4u); c++)
        if (!((knownZero >> c) & 1))
            zero += kSwz[c];
    if (!zero.empty())
        body += "    " + out + "." + zero + " = " + (zero.size() == 1 ? "0.0" : "vec" + Str(uint32_t(zero.size())) + "(0.0)") + ";\n";
}

}  // namespace

std::string GenerateFFVertexShader(const FFVSKey& key, DxsoShaderInfo& info)
{
    VSKeyData k;
    memcpy(&k, key.data, sizeof(k));
    info = DxsoShaderInfo();
    info.isPixel = false;
    info.outputMask = (1u << kNumVaryings) - 1;

    // Inputs actually read.
    bool needNormal = k.lighting != 0, sphereMap = false;
    uint32_t texMask = 0;
    for (uint32_t i = 0; i < 8; i++)
    {
        const VSStageKey& s = k.stages[i];
        if (s.tci == kTciPassthru && s.srcCount)
            texMask |= 1u << s.index;
        if (s.tci == kTciCameraSpaceNormal || s.tci == kTciCameraSpaceReflection || s.tci == kTciSphereMap)
            needNormal = true;
        sphereMap |= s.tci == kTciSphereMap;
    }
    const bool readNormal = needNormal && k.hasNormal;

    auto addInput = [&](uint32_t loc, uint32_t usage, uint32_t index) { info.vsInputs.push_back({loc, usage, index}); };
    addInput(kFFLocPosition, k.positionT ? D3DDECLUSAGE_POSITIONT : D3DDECLUSAGE_POSITION, 0);
    if (readNormal)
        addInput(kFFLocNormal, D3DDECLUSAGE_NORMAL, 0);
    if (k.hasPSize)
        addInput(kFFLocPSize, D3DDECLUSAGE_PSIZE, 0);
    if (k.hasColor0)
        addInput(kFFLocColor0, D3DDECLUSAGE_COLOR, 0);
    if (k.hasColor1)
        addInput(kFFLocColor1, D3DDECLUSAGE_COLOR, 1);
    for (uint32_t i = 0; i < 8; i++)
        if (texMask & (1u << i))
            addInput(kFFLocTexcoord0 + i, D3DDECLUSAGE_TEXCOORD, i);

    static const char* const kUsageNames[] = {"POSITION", "BLENDWEIGHT", "BLENDINDICES", "NORMAL", "PSIZE",
                                              "TEXCOORD", "TANGENT", "BINORMAL", "TESSFACTOR", "POSITIONT",
                                              "COLOR", "FOG", "DEPTH", "SAMPLE"};

    std::string h = "#version 450\n";
    h += "// Fixed-function vertex shader (D3D9 transform, lighting, texcoord generation, vertex fog)\n\n";
    h += kGlslRenderStateBlock;
    h += kGlslFFStateBlock;
    h += "\n";
    for (const DxsoVertexInput& v : info.vsInputs)
        h += "layout(location = " + Str(v.reg) + ") in vec4 v" + Str(v.reg) + ";  // " + kUsageNames[v.usage] +
             Str(v.usageIndex) + "\n";
    h += "\n";
    for (uint32_t i = 0; i < 8; i++)
        h += "layout(location = " + Str(kLocTexcoord0 + i) + ") out vec4 out_T" + Str(i) + ";\n";
    h += "layout(location = " + Str(kLocColor0) + ") out vec4 out_C0;\n";
    h += "layout(location = " + Str(kLocColor0 + 1) + ") out vec4 out_C1;\n";
    h += "layout(location = " + Str(kLocFog) + ") out float out_Fog;\n";
    h += "out float gl_ClipDistance[6];\n";
    h += "invariant gl_Position;\n\n";

    h += kGlslVertexClip;
    if (!k.positionT)
        h += kGlslVertexFog;
    if (sphereMap)
        h += kGlslSphereMap;
    if (k.lighting)
        h += LightFunction(k.localViewer != 0);
    h += "\n";

    const std::string vPos = "v" + Str(kFFLocPosition);
    const std::string vC0 = "v" + Str(kFFLocColor0), vC1 = "v" + Str(kFFLocColor1);
    std::string b = "void main() {\n";

    // Position
    if (k.positionT)
    {
        // XYZRHW: screen space -> clip space, w = 1 / rhw (rhw == 0 -> 1).
        b += "    // pre-transformed (XYZRHW)\n";
        b += "    vec4 vpos = " + vPos + ";\n";
        b += "    float w = " + vPos + ".w == 0.0 ? 1.0 : 1.0 / " + vPos + ".w;\n";
        b += "    gl_Position = vec4((" + vPos + ".xyz * ff.viewportInvScale.xyz + ff.viewportInvOffset.xyz) * w, w);\n";
    }
    else
    {
        b += "    vec4 vpos = ff.worldView * " + vPos + ";  // view space\n";
        b += "    gl_Position = ff.worldViewProj * " + vPos + ";\n";
    }
    if (needNormal)
    {
        if (!readNormal)
            b += "    vec3 nrm = vec3(0.0);  // no normal in the declaration\n";
        else if (k.positionT)
            b += "    vec3 nrm = v" + Str(kFFLocNormal) + ".xyz;\n";
        else
            b += "    vec3 nrm = mat3(ff.normalMatrix) * v" + Str(kFFLocNormal) + ".xyz;\n";
        if (readNormal && k.normalizeNormals)
            b += "    if (any(notEqual(nrm, vec3(0.0)))) nrm = normalize(nrm);  // D3DRS_NORMALIZENORMALS\n";
    }

    // Colours
    b += "\n";
    if (k.lighting)
    {
        b += "    // lighting: " + Str(k.lightCount) + " light(s)" + (k.localViewer ? ", local viewer" : "") + "\n";
        b += "    vec4 lAmb = vec4(0.0), lDif = vec4(0.0), lSpec = vec4(0.0);\n";
        for (uint32_t i = 0; i < k.lightCount; i++)
            b += "    ff_light(" + Str(i) + ", " + Str(k.lightTypes[i]) + ", vpos.xyz, nrm, lAmb, lDif, lSpec);  // " +
                 kLightNames[k.lightTypes[i] & 3] + "\n";
        b += "    vec4 mDiffuse = " + MaterialSource(k.diffuseSource, "materialDiffuse") + ";\n";
        b += "    vec4 mAmbient = " + MaterialSource(k.ambientSource, "materialAmbient") + ";\n";
        b += "    vec4 mSpecular = " + MaterialSource(k.specularSource, "materialSpecular") + ";\n";
        b += "    vec4 mEmissive = " + MaterialSource(k.emissiveSource, "materialEmissive") + ";\n";
        b += "    vec4 c0 = mEmissive + mAmbient * (ff.globalAmbient + lAmb) + mDiffuse * lDif;\n";
        b += "    out_C0 = clamp(vec4(c0.rgb, mDiffuse.a), 0.0, 1.0);\n";
        b += "    out_C1 = clamp(mSpecular * lSpec, 0.0, 1.0);\n";
    }
    else
    {
        b += "    out_C0 = " + (k.hasColor0 ? Sat(vC0) : std::string("vec4(1.0)")) + ";\n";
        b += "    out_C1 = " + (k.hasColor1 ? Sat(vC1) : std::string("vec4(0.0)")) + ";\n";
    }

    // Texture coordinates
    b += "\n";
    for (uint32_t i = 0; i < 8; i++)
        EmitTexcoord(k, i, b);

    // Fog: vertex fog when enabled with table fog off, else the specular alpha (D3D9: the application's fog
    // factor; DXVK uses the vertex specular input, also when lit). Pre-transformed vertices always use it.
    b += "\n";
    b += "    float fog = " + (k.hasColor1 ? vC1 + ".a" : std::string("1.0")) + ";\n";
    if (!k.positionT)
    {
        b += "    if (rs.fogModes.x != 0 && rs.fogModes.y == 0 && rs.fogModes.z != 0)\n";
        b += "        fog = ff_vertex_fog(rs.fogModes.w != 0 ? length(vpos.xyz) : abs(vpos.z));\n";
    }
    b += "    out_Fog = fog;\n";
    if (k.hasPSize)
        b += "    gl_PointSize = v" + Str(kFFLocPSize) + ".x;\n";
    b += "    d3d_clip(gl_Position);\n";
    b += "}\n";
    return h + b;
}

// Pixel shader

namespace
{

struct PSGen
{
    const PSKeyData& k;

    std::string Tex(uint32_t n) const
    {
        return k.stages[n].texType ? "tex" + Str(n) : "vec4(1.0)";  // no texture: (1, 1, 1, 1)
    }

    std::string Arg(uint32_t a, uint32_t n) const
    {
        std::string s;
        switch (a & D3DTA_SELECTMASK)
        {
        case D3DTA_DIFFUSE:
            s = "in_C0";
            break;
        case D3DTA_CURRENT:
            s = "cur";
            break;
        case D3DTA_TEXTURE:
            s = Tex(n);
            break;
        case D3DTA_TFACTOR:
            s = "ff.textureFactor";
            break;
        case D3DTA_SPECULAR:
            s = "in_C1";
            break;
        case D3DTA_TEMP:
            s = "temp";
            break;
        case D3DTA_CONSTANT:
            s = "ff.stageConstants[" + Str(n) + "]";
            break;
        default:
            s = "vec4(1.0)";
            break;
        }
        if (a & D3DTA_COMPLEMENT)
            s = "(1.0 - " + s + ")";
        if (a & D3DTA_ALPHAREPLICATE)
            s += ".aaaa";
        return s;
    }

    // Result of op (vec4 expression). dst is the destination register (returned unchanged by no-op stages).
    std::string Op(uint32_t op, const uint8_t* argv, uint32_t n, const std::string& dst) const
    {
        const std::string z = Arg(argv[0], n), x = P(Arg(argv[1], n)), y = P(Arg(argv[2], n));
        switch (op)
        {
        case D3DTOP_SELECTARG1:
        case D3DTOP_PREMODULATE:  // not supported by D3D9 drivers in practice; treated as SELECTARG1
            return Arg(argv[1], n);
        case D3DTOP_SELECTARG2:
            return Arg(argv[2], n);
        case D3DTOP_MODULATE:
            return x + " * " + y;
        case D3DTOP_MODULATE2X:
            return Sat(x + " * " + y + " * 2.0");
        case D3DTOP_MODULATE4X:
            return Sat(x + " * " + y + " * 4.0");
        case D3DTOP_ADD:
            return Sat(x + " + " + y);
        case D3DTOP_ADDSIGNED:
            return Sat(x + " + " + y + " - 0.5");
        case D3DTOP_ADDSIGNED2X:
            return Sat("(" + x + " + " + y + " - 0.5) * 2.0");
        case D3DTOP_SUBTRACT:
            return Sat(x + " - " + y);
        case D3DTOP_ADDSMOOTH:
            return Sat(x + " + (1.0 - " + x + ") * " + y);
        case D3DTOP_BLENDDIFFUSEALPHA:
            return "mix(" + y + ", " + x + ", in_C0.a)";
        case D3DTOP_BLENDTEXTUREALPHA:
            return "mix(" + y + ", " + x + ", " + Tex(n) + ".a)";
        case D3DTOP_BLENDFACTORALPHA:
            return "mix(" + y + ", " + x + ", ff.textureFactor.a)";
        case D3DTOP_BLENDTEXTUREALPHAPM:
            return Sat(x + " + " + y + " * (1.0 - " + Tex(n) + ".a)");
        case D3DTOP_BLENDCURRENTALPHA:
            return "mix(" + y + ", " + x + ", cur.a)";
        case D3DTOP_MODULATEALPHA_ADDCOLOR:
            return Sat(x + " + " + x + ".a * " + y);
        case D3DTOP_MODULATECOLOR_ADDALPHA:
            return Sat(x + " * " + y + " + " + x + ".a");
        case D3DTOP_MODULATEINVALPHA_ADDCOLOR:
            return Sat(x + " + (1.0 - " + x + ".a) * " + y);
        case D3DTOP_MODULATEINVCOLOR_ADDALPHA:
            return Sat("(1.0 - " + x + ") * " + y + " + " + x + ".a");
        case D3DTOP_DOTPRODUCT3:
            return "vec4(" + Sat("dot(" + x + ".rgb - 0.5, " + y + ".rgb - 0.5) * 4.0") + ")";
        case D3DTOP_MULTIPLYADD:
            return Sat(P(z) + " + " + x + " * " + y);
        case D3DTOP_LERP:
            return "mix(" + y + ", " + x + ", " + P(z) + ")";
        case D3DTOP_BUMPENVMAP:  // only perturbs the next stage's coordinates
        case D3DTOP_BUMPENVMAPLUMINANCE:
        default:
            return dst;
        }
    }

    std::string StageComment(uint32_t n) const
    {
        const PSStageKey& s = k.stages[n];
        auto desc = [&](uint32_t op, const uint8_t* a) {
            std::string r = OpName(op);
            const uint32_t m = OpArgMask(op);
            if (!m)
                return r;
            r += "(";
            bool first = true;
            for (int i : {1, 2, 0})
                if ((m >> i) & 1)
                    r += (first ? "" : ", ") + ArgName(a[i]), first = false;
            return r + ")";
        };
        return "    // stage " + Str(n) + ": color " + desc(s.colorOp, s.colorArg) + ", alpha " +
               desc(s.alphaOp, s.alphaArg) + " -> " + (s.resultTemp ? "TEMP" : "CURRENT") + "\n";
    }
};

}  // namespace

std::string GenerateFFPixelShader(const FFPSKey& key, DxsoShaderInfo& info)
{
    PSKeyData k;
    memcpy(&k, key.data, sizeof(k));
    info = DxsoShaderInfo();
    info.isPixel = true;
    info.outputMask = 1;
    const uint32_t count = k.stageCount <= 8 ? k.stageCount : 8;
    PSGen g{k};

    std::string h = "#version 450\n";
    h += "// Fixed-function pixel shader (D3D9 texture stage blending), " + Str(count) + " stage(s)\n\n";
    h += kGlslRenderStateBlock;
    h += kGlslFFStateBlock;
    h += "\n";
    for (uint32_t n = 0; n < count; n++)
    {
        const DxsoSamplerType t = DxsoSamplerType(k.stages[n].texType);
        if (t == DxsoSamplerType::None)
            continue;
        info.samplers[n] = t;
        info.samplerMask |= 1u << n;
        const char* type = t == DxsoSamplerType::Cube ? "samplerCube" : t == DxsoSamplerType::Volume ? "sampler3D"
                                                                                                    : "sampler2D";
        h += "layout(set = 0, binding = " + Str(kBindingPSSampler0 + n) + ") uniform " + type + " s" + Str(n) + ";\n";
    }
    for (uint32_t n = 0; n < count; n++)
        if (k.stages[n].texType)
            h += "layout(location = " + Str(kLocTexcoord0 + n) + ") in vec4 in_T" + Str(n) + ";\n";
    h += "layout(location = " + Str(kLocColor0) + ") centroid in vec4 in_C0;\n";
    h += "layout(location = " + Str(kLocColor0 + 1) + ") centroid in vec4 in_C1;\n";
    h += "layout(location = " + Str(kLocFog) + ") in float in_Fog;\n";
    h += "layout(location = 0) out vec4 oC0;\n\n";
    h += kGlslPixelHelpers;
    h += "\n";

    std::string b = "void main() {\n";

    // Texture samples (in stage order: a stage after BUMPENVMAP needs the previous stage's sample).
    for (uint32_t n = 0; n < count; n++)
    {
        const PSStageKey& s = k.stages[n];
        if (!s.texType)
            continue;
        const std::string tc = "in_T" + Str(n), sn = Str(n);
        const bool is2D = s.texType == uint8_t(DxsoSamplerType::Tex2D);
        std::string coord = tc + (is2D ? ".xy" : ".xyz");
        if (s.projected)
            coord += " / " + tc + ".w";
        const bool bump = n > 0 && IsBumpOp(k.stages[n - 1].colorOp) && k.stages[n - 1].texType;
        if (bump)
        {
            const std::string pn = Str(n - 1), prev = "tex" + pn, m = "rs.bumpEnvMat[" + pn + "]";
            b += "    // stage " + sn + " coordinates perturbed by stage " + pn + "'s " + OpName(k.stages[n - 1].colorOp) + "\n";
            b += "    " + std::string(is2D ? "vec2" : "vec3") + " tc" + sn + " = " + coord + ";\n";
            b += "    tc" + sn + ".xy += vec2(dot(" + m + ".xz, " + prev + ".xy), dot(" + m + ".yw, " + prev + ".xy));\n";
            b += "    vec4 tex" + sn + " = texture(s" + sn + ", tc" + sn + ");\n";
            if (k.stages[n - 1].colorOp == D3DTOP_BUMPENVMAPLUMINANCE)
                b += "    tex" + sn + " *= clamp(" + prev + ".z * rs.bumpEnvLum[" + pn + "].x + rs.bumpEnvLum[" + pn +
                     "].y, 0.0, 1.0);\n";
        }
        else
            b += "    vec4 tex" + sn + " = texture(s" + sn + ", " + coord + ");\n";
    }

    // Stage 0's CURRENT is the diffuse colour; TEMP starts at 0.
    b += "    vec4 cur = in_C0, temp = vec4(0.0);\n";
    for (uint32_t n = 0; n < count; n++)
    {
        const PSStageKey& s = k.stages[n];
        const std::string dst = s.resultTemp ? "temp" : "cur";
        b += g.StageComment(n);
        const bool same = s.colorOp == s.alphaOp && memcmp(s.colorArg, s.alphaArg, 3) == 0;
        const std::string ce = g.Op(s.colorOp, s.colorArg, n, dst);
        if (same || s.colorOp == D3DTOP_DOTPRODUCT3)  // DOTPRODUCT3 also writes alpha
        {
            if (ce != dst)
                b += "    " + dst + " = " + ce + ";\n";
            continue;
        }
        const std::string ae = s.alphaOp == D3DTOP_DISABLE ? dst : g.Op(s.alphaOp, s.alphaArg, n, dst);
        if (ce != dst && ae != dst)
            b += "    " + dst + " = vec4(" + P(ce) + ".rgb, " + P(ae) + ".a);\n";
        else if (ce != dst)
            b += "    " + dst + ".rgb = " + P(ce) + ".rgb;\n";
        else if (ae != dst)
            b += "    " + dst + ".a = " + P(ae) + ".a;\n";
    }
    if (k.specular)
        b += "    cur.rgb = clamp(cur.rgb + in_C1.rgb, 0.0, 1.0);  // D3DRS_SPECULARENABLE\n";
    b += "    oC0 = cur;\n";
    b += "    oC0 = d3d_fog(oC0, in_Fog, gl_FragCoord.z / gl_FragCoord.w);\n";
    b += "    d3d_alpha_test(oC0.a);\n";
    b += "}\n";
    return h + b;
}

}  // namespace vk
}  // namespace rhi
