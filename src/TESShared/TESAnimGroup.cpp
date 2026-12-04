// File src: OR PDB (W:/Altar/Oblivion/Sources/TES Shared/TESAnimGroup.cpp).
#include <assert.h>
#include "BSHavok/bhkBlendCollisionObject.h"
#include "BSHavok/bhkBlendController.h"
#include "BSHavok/bhkCharacterController.h"
#include "BSHavok/bhkCollisionObject.h"
#include "BSHavok/bhkEntityListener.h"
#include "BSHavok/bhkMouseSpringAction.h"
#include "BSHavok/bhkNiCollisionObject.h"
#include "BSHavok/bhkRigidBody.h"
#include "BSHavok/bhkShape.h"
#include "BSHavok/bhkShapePhantom.h"
#include "BSHavok/bhkSimpleShapePhantom.h"
#include "BSHavok/bhkSphereShape.h"
#include "BSHavok/bhkWindListener.h"
#include "BSHavok/bhkWorld.h"
#include "BSHavok/bhkWorldM.h"
#include "BSHavok/bhkWorldObject.h"
#include "BSHavok/bhkConvert.h"
#include "TESShared/Havok/HavokStreambufFactory.h"
#include "BSShader/BSRenderedTexture.h"
#include "BSShader/BSShaderAccumulator.h"
#include "BSShader/BSShaderProperty.h"
#include "BSShader/TallGrassGroup.h"
#include "BSShader/DistantLODGroup.h"
#include "BSShader/BSTextureManager.h"
#include "BSShader/BSBatchRenderer.h"
#include "BSShader/BSShaderManager.h"
#include "BSShader/ShaderBuffer.h"
#include "BSShader/ShadowSceneNode.h"
#include "BSShared/BSArchive.h"
#include "BSShared/BSCullingProcess.h"
#include "BSShared/BSWindModifier.h"
#include "BSShared/BSXFlags.h"
#include <ctype.h>
#include "RHI/D3DXMath.h"
#include <float.h>
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiBlendAccumTransformInterpolator.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiBlendInterpolator.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiBoneLODController.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiControllerManager.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiControllerSequence.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiInterpolator.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiMultiTargetTransformController.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiQuatTransform.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiSingleInterpController.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiTextKeyExtraData.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiTransformController.h"
#include "Gamebryo2.0/CORELIBS/NiCollision/NiBoundingVolume.h"
#include "Gamebryo2.0/CORELIBS/NiCollision/NiPick.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiD3DPass.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiD3DTextureStage.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiD3DUtils.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiDX9Renderer.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiDX9TextureData.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiVBBlock.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiVBChip.h"
#include "Gamebryo2.0/CORELIBS/NiDX9Renderer/NiVBDynamicSet.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiAdditionalGeometryData.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiAlphaAccumulator.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiAlphaProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiAVObject.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiAVObjectPalette.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiBillboardNode.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiCamera.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiCloningProcess.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiDefaultAVObjectPalette.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiGeometry.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiLines.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiMaterialProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiMath.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiNode.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiObjectGroup.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiObjectNET.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiPixelData.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiPixelFormat.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiPoint3.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiPointLight.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiSkinData.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiSkinInstance.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiSmartPointer.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiSourceTexture.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiStencilProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiStream.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTArray.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTArrayImpl.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTexture.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTexturingProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTimeController.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTLargeArray.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTList.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTMap.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTMapBase.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTPointerAllocator.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTPointerMap.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTransform.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTriShape.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiTStringMap.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiVertexColorProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiViewerStrings.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiWireframeProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiZBufferProperty.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiMatrix3.h"
#include "Gamebryo2.0/CORELIBS/NiMain/Win32/NiProcessor.h"
#include "Gamebryo2.0/CORELIBS/NiSystem/NiFile.h"
#include "Gamebryo2.0/CORELIBS/NiSystem/NiSystem.h"
#include "Havok/sdk/include/common/hkvisualize/type/hkColor.h"
#include <hkbase/memory/hkMemory.h>
#include <hkbase/memory/hkThreadMemory.h>
#include <hkcollide/castutil/hkLinearCastInput.h>
#include <hkcollide/collector/bodypaircollector/hkAllCdBodyPairCollector.h>
#include <hkcollide/collector/pointcollector/hkAllCdPointCollector.h>
#include <hkcollide/collector/raycollector/hkAllRayHitCollector.h>
#include <hkdynamics/action/hkUnaryAction.h>
#include <hkdynamics/entity/hkEntity.h>
#include <hkdynamics/entity/hkRigidBody.h>
#include <hkdynamics/motion/rigid/hkRigidMotion.h>
#include <hkdynamics/Phantom/hkShapePhantom.h>
#include <hkmath/linear/hkVector4.h>
#include <hkutilities/mousespring/hkMouseSpringAction.h>
#include <hkvisualize/hkDebugDisplay.h>
#include <hkvisualize/type/hkColor.h>
#include <intrin.h>
#include <malloc.h>
#include <math.h>
#include <mbstring.h>
#include <new>
#include "Oblivion/AI/Actor.h"
#include "Oblivion/AI/AlarmPackage.h"
#include "Oblivion/AI/ArrowProjectile.h"
#include "Oblivion/AI/BaseProcess.h"
#include "Oblivion/AI/Character.h"
#include "Oblivion/AI/CombatController.h"
#include "Oblivion/AI/Creature.h"
#include "Oblivion/AI/DialoguePackage.h"
#include "Oblivion/AI/FleePackage.h"
#include "Oblivion/AI/HighProcess.h"
#include "Oblivion/AI/LowProcess.h"
#include "Oblivion/AI/MiddleHighProcess.h"
#include "Oblivion/AI/MobileObject.h"
#include "BSHavok/bhkRefObject.h"
#include "Oblivion/AI/PlayerCharacter.h"
#include "Oblivion/AI/SpectatorPackage.h"
#include "Oblivion/AI/TrespassPackage.h"
#include "Oblivion/Audio/ImpactMixer.h"
#include "TESShared/Havok/HitCaster.h"
#include "Oblivion/Interface/DebugText.h"
#include "Oblivion/Interface/FaderManager.h"
#include "Oblivion/Interface/Font.h"
#include "Oblivion/Interface/InterfaceManager.h"
#include "Oblivion/Interface/LockPickMenu.h"
#include "Oblivion/Interface/Menu.h"
#include "Oblivion/Interface/Menus/AlchemyMenu.h"
#include "Oblivion/Interface/Menus/BookMenu.h"
#include "Oblivion/Interface/Menus/ContainerMenu.h"
#include "Oblivion/Interface/Menus/CreditsMenu.h"
#include "Oblivion/Interface/Menus/EffectsSettingsMenu.h"
#include "Oblivion/Interface/Menus/HUDInfoMenu.h"
#include "Oblivion/Interface/Menus/HUDMainMenu.h"
#include "Oblivion/Interface/Menus/HudReticle.h"
#include "Oblivion/Interface/Menus/InventoryMenu.h"
#include "Oblivion/Interface/Menus/MagicMenu.h"
#include "Oblivion/Interface/Menus/MapMenu.h"
#include "Oblivion/Interface/MenuConsole.h"
#include "Oblivion/Interface/Menus/QuickKeysMenu.h"
#include "Oblivion/Interface/Menus/RaceSexMenu.h"
#include "Oblivion/Interface/Menus/RepairMenu.h"
#include "Oblivion/Interface/Menus/StatsMenu.h"
#include "Oblivion/Interface/Menus/TrainingMenu.h"
#include "Oblivion/Interface/Tile.h"
#include "Oblivion/Interface/Tile3D.h"
#include "Oblivion/Interface/TileMenu.h"
#include "Oblivion/Magic/ActiveEffect.h"
#include "Oblivion/Magic/DetectLifeEffect.h"
#include "Oblivion/Magic/MagicCaster.h"
#include "Oblivion/Magic/MagicProjectile.h"
#include "Oblivion/Magic/MagicShaderHitEffect.h"
#include "Oblivion/Magic/MagicTarget.h"
#include "Oblivion/Magic/SunDamageEffect.h"
#include "Oblivion/Magic/ValueModifierEffect.h"
#include "Oblivion/Misc/SceneGraph.h"
#include "Oblivion/Misc/SeenData.h"
#include "Oblivion/Pathfinding/AStarNode.h"
#include "Oblivion/Pathfinding/AStarWorldNode.h"
#include "Oblivion/Pathfinding/PathLow.h"
#include "Oblivion/Pathfinding/PathMiddleHigh.h"
#include "Oblivion/AI/ProcessLists.h"
#include "SDK/BSMemory/CriticalSection.h"
#include "SDK/BSMemory/MemoryHeap.h"
#include <stdexcept>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include "TESShared/ActorValue.h"
#include "TESShared/Animation.h"
#include "TESShared/BirthSigns.h"
#include "TESShared/BSAnimGroupSequence.h"
#include "TESShared/BSFadeNode.h"
#include "TESShared/BSSimpleList.h"
#include "TESShared/BSString.h"
#include "TESShared/BSTempNodeManager.h"
#include "TESShared/BSTexturePalette.h"
#include "TESShared/DistantLODLoader.h"
#include "TESShared/ExteriorCellLoader.h"
#include "TESShared/ExtraDataList.h"
#include "TESShared/FaceGen/BSFaceGenAnimationData.h"
#include "TESShared/FaceGen/BSFaceGenManager.h"
#include "TESShared/FaceGen/BSFaceGenModel.h"
#include "TESShared/FaceGen/BSFaceGenNiNode.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiFloatExtraData.h"
#include "TESShared/FileIO/BSFile.h"
#include "TESShared/FileIO/FileFinder.h"
#include "TESShared/GridCell.h"
#include "TESShared/GridDistant.h"
#include "TESShared/Havok/CellMopp.h"
#include "TESShared/Havok/HavokError.h"
#include "TESShared/Havok/SpecificItemCollector.h"
#include "TESShared/Havok/TESArrowTargetListener.h"
#include "TESShared/Havok/TESTrapListener.h"
#include "TESShared/Havok/TESWaterListener.h"
#include "TESShared/IOManager.h"
#include "TESShared/BSTaskManager.h"
#include "TESShared/Magic/AlchemyItem.h"
#include "TESShared/Magic/EffectItem.h"
#include "TESShared/Magic/EffectItemList.h"
#include "TESShared/Magic/EffectSetting.h"
#include "TESShared/Magic/EffectSettingCollection.h"
#include "TESShared/Magic/EnchantmentItem.h"
#include "TESShared/Magic/MagicItem.h"
#include "TESShared/Magic/MagicItemForm.h"
#include "TESShared/Magic/MagicItemObject.h"
#include "TESShared/Magic/MagicSystem.h"
#include "TESShared/Magic/SpellItem.h"
#include "TESShared/ModelLoader.h"
#include "TESShared/NiTreeCtrl.h"
#include "TESShared/Package.h"
#include "TESShared/PackageLocation.h"
#include "TESShared/PackageTarget.h"
#include "TESShared/RegionSystem/TESRegion.h"
#include "TESShared/RegionSystem/TESRegionData.h"
#include "TESShared/RegionSystem/TESRegionDataLandscape.h"
#include "TESShared/RegionSystem/TESRegionDataMap.h"
#include "TESShared/RegionSystem/TESRegionDataSound.h"
#include "TESShared/RegionSystem/TESRegionList.h"
#include "TESShared/RegionSystem/TESRegionPointList.h"
#include "TESShared/TESScriptCompiler.h"
#include "TESShared/Settings/Setting.h"
#include "TESShared/Sky/Clouds.h"
#include "TESShared/Sky/Moon.h"
#include "TESShared/Sky/Precipitation.h"
#include "TESShared/Sky/Sky.h"
#include "TESShared/Sky/Stars.h"
#include "TESShared/Sky/Sun.h"
#include "TESShared/SpeedTree/BSTreeManager.h"
#include "TESShared/SpeedTree/BSTreeModel.h"
#include "TESShared/SpeedTree/BSTreeNode.h"
#include "TESShared/TeleportData.h"
#include "TESShared/TempEffects/BSTempEffectGeometryDecal.h"
#include "TESShared/TES.h"
#include "TESShared/TESActorBase.h"
#include "TESShared/TESAIForm.h"
#include "TESShared/TESAnimGroup.h"
#include "TESShared/TESBipedModelForm.h"
#include "TESShared/TESClass.h"
#include "TESShared/TESClimate.h"
#include "TESShared/TESCombatStyle.h"
#include "TESShared/TESConnectedPoint.h"
#include "TESShared/TESContainer.h"
#include "TESShared/TESCreature.h"
#include "TESShared/TESDataHandler.h"
#include "TESShared/TESEffectShader.h"
#include "TESShared/TESEnchantableForm.h"
#include "TESShared/TESEyes.h"
#include "TESShared/TESFaction.h"
#include "TESShared/TESFile.h"
#include "TESShared/TESForm.h"
#include "TESShared/TESGlobal.h"
#include "TESShared/TESHair.h"
#include "TESShared/Havok/TEShavokUtilities.h"
#include "TESShared/TESIcon.h"
#include "TESShared/TESIdleForm.h"
#include "TESShared/TESLand.h"
#include "TESShared/TESLandTexture.h"
#include "TESShared/TESLeveledList.h"
#include "TESShared/TESLight.h"
#include "TESShared/TESLoadScreen.h"
#include "TESShared/TESModel.h"
#include "TESShared/TESNPC.h"
#include "TESShared/TESObject.h"
#include "TESShared/TESObjectANIO.h"
#include "TESShared/TESObjectAPPA.h"
#include "TESShared/TESObjectARMO.h"
#include "TESShared/TESObjectBOOK.h"
#include "TESShared/TESObjectCELL.h"
#include "TESShared/TESObjectCLOT.h"
#include "TESShared/TESObjectREFR.h"
#include "TESShared/TESObjectSTAT.h"
#include "TESShared/TESObjectTREE.h"
#include "TESShared/TESObjectWEAP.h"
#include "TESShared/TESPathGrid.h"
#include "TESShared/TESQuest.h"
#include "TESShared/TESQuestStage.h"
#include "TESShared/TESQuestTarget.h"
#include "TESShared/TESRace.h"
#include "TESShared/TESSaveLoadGame.h"
#include "TESShared/TESScript.h"
#include "TESShared/TESSkill.h"
#include "TESShared/TESSound.h"
#include "TESShared/TESTerrainLODQuad.h"
#include "TESShared/TESTexture.h"
#include "TESShared/TESTopic.h"
#include "TESShared/TESTopicInfo.h"
#include "TESShared/TESWater.h"
#include "TESShared/TESWaterForm.h"
#include "TESShared/TESWeather.h"
#include "TESShared/TESWeightForm.h"
#include "TESShared/TESWorldSpace.h"
#include "TESShared/ThreadSafeStructures.h"
#include <time.h>
#include "Types.h"
#include <vector>
#include <windows.h>
#include <xmmintrin.h>
#include "TESShared/MessageHandler.h"
#include "TESShared/Havok/XBlendSettings.h"
#include "TESShared/Settings/XRegSetting.h"
#include "TESShared/Settings/XINISetting.h"

// GLOBAL PC1.2.1 0x00B102B8 XB1.2.1 ? PC1.2 0x00B102B8 PC1.1 0x00AD1288 PC1.0 0x00ABBC88 XB1.0 ?. Name src: OR PDB
const char* animMoveInfo[4] = { "", "Sneak", "Swim", "Fly" };

// GLOBAL PC1.2.1 0x00B102C8 XB1.2.1 ? PC1.2 0x00B102C8 PC1.1 0x00AD1298 PC1.0 0x00ABBC98 XB1.0 ?. Name src: OR PDB
const char* animWeaponInfo[6] = { "", "HandToHand", "OneHand", "TwoHand", "Staff", "Bow" };

// GLOBAL PC1.2.1 0x00B102E0 XB1.2.1 ? PC1.2 0x00B102E0 PC1.1 0x00AD12B0 PC1.0 0x00ABBCB0 XB1.0 ?. Name src: OR PDB
ANIM_GROUP_INFO animGroupInfo[43] = {
    { "Idle", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "DynamicIdle", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "SpecialIdle", false, AGS_SPECIAL_IDLE, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "Forward", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "Backward", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "Left", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "Right", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "FastForward", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "FastBackward", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "FastLeft", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "FastRight", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "DodgeForward", false, AGS_LOWER_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "DodgeBack", false, AGS_LOWER_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "DodgeLeft", false, AGS_LOWER_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "DodgeRight", false, AGS_LOWER_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "TurnLeft", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "TurnRight", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "Equip", false, AGS_RIGHT_ARM, AGAT_EQUIP, { AGA_EQUIP_START, AGA_EQUIP_ATTACH, AGA_EQUIP_STOP, AGA_NONE } },
    { "Unequip", false, AGS_RIGHT_ARM, AGAT_UNEQUIP, { AGA_UNEQUIP_START, AGA_UNEQUIP_DETACH, AGA_UNEQUIP_STOP, AGA_NONE } },
    { "AttackBow", false, AGS_RIGHT_ARM, AGAT_ATTACK_BOW, { AGA_BOW_START, AGA_BOW_ATTACH, AGA_BOW_HOLD, AGA_BOW_RELEASE, AGA_BOW_STOP } },
    { "AttackLeft", true, AGS_RIGHT_ARM, AGAT_ATTACK, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_SWITCH, AGA_ATTACK_STOP, AGA_NONE } },
    { "AttackRight", true, AGS_RIGHT_ARM, AGAT_ATTACK, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_SWITCH, AGA_ATTACK_STOP, AGA_NONE } },
    { "AttackPower", false, AGS_RIGHT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "AttackForwardPower", false, AGS_RIGHT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "AttackBackPower", false, AGS_RIGHT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "AttackLeftPower", false, AGS_RIGHT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "AttackRightPower", false, AGS_RIGHT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "BlockIdle", false, AGS_LEFT_ARM, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "BlockHit", true, AGS_RIGHT_ARM, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "BlockAttack", true, AGS_RIGHT_ARM, AGAT_BLOCK_ATTACK, { AGA_BLOCK_START, AGA_BLOCK_ATTACK, AGA_BLOCK_STOP, AGA_NONE } },
    { "Recoil", true, AGS_RIGHT_ARM, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "Stagger", true, AGS_LOWER_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "Death", true, AGS_WHOLE_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "TorchIdle", false, AGS_LEFT_HAND, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "CastSelf", true, AGS_LEFT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "CastTouch", true, AGS_LEFT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "CastTarget", true, AGS_LEFT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "CastSelfAlt", true, AGS_LEFT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "CastTouchAlt", true, AGS_LEFT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "CastTargetAlt", true, AGS_LEFT_ARM, AGAT_ATTACK_POWER, { AGA_ATTACK_START, AGA_ATTACK_HIT, AGA_ATTACK_POWER_STOP, AGA_NONE } },
    { "JumpStart", false, AGS_LOWER_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
    { "JumpLoop", false, AGS_LOWER_BODY, AGAT_LOOP, { AGA_LOOP_START, AGA_LOOP_STOP, AGA_NONE } },
    { "JumpLand", false, AGS_LOWER_BODY, AGAT_START_STOP, { AGA_START, AGA_STOP, AGA_NONE } },
};

// GLOBAL PC1.2.1 0x00B108EC XB1.2.1 ? PC1.2 0x00B108EC PC1.1 0x00AD1960 PC1.0 0x00ABC360 XB1.0 ?. Name src: OR PDB
const char* animGroupSectionNames[5] = { "LowerBody", "LeftArm", "LeftHand", "RightArm", "SpecialIdle" };

extern const char* g_apAnimGroupEnumNames[16];

// Name src: OR PDB.
// FUNCTION PC1.2.1 INLINEE XB1.2.1 ? PC1.2 INLINEE PC1.1 INLINEE PC1.0 INLINEE XB1.0 ?.
inline void TESAnimGroup::SetSoundTime(UInt32 aiIndex, float afValue)
{
    if (GetSound(aiIndex)) sounds[aiIndex].fTime = afValue;
}


// FUNCTION PC1.2.1 0x0051AF50 XB1.2.1 0x822694E0 PC1.2 0x0051B1A0 PC1.1 0x005100B0 PC1.0 0x00510610 XB1.0 ?.

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051A9B0 XB1.2.1 ? PC1.2 0x0051AC10 PC1.1 0x0050FC70 PC1.0 0x005101B0 XB1.0 ?.
UInt16 TESAnimGroup::AnimGroup(ANIM_GROUP_MOVE_ENUM aeMove, ANIM_GROUP_WEAPON_ENUM aeWeapon, ANIM_GROUP_ENUM aeType)
{
    return (((aeMove << 4) + aeWeapon) << 8) + aeType;
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051A9D0 XB1.2.1 ? PC1.2 0x0051AC30 PC1.1 0x0050FC90 PC1.0 0x005101D0 XB1.0 ?.
ANIM_GROUP_MOVE_ENUM TESAnimGroup::GetMove(UInt16 asType)
{
    return (ANIM_GROUP_MOVE_ENUM)(asType >> 12);
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051A9E0 XB1.2.1 ? PC1.2 0x0051AC40 PC1.1 0x0050FCA0 PC1.0 0x005101E0 XB1.0 ?.
ANIM_GROUP_WEAPON_ENUM TESAnimGroup::GetWeapon(UInt16 asType)
{
    return (ANIM_GROUP_WEAPON_ENUM)((asType >> 8) & 0xF);
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051AA00 XB1.2.1 ? PC1.2 0x0051AC60 PC1.1 0x0050FCB0 PC1.0 0x005101F0 XB1.0 ?.
ANIM_GROUP_ENUM TESAnimGroup::GetType(UInt16 asType)
{
    return (ANIM_GROUP_ENUM)(asType & 0xFF);
}

// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AC50 XB1.2.1 ? PC1.2 0x0051AEA0 PC1.1 0x005100D0 PC1.0 0x00510630 XB1.0 ?.
ANIM_GROUP_MOVE_ENUM TESAnimGroup::GetMove()
{
    return (ANIM_GROUP_MOVE_ENUM)(sType >> 12);
}

// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AC60 XB1.2.1 ? PC1.2 0x0051AEB0 PC1.1 0x005100E0 PC1.0 0x00510640 XB1.0 ?.
ANIM_GROUP_WEAPON_ENUM TESAnimGroup::GetWeapon()
{
    return (ANIM_GROUP_WEAPON_ENUM)((sType >> 8) & 0xF);
}

// Folded with TESActorBaseData::GetSpellPoints (identical code).
// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051A9F0 XB1.2.1 ? PC1.2 0x0051AC50 PC1.1 F0x00517470 PC1.0 F0x004610F0 XB1.0 ?.
UInt16 TESAnimGroup::GetAnimGroupType()
{
    return sType;
}

// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AAA0 XB1.2.1 ? PC1.2 0x0051AD00 PC1.1 0x0050FD50 PC1.0 0x00510290 XB1.0 ?.
bool TESAnimGroup::IsPowerAttack()
{
    SInt32 group = GetType(sType);
    return (group >= 0x16 && group <= 0x1A) ? true : false;
}

// Folded with LowProcess::IsAFollower (identical code).
// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AAD0 XB1.2.1 ? PC1.2 F0x00629000 PC1.1 F0x0061B880 PC1.0 F0x0061BAE0 XB1.0 ?.
char TESAnimGroup::GetMorphType()
{
    return cMorphKey;
}

// Name & args & locals src: OR PDB.
// FUNCTION PC1.2.1 0x0051ACF0 XB1.2.1 0x82269740 PC1.2 0x0051AF40 PC1.1 0x0050FD70 PC1.0 0x005102B0 XB1.0 ?.
void TESAnimGroup::SetSoundCount(UInt32 aiCount)
{
    UInt32 cnt = soundCount;
    this->soundCount = aiCount;
    if (!aiCount)
    {
        g_formHeap.FreeIfNotNull(sounds);
        sounds = 0;
        return;
    }
    if (cnt)
    {
        GROUP_SOUND* sounds_old = (GROUP_SOUND*)g_formHeap.AllocateMemory(cnt * sizeof(GROUP_SOUND), 1);
        memcpy(sounds_old, sounds, cnt * sizeof(GROUP_SOUND));
        sounds = (GROUP_SOUND*)g_formHeap.Reallocate(sounds, this->soundCount * sizeof(GROUP_SOUND));
        UInt32 n = cnt;
        if (n > this->soundCount)
            n = this->soundCount;
        memcpy(sounds, sounds_old, n * sizeof(GROUP_SOUND));
        g_formHeap.FreeIfNotNull(sounds_old);
        for (n = cnt; n < this->soundCount; n++)
        {
            sounds[n].pSound = 0;
            sounds[n].fTime = 0.0f;
            sounds[n].cVolume = 0xFA;
            sounds[n].fPitch = 1.0f;
        }
    }
    else
    {
        sounds = (GROUP_SOUND*)g_formHeap.AllocateMemory(aiCount * sizeof(GROUP_SOUND), 1);
        for (UInt32 n = 0; n < this->soundCount; n++)
        {
            sounds[n].pSound = 0;
            sounds[n].fTime = 0.0f;
            sounds[n].cVolume = 0xFA;
            sounds[n].fPitch = 1.0f;
        }
    }
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051AE20 XB1.2.1 0x82269F50 PC1.2 0x0051B070 PC1.1 0x0050FEC0 PC1.0 0x00510400 XB1.0 ?.
float TESAnimGroup::GetTime(ANIM_GROUP_ACTION groupAction)
{
    if (groupAction < 0)
    {
        Warning("Invalid anim group action (action %d too small) in %s (%04X).", groupAction, animGroupInfo[GetType(sType)].pName, sType);
        return 0.0f;
    }
    if ((UInt32)groupAction >= frameCount)
    {
        Warning("Invalid anim group action (action %d too big %d max) in %s (%04x).", groupAction, frameCount, animGroupInfo[GetType(sType)].pName, sType);
        return 0.0f;
    }
    if (!times)
        return 0.0f;
    else if (_isnan(times[groupAction]))
    {
        Warning("Time %d in group %04X is QNAN", groupAction, sType);
        return 0.0f;
    }
    else
        return times[groupAction];
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 F0x004BEF50 XB1.2.1 ? PC1.2 F0x004E7C40 PC1.1 F0x004DDBF0 PC1.0 F0x005104C0 XB1.0 ?.
void TESAnimGroup::SetSpeed(NiPoint3* apSpeed)
{
    speed = *apSpeed;
}

// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AED0 XB1.2.1 ? PC1.2 0x0051B120 PC1.1 0x0050FF80 PC1.0 0x005104E0 XB1.0 ?.
float TESAnimGroup::GetSpeed()
{
    return speed.Length();
}

// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AAB0 XB1.2.1 ? PC1.2 0x0051AD10 PC1.1 0x0050FFB0 PC1.0 0x00510510 XB1.0 ?.
NiPoint3 TESAnimGroup::GetDeltaPerSecond()
{
    return speed;
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051AAE0 XB1.2.1 ? PC1.2 0x0051AD30 PC1.1 0x0050FFD0 PC1.0 0x00510530 XB1.0 ?.
bool TESAnimGroup::IsIdleAnim(UInt16 asGroup)
{
    switch (GetType((UInt16)asGroup))
    {
    case 0x00:
    case 0x01:
    case 0x1B:
    case 0x21:
        return true;
    default:
        return false;
    }
}

// FUNCTION PC1.2.1 0x0051ABD0 XB1.2.1 ? PC1.2 0x0051AE20 PC1.1 0x0050FC00 PC1.0 0x00510140 XB1.0 ?.
TESAnimGroup::~TESAnimGroup()
{
    delete times;
    times = 0;
    g_formHeap.FreeIfNotNull(sounds);
    sounds = 0;
    soundCount = 0;
}

// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AC70 XB1.2.1 ? PC1.2 0x0051AEC0 PC1.1 0x005100F0 PC1.0 0x00510650 XB1.0 ?.
ANIM_GROUP_ENUM TESAnimGroup::GetType()
{
    return GetType(sType);
}

// Action names of the group types, one column per type.
// GLOBAL PC1.2.1 0x00B10900 XB1.2.1 ? PC1.2 0x00B10900 PC1.1 0x00AD18C0 PC1.0 0x00ABC2C0 XB1.0 ?. Name src: OR PDB
const char* animGroupActionNames[5][8] =
{
    { "Start", "Start", "Start", "Start", "Start", "Start", "Start", "Start" },
    { "End", "End", "Attach", "Detach", "Hit", "Hit", "Attack", "Attach" },
    { "", "", "End", "End", "a:", "End", "End", "Hold" },
    { "", "", "", "", "End", "", "", "Release" },
    { "", "", "", "", "", "", "", "End" },
};

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051AA10 XB1.2.1 0x82269598 PC1.2 0x0051AC70 PC1.1 0x0050FCC0 PC1.0 0x00510200 XB1.0 ?.
void TESAnimGroup::SetType(UInt16 asType)
{
    sType = asType;
    SInt32 n = 0;
    do
    {
        UInt32 uiType = animGroupInfo[asType & 0xFF].eAction;
        if (!*animGroupActionNames[n][uiType])
            break;
        n++;
    } while (n < 5);
    frameCount = n;
    if (times)
        delete[] times;
    if (frameCount)
    {
        times = new float[frameCount];
        memset(times, 0, frameCount * 4);
    }
    else
        times = 0;
}

// Args src: FNV PDB.
// FUNCTION PC1.2.1 0x0051AB30 XB1.2.1 0x82269428 PC1.2 0x0051AD80 PC1.1 0x00510020 PC1.0 0x00510580 XB1.0 ?.
TESAnimGroup::TESAnimGroup(UInt16 asType)
{
    times = 0;
    cMorphKey = 0;
    cBlendFrames = 0;
    speed = NiPoint3::ZERO;
    SetType(asType);
    sounds = 0;
    soundCount = 0;
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051AC80 XB1.2.1 0x82269690 PC1.2 0x0051AED0 PC1.1 0x00510100 PC1.0 0x00510660 XB1.0 ?.
bool TESAnimGroup::IsAttackAction(UInt16 asGroup)
{
    // An empty section holds 0xFF or 0xFFFF, both past the end of animGroupInfo.
    if (GetType(asGroup) >= ANIM_GROUP_COUNT)
        return false;
    ANIM_GROUP_ACTION_TYPE eType = animGroupInfo[GetType(asGroup)].eAction;
    return eType == AGAT_ATTACK_POWER || eType == AGAT_ATTACK || eType == AGAT_ATTACK_BOW || eType == AGAT_BLOCK_ATTACK;
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051ACC0 XB1.2.1 0x822696F8 PC1.2 0x0051AF10 PC1.1 0x00510140 PC1.0 0x005106A0 XB1.0 ?.
bool TESAnimGroup::IsPowerAttackAction(UInt16 asGroup)
{
    if (GetType(asGroup) >= ANIM_GROUP_COUNT)
        return false;
    return animGroupInfo[GetType(asGroup)].eAction == AGAT_ATTACK_POWER;
}

// Name src: OR PDB.
// FUNCTION PC1.2.1 0x0051AF00 XB1.2.1 ? PC1.2 0x0051B150 PC1.1 0x00510FA0 PC1.0 0x00511500 XB1.0 ?.
bool TESAnimGroup::IsIdleAnim()
{
    switch (GetType(sType))
    {
    case 0:
    case 1:
    case 27:
    case 33:
        return true;
    }
    return false;
}



// Text of the key a sound event names: the key index in the low byte, the text offset above it.
// Name src: inferred.
// FUNCTION PC1.2.1 INLINEE XB1.2.1 ? PC1.2 INLINEE PC1.1 INLINEE PC1.0 INLINEE XB1.0 ?.
static inline const char* TESAnimGroup_EventText(BSAnimGroupSequence* apSequence, UInt32 auiKey, UInt32 auiSkip)
{
    NiTextKeyExtraData* pKeys = apSequence->GetTextKeys();
    UInt32 uiNumKeys;
    const char* pText = pKeys->GetKeys(uiNumKeys)[auiKey & 0xFF].GetText();
    return pText + (auiKey >> 8) + auiSkip;
}

// Plays the sounds whose times fall in (afPrevious, afCurrent] (wrapping when the group looped) and runs the sound
// events: footsteps, creature sounds, weapon draw and sheathe, lip sync, moving sound stops and horse sounds.
// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051AF70 XB1.2.1 0x82269900 PC1.2 0x0051B1C0 PC1.1 0x00510170 PC1.0 0x005106D0 XB1.0 ?.
void TESAnimGroup::PlaySounds(TESObjectREFR* apRef, float afStartTime, float afStopTime,
    BSAnimGroupSequence* apSequence)
{
    bool bWrapped = false;
    if (afStopTime < afStartTime)
        bWrapped = true;
    for (UInt32 i = 0; i < soundCount; i++)
    {
        GROUP_SOUND* pSound = i < this->soundCount ? &sounds[i] : 0;
        float fTime = pSound->fTime;
        if (!((bWrapped && (fTime > afStartTime || fTime <= afStopTime)) || (fTime > afStartTime && fTime <= afStopTime)))
            continue;
        if (pSound->pSound)
        {
            AudioManager* pAudio = appMain->GetAudioManager();
            if (!pAudio)
                continue;
            TESSound::SOUND_DATA2 kData = pSound->pSound->GetData();
            UInt32 uiFlags = (((UInt8)(kData.iFlags >> 6) & 1) ? 1 : 2) | 0x100;
            TESGameSoundHandle* pHandle = pAudio->GetSoundHandle(pSound->pSound->GetFormID(), uiFlags, 1);
            if (!pHandle)
                continue;
            NiPoint3 kPos = apRef->GetLocationOnReference();
            pHandle->SetPosition(kPos.x, kPos.y, kPos.z);
            pHandle->SetVolume((float)(pSound->cVolume / 255.0f));
            pHandle->SetFrequency(pSound->fPitch);
            pAudio->RegisterMovingSound(*(UInt32*)pHandle, apRef);
            TESSound* pSnd = pSound->pSound;
            TESSound::SOUND_DATA2 kData2 = pSnd->GetData();
            pHandle->Play((bool)((UInt8)(kData2.iFlags >> 4) & 1));
            delete pHandle;
        }
        else switch (pSound->eType)
        {
        case 13:
            pPlayer->PlayImpactBasedHitShader(apRef);
            break;
        case 12:
        {
            float fTime = 1.0f;
            UInt32 uiNumKeys;
            apSequence->GetTextKeys()->GetKeys(uiNumKeys);
            if (uiNumKeys)
                fTime = (float)atof(TESAnimGroup_EventText(apSequence, pSound->iEnumData, 0x11));
            appMain->GetAudioManager()->StopMovingSounds(apRef, fTime);
            break;
        }
        case 14:
        {
            // Horse footsteps: only creatures (horses) carrying a rider.
            if (!apRef->IsActor())
                break;
            Creature* pHorse = dynamic_cast<Creature*>(apRef);
            if (!pHorse || !pHorse->GetRider())
                break;
            TESGameSoundHandle* pHandle = pHorse->PlaySoundByEditorName("FSTHorseSoft", 0, 0x102, 1);
            if (pHandle)
                delete pHandle;
            break;
        }
        case 15:
        {
            if (!apRef->IsActor())
                break;
            Creature* pHorse = dynamic_cast<Creature*>(apRef);
            if (!pHorse || !pHorse->GetRider())
                break;
            TESGameSoundHandle* pHandle = pHorse->PlaySoundByEditorName("FSTHorseRide", 0, 0x102, 1);
            if (pHandle)
                delete pHandle;
            break;
        }
        case 0:
        case 1:
        case 2:
        case 3:
            ImpactMixer::PlayFootstep(apRef, pSound->eType);
            break;
        case 4:
        case 5:
        case 6:
        {
            if (!apRef->IsActor())
                break;
            Actor* pActor = dynamic_cast<Actor*>(apRef);
            if (!pActor || !pActor->IsCreature())
                break;
            TESCreature* pCreature = dynamic_cast<TESCreature*>(apRef->GetObjectReference());
            AudioManager* pAudio = appMain->GetAudioManager();
            const TESSound* pCreatureSound = pCreature->PickCreatureSound((CREATURE_SOUND_TYPE)pSound->eType);
            if (!pCreatureSound || !pAudio)
                break;
            TESGameSoundHandle* pHandle = pAudio->GetSoundHandle(pCreatureSound->GetFormID(), 0x102, 1);
            if (!pHandle)
                break;
            NiPoint3 kPos = apRef->GetLocationOnReference();
            pHandle->SetPosition(kPos.x, kPos.y, kPos.z);
            pAudio->RegisterMovingSound(*(UInt32*)pHandle, apRef);
            pHandle->SetVolume(0.98f);
            pHandle->SetFrequency(1.0f);
            pHandle->Play(0);
            delete pHandle;
            break;
        }
        case 9:
            ImpactMixer::PlayEquipSound(apRef, 9);
            break;
        case 10:
            ImpactMixer::PlayEquipSound(apRef, 10);
            break;
        case 11:
        {
            if (!apSequence)
                break;
            NiNode* pNode = (apRef && apRef == pPlayer) ? (NiNode*)pPlayer->spInventoryPC : 0;
            BSFaceGenAnimationData* pFaceAnim = apRef->GetFaceAnimationData(pNode);
            UInt32 uiNumKeys;
            apSequence->GetTextKeys()->GetKeys(uiNumKeys);
            if (!pFaceAnim || !uiNumKeys)
                break;
            pFaceAnim->AddAnimationDataFromNote(
                TESAnimGroup_EventText(apSequence, pSound->iEnumData, 0xB));
            break;
        }
        }
    }
}

// Builds the TESAnimGroup of a loaded KF sequence. It copies the priority of the accumulation root track to its
// NonAccum track, reads the weapon and movement prefixes of the file name, then parses the text keys: "m:" morph
// keys, "Blend:" frames, "Sound:"/"Enum:" sound events and the action keys of the group named like the sequence,
// whose times fill the group's action times. Problems are reported as warnings with the warning box suppressed.
// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x0051B490 XB1.2.1 0x8226A038 PC1.2 0x0051B6E0 PC1.1 0x00510610 PC1.0 0x00510B70 XB1.0 ?.
TESAnimGroup* TESAnimGroup::LoadAnimGroup(NiControllerSequence* apSequence, const char* apModelName)
{
    bool bshowWarning = MessageHandler::QDisableWarningMessageBox();
    bool bError = false;
    TESAnimGroup* panimGroup = 0;
    UInt32 uiGroup = 0xFF;
    UInt32 iactionIndex = 0;
    UInt32 uiPrefix = 0;
    UInt32 uiSuffix = 0;
    const char* ptestName = strrchr(apModelName, '\\');
    MessageHandler::SetDisableWarningMessageBox(1);
    char* paccumName = apSequence->m_pcAccumRoot;
    SInt32 iaccumIndex = -1;
    SInt32 inonAccumIndex = -1;
    char message[0x104];
    char cnonAccumName[0x40];
    sprintf(cnonAccumName, "%s NonAccum", paccumName);
    for (UInt32 n = 0; n < apSequence->GetArraySize(); n++)
    {
        char* pName;
        apSequence->GetObjectNameAt(n, pName);
        if (!stricmp(paccumName, pName))
            iaccumIndex = n;
        else if (!stricmp(cnonAccumName, pName))
            inonAccumIndex = n;
        NiFree(pName);
        if (iaccumIndex != -1 && inonAccumIndex != -1)
        {
            apSequence->SetPriority(inonAccumIndex, apSequence->GetPriority(iaccumIndex));
            break;
        }
    }
    if (ptestName)
    {
        ptestName++;
        for (UInt32 n = 1; n < 4; n++)
        {
            if (!_strnicmp(ptestName, animMoveInfo[n], strlen(animMoveInfo[n])))
            {
                uiPrefix = n;
                ptestName += strlen(animMoveInfo[n]);
                break;
            }
        }
        for (UInt32 n = 1; n < 6; n++)
        {
            if (!_strnicmp(ptestName, animWeaponInfo[n], strlen(animWeaponInfo[n])))
            {
                uiSuffix = n;
                break;
            }
        }
    }
    NiTextKeyExtraData* pTextKeys = apSequence->GetTextKeys();
    if (pTextKeys)
    {
        UInt32 numKeys;
        NiTextKey* key = pTextKeys->GetKeys(numKeys);
        for (UInt32 n = 0; n < numKeys; n++)
        {
            char* keyText = key[n].GetText();
            float time = key[n].GetTime();
            char* pfirstLineOfKeyText = keyText;
            if (!pfirstLineOfKeyText)
            {
                Warning("AnimGroup empty note key at time %.2f in sequence '%s' in model '%s'.", time,
                apSequence->GetName(), apModelName);
                bError = true;
                continue;
            }
            for (;;)
            {
                bool bAgain = false;
                if (!strlen(pfirstLineOfKeyText))
                    break;
                if (*pfirstLineOfKeyText == '\r')
                    pfirstLineOfKeyText = TESAnimGroup::GetTextKey(pfirstLineOfKeyText);
                if (!_strnicmp(pfirstLineOfKeyText, NiControllerSequence::pMorphTag, strlen(NiControllerSequence::pMorphTag)))
                {
                    if (!panimGroup->cMorphKey)
                        panimGroup->cMorphKey = pfirstLineOfKeyText[2];
                }
                else if (!_strnicmp(pfirstLineOfKeyText, "Blend:", 6))
                {
                    if (pfirstLineOfKeyText[6] != ' ')
                        panimGroup->cBlendFrames = (UInt8)atoi(pfirstLineOfKeyText + 6);
                    else
                        panimGroup->cBlendFrames = (UInt8)atoi(pfirstLineOfKeyText + 7);
                }
                else if (!_strnicmp(pfirstLineOfKeyText, "Sound:", 6) || !_strnicmp(pfirstLineOfKeyText, "Enum:", 5))
                {
                    bool benum = !_strnicmp(pfirstLineOfKeyText, "Enum:", 5);
                    if (panimGroup)
                    {
                        char* cr = strchr(pfirstLineOfKeyText, '\r');
                        if (cr)
                            *cr = 0;
                        strcpy(message, benum ? pfirstLineOfKeyText + 6 : pfirstLineOfKeyText + 7);
                        char* pFirst = 0;
                        char* pSecond = 0;
                        char* pSeparator = strchr(message, ',');
                        if (!pSeparator)
                            pSeparator = strchr(message, ' ');
                        if (pSeparator)
                        {
                            pFirst = pSeparator + 1;
                            *pSeparator = 0;
                            if (pFirst)
                            {
                                while (*pFirst == ' ' && *pFirst != '\r')
                                    pFirst++;
                                pSeparator = strchr(pFirst, ',');
                                if (!pSeparator)
                                    pSeparator = strchr(pFirst, ' ');
                                if (pSeparator)
                                {
                                    pSecond = pSeparator + 1;
                                    *pSeparator = 0;
                                }
                            }
                        }
                        bool bBad = true;
                        if (benum)
                        {
                            UInt32 uiEnum = 0;
                            for (; uiEnum < 0x10; uiEnum++)
                            {
                                if (!stricmp(g_apAnimGroupEnumNames[uiEnum], message))
                                    break;
                            }
                            if (uiEnum < 0x10)
                            {
                                UInt32 uiCode = ((pfirstLineOfKeyText - keyText) << 8) | n;
                                UInt32 soundCount = panimGroup->soundCount;
                                panimGroup->SetSoundCount(soundCount + 1);
                                if (soundCount < panimGroup->soundCount && panimGroup->sounds)
                                    panimGroup->sounds[soundCount].fTime = time;
                                panimGroup->SetSoundEnum(soundCount, (ANIM_ENUM)uiEnum, uiCode);
                                bBad = false;
                            }
                        }
                        else if (TESSound* pSound = (TESSound*)pDataHandler->GetSound(message))
                        {
                            UInt32 soundCount = panimGroup->soundCount;
                            panimGroup->SetSoundCount(soundCount + 1);
                            if (soundCount < panimGroup->soundCount && panimGroup->sounds)
                                panimGroup->sounds[soundCount].fTime = time;
                            if (soundCount < panimGroup->soundCount && panimGroup->sounds)
                                panimGroup->sounds[soundCount].pSound = pSound;
                            if (pFirst)
                            {
                                float fChance = (float)atof(pFirst);
                                if (soundCount < panimGroup->soundCount && panimGroup->sounds)
#if OBLIVION_VERSION < OBLIVION_1_2_0214
                                    panimGroup->sounds[soundCount].cVolume = (UInt8)(SInt32)(fChance * 250.0f);
#else
                                    panimGroup->sounds[soundCount].cVolume = (UInt8)(SInt32)(fChance * 250.0);
#endif
                            }
                            if (pSecond)
                            {
                                float fVolume = (float)atof(pSecond);
                                if (soundCount < panimGroup->soundCount && panimGroup->sounds)
                                    panimGroup->sounds[soundCount].fPitch = fVolume;
                            }
                            bBad = false;
                        }
                        if (bBad)
                        {
#if OBLIVION_VERSION < OBLIVION_1_2_0214
                            Warning("Bad note string \"%s\" frame %d in \"%s\".", pfirstLineOfKeyText, FastFloatToInt(time * 30.0f),
#else
                            Warning("Bad note string \"%s\" frame %d in \"%s\".", pfirstLineOfKeyText, FastFloatToInt(time * 30.0),
#endif
                                apModelName);
                            bError = true;
                        }
                        if (cr)
                            *cr = '\r';
                    }
                }
                else
                {
                    // Action keys of the group named like the sequence; once found only that group is tried.
                    SInt32 uiFound;
                    bool bFound = false;
                    for (uiFound = 0; uiFound < 0x2B; uiFound++)
                    {
                        if (uiGroup != 0xFF)
                            uiFound = uiGroup;
                        if (!stricmp(apSequence->GetName(), animGroupInfo[uiFound].pName))
                        {
                            bFound = true;
                            break;
                        }
                        if (uiFound == uiGroup)
                            break;
                    }
                    if (bFound)
                    {
                        {
                            ANIM_GROUP_ACTION* peKey = &animGroupInfo[uiFound].eActions[iactionIndex];
                            uiGroup = uiFound;
                            UInt32 uiKey = *peKey;
                            if (uiKey != 0xFFFFFFFF)
                            {
                                const char* pAction = animGroupActionNames[uiKey][animGroupInfo[uiFound].eAction];
                                if (!_strnicmp(pfirstLineOfKeyText, pAction, strlen(pAction)))
                                {
                                    if (!panimGroup)
                                    {
                                        if (uiFound == 2)
                                            panimGroup = new TESAnimGroup(uiFound);
                                        else
                                            panimGroup = new TESAnimGroup(uiFound + (((uiPrefix << 4) + uiSuffix) << 8));
                                    }
                                    if (time > -1.0f && panimGroup->times && uiKey < panimGroup->frameCount)
                                        panimGroup->times[uiKey] = time;
                                    if (uiFound != 2)
                                    {
                                        if (animGroupInfo[uiFound].eAction == AGAT_LOOP)
                                        {
                                            if (apSequence->GetCycleType() != NiTimeController::LOOP)
                                            {
                                                Warning("'%s' should be a looping animation.", apModelName);
                                                bError = true;
                                            }
                                        }
                                        else if (apSequence->GetCycleType() == NiTimeController::LOOP)
                                        {
                                            Warning("'%s' should NOT be a looping animation.", apModelName);
                                            bError = true;
                                        }
                                    }
                                    iactionIndex++;
                                }
                                else if (iactionIndex == ANIM_GROUP_ACTION_COUNT || *peKey == AGA_NONE)
                                {
                                    char* cr = strchr(pfirstLineOfKeyText, '\r');
                                    if (cr)
                                        *cr = 0;
                                    Warning("Bad note string \"%s\" frame %d in \"%s\".", pfirstLineOfKeyText,
#if OBLIVION_VERSION < OBLIVION_1_2_0214
                                        FastFloatToInt(time * 30.0f), apModelName);
#else
                                        FastFloatToInt(time * 30.0), apModelName);
#endif
                                    if (cr)
                                        *cr = '\r';
                                    bError = true;
                                }
                            }
                        }
                    }
                    if (uiFound == 0x2B)
                    {
                        Warning("AnimGroup unable to find sequence '%s' in model '%s'.", apSequence->GetName(), apModelName);
                        bError = true;
                        break;
                    }
                }
                // Further notes of the same key follow on the next non-empty line.
                if (pfirstLineOfKeyText)
                {
                    char* pNext = strchr(pfirstLineOfKeyText, '\n');
                    if (pNext)
                    {
                        for (; *pNext; pNext++)
                        {
                            if (*pNext != '\r' && *pNext != '\n')
                            {
                                pfirstLineOfKeyText = pNext;
                                bAgain = true;
                                break;
                            }
                        }
                    }
                }
                if (!bAgain)
                    break;
            }
        }
        if (panimGroup)
        {
            SInt32 iEnd;
            switch (animGroupInfo[(UInt8)panimGroup->sType].eAction)
            {
            case 2:
            case 3:
            case 5:
                iEnd = 2;
                break;
            case 4:
                iEnd = 3;
                break;
            case 7:
                iEnd = 4;
                break;
            default:
                iEnd = 1;
                break;
            }
            double dEnd = panimGroup->GetTime((ANIM_GROUP_ACTION)iEnd);
            if (panimGroup->GetTime(AGA_START) >= dEnd)
            {
                Warning("%s: End frame is less than or equal to Start frame in \"%s\".",
                    animGroupInfo[(UInt8)panimGroup->sType].pName, apModelName);
                bError = true;
            }
        }
    }
    MessageHandler::SetDisableWarningMessageBox(bshowWarning);
    if (bError)
        Warning("Animation group note problem. See %s file.", GetWarningFileName());
    return panimGroup;
}

// Name & args src: OR PDB.
// FUNCTION PC1.2.1 0x004BEF50 XB1.2.1 ? PC1.2 0x004E7C40 PC1.1 0x004DDBF0 PC1.0 0x005104C0 XB1.0 ?.
void TESConnectedPoint::SetCoord(const NiPoint3& aCoord)
{
    PointCoord = aCoord;
}
