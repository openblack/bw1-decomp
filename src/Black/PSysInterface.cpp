#include <string>   /* For std::string */
#include <string.h> /* For strlen */

#include "GameTimeConstants.h"
#include "PSysInterface.h"

#include "Audio.h"                /* For GAudio */
#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For Creature */
#include "CreatureReceiveSpell.h" /* For CreatureReceiveSpell */
#include "FireEffect.h"           /* For FireEffect */
#include "Game.h"                 /* For GGame */
#include "GJAnimVolFX.h"          /* For GJAnimVolFX */
#include "Global.h"               /* For GGlobal */
#include "Interface.h"            /* For GInterface */
#include "InterfaceStatus.h"      /* For GInterfaceStatus */
#include "JPSysInterface.h"       /* For GJPSysInterface */
#include "MagicSysPhase.h"        /* For MagicSysPhase */
#include "MagicVortex.h"          /* For LandscapeVortex */
#include "PSysEditor.h"           /* For PSysEditorInterface */
#include "PSysFileData.h"         /* For PSysFileData */
#include "PSysGesture.h"          /* For DisplayGestures */
#include "PSysGlobal.h"           /* For PSysGlobal */
#include "PSysLightMaps.h"        /* For PSysLightMaps */
#include "PSysModifiers.h"        /* For DrawOffsetDecay */
#include "PSysProperties.h"       /* For UR_Lightning_CollectionData */
#include "PSysRules.h"            /* For UR_GesturingRecognised, UR_LightSheetOnObject, UR_VolFXOnObject */
#include "PSysSound.h"            /* For PSysSoundsInterface */
#include "PSysUtilityPSys.h"      /* For PSysUtilityPSys */

// BW1W120 0068e8f0 BW1M119 014191c0
void __stdcall GJLightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius);

uint32_t PSysInterface::PSysCheckSum;

// BW1W120 00d4ebc0 BW1M119 01b42938
static GJArray<PSysFileData*> FileData;
// BW1W120 00d4ebb0 BW1M119 01b42924
static GJArray<const char*> FileNames;
// BW1W120 00d4ebec BW1M119 01b4291c
static bool32_t ReloadFileData = false;
// BW1W120 00d4ebf8 BW1M119 01b42914
static float PhaseFraction = 0.0f;
// BW1W120 00d4ebfc BW1M119 01b42910
static long TimerCount = 0;
// BW1W120 00d4ebf4 BW1M119 01b42918
static bool32_t DebugDrawFireEffects = false;

static IMMERSION_EFFECT_TYPE PickupImmersion(bool32_t wood)
{
	return wood ? IMMERSION_EFFECT_TYPE_SPRINKLE_WOOD : IMMERSION_EFFECT_TYPE_SPRINKLE_FOOD;
}

static uint32_t PickupSample(bool32_t wood)
{
	return wood ? LH_SAMPLE_G_PICKUPWOOD : LH_SAMPLE_G_PICKUPFOOD;
}

void __stdcall GJLightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius)
{
	PSysGlobal::AddLightningStrike(pos, radius);
}

PSysInterface* PSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                     const LHPoint& velocity, float strength, NET_GAME_TYPE game_type)
{
	return GJPSysInterface::Create(spell, particle_type, position, velocity, strength, game_type);
}

PSysFileData* GJPSysInterface::GetOrCreatePSysFileData(PARTICLE_TYPE type)
{
	InitFileNames();
	if (FileData[type] == NULL || ReloadFileData)
		LoadFileData(type);
	return FileData[type];
}

void GJPSysInterface::LoadFileData(PARTICLE_TYPE type)
{
	if (type == PARTICLE_TYPE_NONE)
		return;
	InitFileNames();
	const char* fileName = FileNames[type];
	if (strlen(fileName) == 0)
		return;
	if (FileData[type] == NULL || ReloadFileData)
	{
		if (type != PARTICLE_TYPE_MAGICBALL && fileName != NULL)
		{
			FileData[type] = NEW(335) PSysFileData();
			FileData[type]->LoadFromFile(type, FileNames[type]);
		}
	}
	if (FileData[type] != NULL)
		FileData[type]->PreLoadData();
}

void PSysGlobal::StopAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		GGame::g_game->EndFallingSpellVideo();
	}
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
		FireEffect::DebugDraw();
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
			creature->ReceiveSpell->DrawTargetGraphic();
	}
}

void PSysGlobal::ResetTimer()
{
	PhaseFraction = 0.0f;
	TimerCount = 0;
}

float MagicSysPhase::GetPhase()
{
	return PhaseFraction;
}

float MagicSysPhase::GetTimeSincePhaseAt(float phase)
{
	float elapsed = PhaseFraction <= phase ? PhaseFraction + 1.0f : PhaseFraction;
	return (elapsed - phase) * MAGIC_SYS_PHASE_CYCLE_SECONDS;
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
