#include <string>
#include <string.h> /* For strlen */

#include "GameTimeConstants.h"
#include "ParticleConstants.h"
#include "ColourConstants.h"
#include "HalfLifeConstants.h"
#include "PSysInterface.h"
#include <d3dtypes.h> /* For RGBA_MAKE */

#include "Audio.h"                /* For GAudio */
#include "Creature.h"             /* For Creature */
#include "CreatureReceiveSpell.h" /* For CreatureReceiveSpell */
#include "FireEffect.h"           /* For FireEffect */
#include "GJAnimVolFX.h"          /* For GJAnimVolFX */
#include "GJUtils.h"              /* For GJUtils */
#include "GJVnoise.h"             /* For Noise */
#include "Game.h"                 /* For GGame */
#include "Global.h"               /* For GGlobal */
#include "Interface.h"            /* For GInterface */
#include "InterfaceStatus.h"      /* For GInterfaceStatus */
#include "JPSysInterface.h"       /* For GJPSysInterface */
#include "MagicSysPhase.h"        /* For MagicSysPhase */
#include "MagicVortex.h"          /* For LandscapeVortex */
#include "PSysAtomCore.h"         /* For AtomCollection, AtomCore */
#include "PSysEditor.h"           /* For PSysEditorInterface */
#include "PSysFileData.h"         /* For PSysFileData */
#include "PSysGesture.h"          /* For DisplayGestures */
#include "PSysGlobal.h"           /* For PSysGlobal */
#include "PSysLightMaps.h"        /* For PSysLightMaps */
#include "PSysModifiers.h"        /* For DrawOffsetDecay */
#include "PSysProperties.h"       /* For UR_Lightning_CollectionData */
#include "PSysRules.h"            /* For UR_GesturingRecognised, UR_LightSheetOnObject, UR_VolFXOnObject */
#include "PSysSound.h"            /* For PSysSoundsInterface */
#include "PSys3d.h"               /* For PSysUtilityPSys */
#include "Spell.h"                /* For class Spell */
#include "SpellPointInf.h"        /* For SpellPointInf */
#include "SpriteBank.h"           /* For SpriteBank */

#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h> /* For LH3DCameraChecker */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DStorm.h>         /* For LH3DStorm */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For LH3DTech */
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h>     /* For LHVideoPlayer */

#define INTRO_FADE_START_SECONDS 58
#define INTRO_FADE_END_SECONDS   60

long          PSysGlobal::CitadelHeartBeamMesh = MSH_S_COLUMN;
long          PSysGlobal::TownCentreBeamMesh = MSH_S_COLUMN;
PARTICLE_TYPE PSysGlobal::PreloadTypes[PSYS_PRELOAD_TYPE_COUNT] = {
	PARTICLE_TYPE_GESTURE,              //
	PARTICLE_TYPE_GESTURE_LOCAL,        //
	PARTICLE_TYPE_MANA_PATH,            //
	PARTICLE_TYPE_MAGIC_OBJECT_CREATED, //
	PARTICLE_TYPE_SPELL_FAIL,           //
	PARTICLE_TYPE_GRIP_LANDSCAPE,       //
	PARTICLE_TYPE_ON_FIRE,              //
};
bool32_t PSysGlobal::DrawParticles = true;
bool32_t PSysGlobal::DrawSprites = true;
bool32_t PSysGlobal::DrawObjects = true;
bool32_t PSysGlobal::RotateSprites = true;
bool32_t PSysGlobal::DrawManagers = true;
bool32_t PSysGlobal::DrawChainTriangles = true;
bool32_t PSysGlobal::DrawChains = true;
bool32_t PSysGlobal::AnimateUVs = true;
bool32_t PSysGlobal::ZSortObjects = true;
bool32_t PSysGlobal::LightMeshesWithSun = true;
bool32_t PSysGlobal::FaceCameraVolBlendMeshes = true;
bool32_t PSysGlobal::DrawAtoms = true;
bool32_t PSysGlobal::InterpolateAtoms = true;
bool32_t PSysGlobal::ApplyLightningEffect = true;
bool32_t PSysGlobal::ApplyManaPathNoise = true;
bool32_t PSysGlobal::UpdateParticles = true;
bool32_t PSysGlobal::AnimateAtoms = true;
bool32_t PSysGlobal::CameraPathsEnabled = true;
bool32_t PSysGlobal::ProcessLightningStrikes = true;
bool32_t PSysGlobal::ProcessObjectArcs = true;
bool32_t PSysGlobal::ExplosionsDestroyObjects = true;
bool32_t PSysGlobal::RunGameLoop = true;
bool32_t PSysGlobal::RunDrawLoop = true;
bool32_t PSysGlobal::ProcessUtilityPSys = true;
bool32_t PSysGlobal::ProcessFire = true;
bool32_t PSysGlobal::ProcessManaPath = true;
bool32_t PSysGlobal::ProcessGesture = true;
bool32_t PSysGlobal::ProcessBeliefSprites = true;

bool32_t PSysGlobal::WireframeMeshes;
bool32_t PSysGlobal::FadeMeshEdges;
long     PSysGlobal::SpellEventMode;
bool32_t PSysGlobal::ChainSharpJoints;
bool32_t PSysGlobal::ChainUseUpVector;

GJArray<PSysFileData*> GJPSysInterface::FileData;
GJArray<const char*>   GJPSysInterface::FileNames;

uint32_t PSysInterface::PSysCheckSum;

// BW1W120 00936c4c BW1M119 01650804
static const float PhaseCycleSeconds = 3.33f;

// BW1W120 00d4ebec BW1M119 01b4291c
static bool32_t ReloadFileData = false;
// BW1W120 00d4ebf8 BW1M119 01b42914
static float PhaseFraction = 0.0f;
// BW1W120 00d4ebfc BW1M119 01b42910
static long TimerCount = 0;
// BW1W120 00d4ebf4 BW1M119 01b42918
static bool32_t DebugDrawFireEffects = false;

// BW1W120 inlined BW1M119 inlined
template <class T> static inline void FillArray(GJArray<T>& array, const T& value)
{
	array.FillWith(array.Size, value);
}

void GJPSysInterface::InitFileNames()
{
	// BW1W120 00d4ebe8 BW1M119 01b42920
	static bool initialised = false;
	if (initialised)
	{
		return;
	}
	FileData.SetSize(PARTICLE_TYPE_LAST);
	FillArray(FileData, (PSysFileData*)NULL);
	FileNames.SetSize(PARTICLE_TYPE_LAST);
	FillArray(FileNames, (const char*)"");
	FileNames[PARTICLE_TYPE_KB_TEST] = PSYS_FILE_DATA_PATH "SF_Fireworks2.txt";
	FileNames[PARTICLE_TYPE_SPELL_SELECTION] = PSYS_FILE_DATA_PATH "SF_SpellSelection.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM] = PSYS_FILE_DATA_PATH "SF_SimpleBeam.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_ON_CITADEL] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCitadel.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_CREATURE_SWAP] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCreatureSwap.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES] = PSYS_FILE_DATA_PATH "SF_Butterflies.txt";
	FileNames[PARTICLE_TYPE_FLIES] = PSYS_FILE_DATA_PATH "SF_Flies.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_ButterfliesOnObject.txt";
	FileNames[PARTICLE_TYPE_FLIES_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_FliesOnObject.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_EVIL] = PSYS_FILE_DATA_PATH "SF_FlockFlyingCastEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_GOOD] = PSYS_FILE_DATA_PATH "SF_FlockFlyingCastGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_EVIL] = PSYS_FILE_DATA_PATH "SF_FlockFlyingRainEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_GOOD] = PSYS_FILE_DATA_PATH "SF_FlockFlyingRainGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_GROUND_DUST] = PSYS_FILE_DATA_PATH "SF_FlockGroundDust.txt";
	FileNames[PARTICLE_TYPE_BONFIRE] = PSYS_FILE_DATA_PATH "SF_Bonfire.txt";
	FileNames[PARTICLE_TYPE_SMOKE] = PSYS_FILE_DATA_PATH "SF_Smoke.txt";
	FileNames[PARTICLE_TYPE_EVIL_SMOKE] = PSYS_FILE_DATA_PATH "SF_EvilSmoke.txt";
	FileNames[PARTICLE_TYPE_STEAM] = PSYS_FILE_DATA_PATH "SF_Steam.txt";
	FileNames[PARTICLE_TYPE_BANG] = PSYS_FILE_DATA_PATH "SF_SmokeExplode.txt";
	FileNames[PARTICLE_TYPE_FLASH] = PSYS_FILE_DATA_PATH "SF_Flash.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_POISONED] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_FISH] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFoodFish.txt";
	FileNames[PARTICLE_TYPE_WOOD_PICKUP] = PSYS_FILE_DATA_PATH "SF_MultiPickUpWood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN] = PSYS_FILE_DATA_PATH "SF_MultiPutDownFood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN_POISONED] = PSYS_FILE_DATA_PATH "SF_MultiPutDownFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_WOOD_PUTDOWN] = PSYS_FILE_DATA_PATH "SF_MultiPutDownWood.txt";
	FileNames[PARTICLE_TYPE_TOWN_BELIEF] = PSYS_FILE_DATA_PATH "SF_TownBelief.txt";
	FileNames[PARTICLE_TYPE_CREATURE_GESTURE] = PSYS_FILE_DATA_PATH "SF_CreatureGestureChain.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_TeleportOnHolder.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_IN_HAND] = PSYS_FILE_DATA_PATH "SF_TeleportInHand.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_VORTEX] = PSYS_FILE_DATA_PATH "SF_TeleportVortex.txt";
	FileNames[PARTICLE_TYPE_VILLAGER_TELEPORT] = PSYS_FILE_DATA_PATH "SF_TeleportVillager.txt";
	FileNames[PARTICLE_TYPE_SPELLDISPENSER_VORTEX] = PSYS_FILE_DATA_PATH "SF_SpellDispenserVortex.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OBJECT_MOVER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexObjectMover.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_LIGHTMAP] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexLightMap.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_IN_BEFORE] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexInBefore.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_IN_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexInAfter.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OUT_BEFORE] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexInBefore.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OUT_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexOutAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_BEFORE] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoBefore.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_LIGHTMAP] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoLightMap.txt";
	FileNames[PARTICLE_TYPE_FIREWORK] = PSYS_FILE_DATA_PATH "SF_FireWorks.txt";
	FileNames[PARTICLE_TYPE_PLAYER_ICON_FOUNTAIN] = PSYS_FILE_DATA_PATH "SF_PlayerIconFountain.txt";
	FileNames[PARTICLE_TYPE_SPELL_FAIL] = PSYS_FILE_DATA_PATH "SF_FailedApply.txt";
	FileNames[PARTICLE_TYPE_GRIP_LANDSCAPE] = PSYS_FILE_DATA_PATH "SF_GripLandscape.txt";
	FileNames[PARTICLE_TYPE_MAGIC_OBJECT_CREATED] = PSYS_FILE_DATA_PATH "SF_MagicObjectCreated.txt";
	FileNames[PARTICLE_TYPE_OBJECT_APPEAR] = PSYS_FILE_DATA_PATH "SF_MagicObjectCreated2.txt";
	FileNames[PARTICLE_TYPE_CREATURE_TARGET] = PSYS_FILE_DATA_PATH "SF_CreatureTarget.txt";
	FileNames[PARTICLE_TYPE_CREATURE_CAST_VISUAL] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCreatureCast.txt";
	FileNames[PARTICLE_TYPE_FOREST_CREATED] = PSYS_FILE_DATA_PATH "SF_ForestCreated.txt";
	FileNames[PARTICLE_TYPE_SINGING_STONES_HEAL] = PSYS_FILE_DATA_PATH "SF_SingingStonesHeal.txt";
	FileNames[PARTICLE_TYPE_PILEFOOD_SPEEDUP] = PSYS_FILE_DATA_PATH "SF_SparklesFromObject.txt";
	FileNames[PARTICLE_TYPE_HIGHLIGHT_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_HighlightOnObject.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_VolFXArtifact.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX] = PSYS_FILE_DATA_PATH "SF_VolFX.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_CITADEL] = PSYS_FILE_DATA_PATH "SF_VolFXCitadel.txt";
	FileNames[PARTICLE_TYPE_ON_FIRE] = PSYS_FILE_DATA_PATH "SF_OnFire.txt";
	FileNames[PARTICLE_TYPE_EXPLODE_OBJECT] = PSYS_FILE_DATA_PATH "SF_ExplodeObject.txt";
	FileNames[PARTICLE_TYPE_MANA_PATH] = PSYS_FILE_DATA_PATH "SF_ManaPathNew.txt";
	FileNames[PARTICLE_TYPE_BELIEF_SPRITE] = PSYS_FILE_DATA_PATH "SF_BeliefSprite.txt";
	FileNames[PARTICLE_TYPE_GESTURE] = PSYS_FILE_DATA_PATH "SF_Gesture.txt";
	FileNames[PARTICLE_TYPE_GESTURE_LOCAL] = PSYS_FILE_DATA_PATH "SF_GestureChain.txt";
	FileNames[PARTICLE_TYPE_LEAVES] = PSYS_FILE_DATA_PATH "SF_Forest.txt";
	FileNames[PARTICLE_TYPE_SHIELD] = PSYS_FILE_DATA_PATH "SF_DefenseSphere.txt";
	FileNames[PARTICLE_TYPE_PHYSICAL_SHIELD_FX] = PSYS_FILE_DATA_PATH "SF_PhysicalShieldFX.txt";
	FileNames[PARTICLE_TYPE_SHIELD_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_DefenseSphereOnHolder.txt";
	FileNames[PARTICLE_TYPE_SHIELD_IN_HAND] = PSYS_FILE_DATA_PATH "SF_DefenseSphereInHand.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE] = PSYS_FILE_DATA_PATH "SF_BeamExplosionSingle.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_ONE] = PSYS_FILE_DATA_PATH "SF_BeamExplosionMany.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_TWO] = PSYS_FILE_DATA_PATH "SF_BeamExplosionLoads.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_CITADEL] = PSYS_FILE_DATA_PATH "SF_BeamExplosionCitadel.txt";
	FileNames[PARTICLE_TYPE_BEAM_EXPLOSION_FX] = PSYS_FILE_DATA_PATH "SF_BeamExplosionFX.txt";
	FileNames[PARTICLE_TYPE_WOOD] = PSYS_FILE_DATA_PATH "SF_Wood.txt";
	FileNames[PARTICLE_TYPE_FIREBALL] = PSYS_FILE_DATA_PATH "SF_FireBallThrow.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_ONE] = PSYS_FILE_DATA_PATH "SF_FireBallThrowPU.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_TWO] = PSYS_FILE_DATA_PATH "SF_FireBallThrowPU2.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_IN_HAND] = PSYS_FILE_DATA_PATH "SF_FireBallInHand.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_FireBallOnHolder.txt";
	FileNames[PARTICLE_TYPE_HEAL] = PSYS_FILE_DATA_PATH "SF_HealChakra.txt";
	FileNames[PARTICLE_TYPE_HEAL_FX] = PSYS_FILE_DATA_PATH "SF_HealChakra.txt";
	FileNames[PARTICLE_TYPE_HEAL_PU_ONE] = PSYS_FILE_DATA_PATH "SF_HealChakraPU.txt";
	FileNames[PARTICLE_TYPE_HEAL_IN_HAND] = PSYS_FILE_DATA_PATH "SF_HealChakraInHand.txt";
	FileNames[PARTICLE_TYPE_HEAL_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_HealChakraOnHolder.txt";
	FileNames[PARTICLE_TYPE_FOOD] = PSYS_FILE_DATA_PATH "SF_Food.txt";
	FileNames[PARTICLE_TYPE_FOOD_POISONED] = PSYS_FILE_DATA_PATH "SF_Food.txt";
	FileNames[PARTICLE_TYPE_WATER] = PSYS_FILE_DATA_PATH "SF_Water.txt";
	FileNames[PARTICLE_TYPE_WATER_PU_ONE] = PSYS_FILE_DATA_PATH "SF_WaterPU1.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND] = PSYS_FILE_DATA_PATH "SF_WaterInHand.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_WaterInHandPU1.txt";
	FileNames[PARTICLE_TYPE_WATER_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_WaterOnHolder.txt";
	FileNames[PARTICLE_TYPE_STORM_CAST] = PSYS_FILE_DATA_PATH "SF_StormCast.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND] = PSYS_FILE_DATA_PATH "SF_LightningStormInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningStormInHandPU1.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningStormInHandPU2.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_LightningStormOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT] = PSYS_FILE_DATA_PATH "SF_LightningBolt.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningBoltPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningBoltPUTwo.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHandPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHandPUTwo.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_LightningBoltOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_SINGLE_STRIKE] = PSYS_FILE_DATA_PATH "SF_LightningSingleStrike.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STRIKE] = PSYS_FILE_DATA_PATH "SF_LightningStrike.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING] = PSYS_FILE_DATA_PATH "SF_LightningStormPush.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_PHYSICAL] = PSYS_FILE_DATA_PATH "SF_CreatureSpellGeneric.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItch.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_IN_HAND] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItchInHand.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItchOnHolder.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsSilver.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_BRONZE_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsBronze.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_ACTIVE] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightActiveGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_ACTIVE] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightActiveSilver.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE] = PSYS_FILE_DATA_PATH "SF_CreatureSpellFreeze.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_CreatureSpellFreezeOnHolder.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION] = PSYS_FILE_DATA_PATH "SF_CreatureSpellCompassion.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION_ON_HOLDER] =
		PSYS_FILE_DATA_PATH "SF_CreatureSpellCompassionOnHolder.txt";
	FileNames[PARTICLE_TYPE_SEE_THIS_BEAM] = PSYS_FILE_DATA_PATH "SF_SeeThisBeam.txt";
	FileNames[PARTICLE_TYPE_TICKER_TAPE] = PSYS_FILE_DATA_PATH "SF_TickerTape.txt";
	initialised = true;
}

void PSysGlobal::RotatePlayerColours()
{
	unsigned long first = GPlayer::PlayerColours[0];
	for (uint32_t i = 0; i < _PLAYER_NAME_COUNT - 1; i++)
	{
		GPlayer::PlayerColours[i] = GPlayer::PlayerColours[i + 1];
	}
	GPlayer::PlayerColours[_PLAYER_NAME_COUNT - 1] = first;
}

// BW1W120 0068f8b0 BW1M119 inlined
static bool32_t IsPickupWood(PSysGlobal::PICKUP_TYPE type)
{
	// BW1W120 00936c50 BW1M119 0164f060
	static const bool32_t isWood[] = {false, false, true, false};
	return isWood[type];
}

// BW1W120 inlined BW1M119 inlined
static IMMERSION_EFFECT_TYPE PickupImmersion(bool32_t wood)
{
	return wood ? IMMERSION_EFFECT_TYPE_SPRINKLE_WOOD : IMMERSION_EFFECT_TYPE_SPRINKLE_FOOD;
}

// BW1W120 inlined BW1M119 inlined
static uint32_t PickupSample(bool32_t wood)
{
	return wood ? LH_SAMPLE_G_PICKUPWOOD : LH_SAMPLE_G_PICKUPFOOD;
}

// BW1W120 0068e8f0 BW1M119 014191c0
void __stdcall GJLightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius)
{
	PSysGlobal::AddLightningStrike(pos, radius);
}

PSysInterface* PSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                     const LHPoint& velocity, float strength, NET_GAME_TYPE game_type)
{
	return GJPSysInterface::Create(spell, particle_type, position, velocity, strength, game_type);
}

GJPSysInterface* GJPSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                         const LHPoint& velocity, float strength,
                                         PSysInterface::NET_GAME_TYPE game_type)
{
	if (particle_type == PARTICLE_TYPE_NONE)
	{
		return NULL;
	}
	InitFileNames();
	if (FileData[particle_type] == NULL || ReloadFileData)
	{
		LoadFileData(particle_type);
	}
	if (FileData[particle_type] == NULL)
	{
		return NULL;
	}

	GJPSysInterface* particles = NEW(372) GJPSysInterface(*FileData[particle_type], spell);
	if (particles != NULL)
	{
		particles->SetOrigin(position);
		particles->manager->UseGameRand = game_type == PSysInterface::NET_GAME_TYPE_GAME;
		if (spell != NULL)
		{
			particles->SetPlayer(spell->GetPlayer());
		}
		particles->manager->Magnitude = strength;
		particles->manager->SetInitialVelocity(velocity);
		particles->manager->Start();
	}
	return particles;
}

void PSysGlobal::StartCameraShake(LHPoint pos, float radius, float amplitude, float duration)
{
	LH3DCameraChecker::Create(radius, pos, amplitude, FloatToInt(duration * 1000.0f), false);
}

void PSysGlobal::StartAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		GGame::g_game->KickOffFallingSpellVideo();
		GGame::g_game->script->SetupScreenFadeBackToNormal(0);
	}
	else if (sequence == SCRIPT_AVI_SEQUENCE_INTRO)
	{
		GGame::g_game->PlayIntro(PSYS_INTRO_VIDEO_PATH, NULL);
		if (GGame::g_game->VideoPlayer != NULL)
		{
			GGame::g_game->VideoFadeStartFrame = GGame::g_game->VideoPlayer->FrameRate * INTRO_FADE_START_SECONDS;
			GGame::g_game->VideoFadeEndFrame = GGame::g_game->VideoPlayer->FrameRate * INTRO_FADE_END_SECONDS;
			GGame::g_game->IntroStartedByScript = true;
			GGame::g_game->script->SetupScreenFadeBackToNormal(0);
		}
	}
}

PSysFileData* GJPSysInterface::GetOrCreatePSysFileData(PARTICLE_TYPE type)
{
	InitFileNames();
	if (FileData[type] == NULL || ReloadFileData)
	{
		LoadFileData(type);
	}
	return FileData[type];
}

void GJPSysInterface::LoadFileData(PARTICLE_TYPE type)
{
	if (type == PARTICLE_TYPE_NONE)
	{
		return;
	}
	InitFileNames();
	const char* fileName = FileNames[type];
	if (strlen(fileName) == 0)
	{
		return;
	}
	if (FileData[type] == NULL || ReloadFileData)
	{
		if (type != PARTICLE_TYPE_MAGICBALL && fileName != NULL)
		{
			FileData[type] = NEW(335) PSysFileData();
			FileData[type]->LoadFromFile(type, FileNames[type]);
		}
	}
	if (FileData[type] != NULL)
	{
		FileData[type]->PreLoadData();
	}
}

void PSysGlobal::StopAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		GGame::g_game->EndFallingSpellVideo();
	}
}

void PSysGlobal::FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale, GInterfaceStatus* status)
{
	UR_GesturingRecognised::FakeGestureOnLandscape(gesture, pos, scale, status);
}

LH3DTexture* PSysGlobal::CreateSharedTexture(const char* path)
{
	return GJUtils::CreateSharedTexture(path);
}

void PSysGlobal::LoadNextFileData()
{
	// BW1W120 00d4ebf0 BW1M119 016d4dac
	static long preloadIndex = 0;
	if (preloadIndex != ARRAY_SIZE(PreloadTypes) && GGame::g_game->GetGameTurn() % PSYS_PRELOAD_INTERVAL == 0)
	{
		GJPSysInterface::LoadFileData(PreloadTypes[preloadIndex]);
		preloadIndex++;
	}
}

void PSysGlobal::GameLoopStart()
{
	if (RunGameLoop)
	{
		LoadNextFileData();
		UR_Lightning_CollectionData::ValidateRefs();
	}
}

void PSysGlobal::GameLoopEnd()
{
	if (RunGameLoop)
	{
		LandscapeVortex::ProcessAll();
		GJAnimVolFX::ProcessAll();
		PSysUtilityPSys::Instance->GameLoop();
		PSysSoundsInterface::Process();
		PSysLightMaps::ProcessLightMaps();
	}
}

void PSysGlobal::DrawLoop()
{
	if (DebugDrawFireEffects)
	{
		FireEffect::DebugDraw();
	}
	PSysEditorInterface::Draw3D();
	if (RunDrawLoop)
	{
		GJAnimVolFX::DrawAll();
		UR_VolFXOnObject::DrawVolFXs();
		PSysUtilityPSys::Instance->DrawLoop();
		UR_GesturingRecognised::AtomData::DrawLightSheets();
		UR_LightSheetOnObject::DrawLightSheets();
		DisplayGestures::AddDrawingAll();
		UpdateTimer();
		DrawOffsetDecay::ProcessList();
		Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
		if (creature != NULL)
		{
			creature->ReceiveSpell->DrawTargetGraphic();
		}
	}
}

void PSysGlobal::ResetTimer()
{
	PhaseFraction = 0.0f;
	TimerCount = 0;
}

// BW1W120 0068f6e0 BW1M119 inlined
static int GetTimerElapsed()
{
	return GGame::g_game->Paused ? 0 : LH3DTech::g_game_time_inc;
}

void PSysGlobal::UpdateTimer()
{
	PhaseFraction += GetTimerElapsed() * 0.001f / PhaseCycleSeconds;
	while (PhaseFraction > 1.0f)
	{
		PhaseFraction -= 1.0f;
		TimerCount++;
	}
}

void PSysGlobal::InitializeOneTimeOnly()
{
	if (!Noise::Initialised)
	{
		Noise::ValueTabInit();
	}
	GJPSysInterface::InitFileNames();
	LH3DStorm::g_forkcallback = GJLightningForkCallback;
	if (PSysUtilityPSys::Instance == NULL)
	{
		PSysUtilityPSys::Create();
	}
	PSysUtilityPSys::Instance->InitialiseOneTimeOnly();
}

void PSysGlobal::CloseOneTimeOnly()
{
	ResetUtilityPSys();
	PSysUtilityPSys::Instance->CloseOneTimeOnly();
	if (PSysUtilityPSys::Instance != NULL)
	{
		delete PSysUtilityPSys::Instance;
		PSysUtilityPSys::Instance = NULL;
	}
}

void PSysGlobal::OnClearMap()
{
	UR_BeliefSprite::OnClearMap();
	UR_ExplodeObject2::OnClearMap();
	UR_ExplodeObject::OnClearMap();
	UR_GesturingRecognised::OnClearMap();
	UR_ObjectArcer::OnClearMap();
	UR_LightningStrike::OnClearMap();
	DisplayGestures::OnClearMap();
	ResetUtilityPSys();
	PSysManager::OnClearMap();
	AtomCollection::OnClearMap();
	AtomCore::OnClearMap();
	DrawOffsetDecay::OnClearMap();
	PSysSoundsInterface::OnClearMap();
	GJAnimVolFX::Reset();
	SpriteBank::Reset();
	ResetTimer();
}

void PSysGlobal::ResetUtilityPSys()
{
	PSysUtilityPSys::Instance->Reset();
}

void PSysGlobal::StartMultiPickup(GInterfaceStatus* status, const MapCoords& pos, PICKUP_TYPE type)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	bool32_t wood = IsPickupWood(type);
	status->GetInterface()->StartImmersion(PickupImmersion(wood), IMM_EFFECT_DONT_CHANGE);
	PSysUtilityPSys::Instance->CreatePickupPSys(type);
}

void PSysGlobal::SetMultiPickUpFraction(GInterfaceStatus* status, PICKUP_TYPE type, float fraction)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	bool32_t             wood = IsPickupWood(type);
	LHPoint              pos = status->GetHandPos();
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.SampleNumber = PickupSample(wood);
	options.AttachedObject = NULL;
	options.Positional = true;
	options.XPos = pos.X();
	options.YPos = pos.Y();
	options.ZPos = pos.Z();
	options.Follow = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	GGlobal::Global.audio->SampleSetPitch(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME), 0,
	                                      PickupSample(wood), (unsigned long)(fraction * 180.0f + 60.0f));
}

long PSysGlobal::GetTimerCount()
{
	return TimerCount;
}

float MagicSysPhase::GetPhase()
{
	return PhaseFraction;
}

float MagicSysPhase::GetTimeSincePhaseAt(float phase)
{
	float elapsed = PhaseFraction <= phase ? PhaseFraction + 1.0f : PhaseFraction;
	return (elapsed - phase) * PhaseCycleSeconds;
}

void PSysGlobal::StopMultiPickup(GInterfaceStatus* status)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	status->GetInterface()->StopImmersion(PickupImmersion(false));
	status->GetInterface()->StopImmersion(PickupImmersion(true));
	PSysUtilityPSys::Instance->ResetPickupPSys();
	GGlobal::Global.audio->StopPlayingSoundEffect(PickupSample(false), 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	GGlobal::Global.audio->StopPlayingSoundEffect(PickupSample(true), 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

void PSysGlobal::StartMultiPutdown(GInterfaceStatus* status, RESOURCE_TYPE type, bool poisoned, float scale)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	PSysUtilityPSys::Instance->CreatePutdownPSys(type, poisoned, scale);
}

void PSysGlobal::AddManaPathSprite(const MapCoords& start, const MapCoords& end, LH3DColor color, float alpha)
{
	// BW1W120 00d4ec24 BW1M119 016d4da4
	static float elapsed = 0.0f;
	// BW1W120 00c02a0c BW1M119 016d4d9c
	static float interval = 10.0f;
	elapsed += (long)LH3DTech::g_game_time_inc * alpha;
	if (elapsed > interval)
	{
		elapsed = 0.0f;
		uint8_t        scale = (uint8_t)(alpha * 255.0f);
		unsigned long  colour = color.GetColor();
		PSysInterface* psys = PSysUtilityPSys::Instance->GetOrCreateSpellPointPSys();
		if (psys != NULL)
		{
			psys->AddTarget(NEW(868) SpellPointInf(
				start.GetLHPoint(), 1.0f, end.GetLHPoint(),
				RGBA_MAKE(RGBA_GETRED(colour) * scale / 256, RGBA_GETGREEN(colour) * scale / 256,
			              RGBA_GETBLUE(colour) * scale / 256, RGBA_GETALPHA(colour) * scale / 256)));
		}
	}
}
