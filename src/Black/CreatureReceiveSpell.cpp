#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "CreatureReceiveSpell.h"
#include "CreatureReceiveSpellEntry.h"

#include "ColourConstants.h" /* For White */
#include "HalfLifeConstants.h"

#include <chlasm/SoundAction.h>                    /* For enum LHSoundAction */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_game_time_inc */

#include "Audio.h"
#include "Bookmark.h"
#include "Creature.h"
#include "Alignment.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreaturePhysical.h"
#include "Game.h"
#include "GameInfo.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "MagicCreatureSpellInfo.h"
#include "ParticleContainer.h"
#include "PSysInterface.h"
#include "SpellCreature.h"

static const float CheatDominantDesireSeconds = 20000.0f;
static const float InvisibleFizzMin = 0.0f;
static const float InvisibleFizzMax = 0.75f;

#include "CreatureAttitudeConstants.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 2)
#endif

CreatureReceiveSpellEntry CreatureReceiveSpellEntry::Table[CREATURE_RECEIVE_SPELL_SLOTS] = {
	{
		CREATURE_SPELL_SUBTYPE_STATE,
		&Creature::ReceiveSpellStartFreeze,
		&Creature::ReceiveSpellTransitionFreeze,
		&Creature::ReceiveSpellInitialiseFinishFreeze,
		&Creature::ReceiveSpellFinishFreeze,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_FREEZE,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_SIZE,
		&Creature::ReceiveSpellStartSmall,
		&Creature::ReceiveSpellTransitionSmall,
		&Creature::ReceiveSpellInitialiseFinishSmall,
		&Creature::ReceiveSpellFinishSmall,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_SMALL,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_SIZE,
		&Creature::ReceiveSpellStartBig,
		&Creature::ReceiveSpellTransitionBig,
		&Creature::ReceiveSpellInitialiseFinishBig,
		&Creature::ReceiveSpellFinishBig,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_BIG,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_STRENGTH,
		&Creature::ReceiveSpellStartWeak,
		&Creature::ReceiveSpellTransitionWeak,
		&Creature::ReceiveSpellInitialiseFinishWeak,
		&Creature::ReceiveSpellFinishWeak,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_WEAK,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_STRENGTH,
		&Creature::ReceiveSpellStartStrong,
		&Creature::ReceiveSpellTransitionStrong,
		&Creature::ReceiveSpellInitialiseFinishStrong,
		&Creature::ReceiveSpellFinishStrong,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_STRONG,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_CONDITION,
		&Creature::ReceiveSpellStartFat,
		&Creature::ReceiveSpellTransitionFat,
		&Creature::ReceiveSpellInitialiseFinishFat,
		&Creature::ReceiveSpellFinishFat,
		NULL,
		0,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_CONDITION,
		&Creature::ReceiveSpellStartThin,
		&Creature::ReceiveSpellTransitionThin,
		&Creature::ReceiveSpellInitialiseFinishThin,
		&Creature::ReceiveSpellFinishThin,
		NULL,
		0,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_STATE,
		&Creature::ReceiveSpellStartInvisible,
		&Creature::ReceiveSpellTransitionInvisible,
		&Creature::ReceiveSpellInitialiseFinishInvisible,
		&Creature::ReceiveSpellFinishInvisible,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_INVISIBLE,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_MOOD,
		&Creature::ReceiveSpellStartNice,
		&Creature::ReceiveSpellTransitionNice,
		NULL,
		&Creature::ReceiveSpellFinishNice,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_COMPASSION,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_MOOD,
		&Creature::ReceiveSpellStartNasty,
		&Creature::ReceiveSpellTransitionNasty,
		NULL,
		&Creature::ReceiveSpellFinishNasty,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_ANGRY,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_CONDITION,
		&Creature::ReceiveSpellStartHungry,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishHungry,
		NULL,
		0,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_CONDITION,
		&Creature::ReceiveSpellStartFrightened,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishFrightened,
		NULL,
		0,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_CONDITION,
		&Creature::ReceiveSpellStartTired,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishTired,
		NULL,
		0,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_CONDITION,
		&Creature::ReceiveSpellStartIll,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishIll,
		NULL,
		0,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_CONDITION,
		&Creature::ReceiveSpellStartThirsty,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishThirsty,
		NULL,
		0,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_MOOD,
		&Creature::ReceiveSpellStartItchy,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishItchy,
		&Creature::ReceiveSpellPerformItchy,
		SOUND_SPELL_CREATURE_SPELL_ITCHY,
	}, //
#ifdef VERSION_BW1WCI
	{
		CREATURE_SPELL_SUBTYPE_MOOD,
		&Creature::ReceiveSpellStartAntiSpell,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishAntiSpell,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_STRONG,
	}, //
	{
		CREATURE_SPELL_SUBTYPE_MOOD,
		&Creature::ReceiveSpellStartFast,
		NULL,
		NULL,
		&Creature::ReceiveSpellFinishFast,
		NULL,
		SOUND_SPELL_CREATURE_SPELL_SMALL,
	}, //
#endif
};

CreatureReceiveSpell_QueueData::CreatureReceiveSpell_QueueData()
{
	SpellType = CREATURE_RECEIVE_SPELL_FREEZE;
	Intensity = 0;
	Caster = NULL;
}

// BW1W120 004f4780
static LHPoint GetCreatureTargetFromObject(Object* object);
// BW1W120 004f4860
static LHPoint GetCreatureTargetFromPos(const MapCoords& pos);

CreatureReceiveSpell* CreatureReceiveSpell::Create(Creature* creature)
{
	return NEW(81) CreatureReceiveSpell(creature);
}

void Creature::LastCreatureTargetPosSet(Object* object)
{
	LastCreatureTargetPosClear();
	LastCreatureTargetVisual = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
		MapCoords(object->Pos), SPOT_VISUAL_CREATURE_TARGET, 1.0f, 20, this);
	LastCreatureTargetObject = object;
	LastCreatureTargetPos = GetCreatureTargetFromObject(object);
	LastCreatureTargetActive = true;
}

static LHPoint GetCreatureTargetFromObject(Object* object)
{
	LHPoint raised = object->Pos.GetLHPoint() + LHPoint(0.0f, 2.0f, 0.0f);
	raised.y += object->GetHeight();
	return raised;
}

void Creature::LastCreatureTargetPosSet(const MapCoords& coords)
{
	LastCreatureTargetPosClear();
	LastCreatureTargetVisual = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
		MapCoords(coords), SPOT_VISUAL_CREATURE_TARGET, 1.0f, 20, this);
	LastCreatureTargetPos = GetCreatureTargetFromPos(coords);
	LastCreatureTargetActive = true;
}

static LHPoint GetCreatureTargetFromPos(const MapCoords& pos)
{
	return pos.GetLHPoint() + LHPoint(0.0f, 2.0f, 0.0f);
}

void Creature::LastCreatureTargetPosClear()
{
	if (LastCreatureTargetVisual != NULL)
		LastCreatureTargetVisual->CloseDown();
	LastCreatureTargetObject = NULL;
	LastCreatureTargetActive = false;
}

void Creature::ProcessSpellsReceived()
{
	Creature* creature = this;
	uint32_t  ticks;
	if (LastCreatureTargetVisual != NULL && LastCreatureTargetVisual->IsAvailable() != true)
		LastCreatureTargetVisual = NULL;
	if (LastCreatureTargetObject != NULL && LastCreatureTargetObject->IsAvailable() != true)
	{
		LastCreatureTargetObject = NULL;
		LastCreatureTargetActive = false;
	}
	ReceiveSpell->Process();
	for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
	{
		CreatureReceiveSpell_TPerSpellData& data = ReceiveSpell->data[i];
		CreatureReceiveSpellEntry&          entry = CreatureReceiveSpellEntry::GetInfo()[i];
		if (data.State == CREATURE_RECEIVE_SPELL_STATE_INACTIVE)
			continue;
		if (data.StartTime == 0)
		{
			switch (data.State)
			{
			case CREATURE_RECEIVE_SPELL_STATE_PENDING:
				data.State = CREATURE_RECEIVE_SPELL_STATE_STARTING;
				(creature->*entry.Start)();
				if (entry.Sound != 0)
				{
					long sound[SOUND_KEY_LENGTH];
					sound[4] = entry.Sound;
					sound[0] = 0;
					sound[1] = 0;
					sound[2] = 0;
					sound[3] = 0;
					GGlobal::Global.audio->SamplePlayAnimEffect(
						this, 0.0f, sound, 0, GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), true, 0.0f,
						0.0f);
				}
				ticks = GGameInfo::Info.NumGameTicksPerSecond();
				data.StartTime = (int)(ticks * data.GetInfo()->FadeInTime);
				SendCandidateHelpScript(CREATURE_HELP_TYPE_RECEIVED_SPELL, i, NULL, NULL, 0);
				break;
			case CREATURE_RECEIVE_SPELL_STATE_STARTING:
				data.State = CREATURE_RECEIVE_SPELL_STATE_ACTIVE;
				data.StartTime = data.Duration;
				break;
			case CREATURE_RECEIVE_SPELL_STATE_ACTIVE:
				if (SpellReversion == 0)
				{
					data.State = CREATURE_RECEIVE_SPELL_STATE_INACTIVE;
					if (data.Caster != NULL)
					{
						data.Caster->CloseDown();
						data.Caster = NULL;
					}
				}
				else
				{
					if (entry.InitialiseFinish != NULL)
						(creature->*entry.InitialiseFinish)();
					data.State = CREATURE_RECEIVE_SPELL_STATE_FINISHING;
					ticks = GGameInfo::Info.NumGameTicksPerSecond();
					data.StartTime = (int)(ticks * data.GetInfo()->FadeOutTime);
				}
				break;
			case CREATURE_RECEIVE_SPELL_STATE_FINISHING:
				(creature->*entry.Finish)();
				data.State = CREATURE_RECEIVE_SPELL_STATE_INACTIVE;
				SendCandidateHelpScript(CREATURE_HELP_TYPE_FINISHED_RECEIVING_SPELL, i, NULL, NULL, 0);
				if (data.Caster != NULL)
				{
					data.Caster->CloseDown();
					data.Caster = NULL;
				}
				ReceiveSpell->TryQueuedSpells();
				break;
			}
		}
		else
		{
			data.StartTime--;
			if ((data.State == CREATURE_RECEIVE_SPELL_STATE_STARTING ||
			     data.State == CREATURE_RECEIVE_SPELL_STATE_FINISHING) &&
			    entry.Transition != NULL)
				(creature->*entry.Transition)();
			if (entry.Perform != NULL)
				(creature->*entry.Perform)();
		}
	}
}

void CreatureReceiveSpell::FinishSubTypeEarly(CREATURE_SPELL_SUBTYPE subtype)
{
	for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
	{
		if (CreatureReceiveSpellEntry::GetInfo()[i].SubType == subtype)
			FinishSpellEarly(i);
	}
}

void CreatureReceiveSpell::FinishSpellEarly(int index)
{
	CreatureReceiveSpell_TPerSpellData* spell = &data[index];
	spell->Duration = 0;
	if (spell->State == CREATURE_RECEIVE_SPELL_STATE_ACTIVE)
		spell->StartTime = 0;
}

bool32_t CreatureReceiveSpell::TryFinishAllSpells()
{
	for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
		FinishSpellEarly(i);
	return !IsAnySpellActive();
}

void CreatureReceiveSpell::CtrGestureStart(const LHPoint& pos, float height)
{
	if (GestureEffect != NULL)
	{
		delete GestureEffect;
		GestureEffect = NULL;
	}
	GestureEffect = PSysInterface::Create(NULL, PARTICLE_TYPE_CREATURE_GESTURE, pos, LHPoint(0.0f, 0.0f, 0.0f), height,
	                                      PSysInterface::NET_GAME_TYPE_LOCAL);
	if (GestureEffect != NULL)
		GestureEffect->SetPlayer(creature->GetPlayer());
	GestureInfo.Active = false;
}

void CreatureReceiveSpell::CtrGestureCloseDown()
{
	GestureInfo.Active = false;
	if (GestureEffect != NULL)
		GestureEffect->CloseDown();
}

void CreatureReceiveSpell::Draw()
{
	if (GestureEffect != NULL)
	{
		GestureEffect->SetMagnitude(creature->physical->Size);
		if (GestureEffect->Process(GestureInfo, LH3DTech::g_game_time_inc) == 5)
		{
			delete GestureEffect;
			GestureEffect = NULL;
		}
		else
			GestureEffect->Draw(1.0f, true);
	}
}

void CreatureReceiveSpell::DrawTargetGraphic()
{
	if (creature->LastCreatureTargetActive && creature->bookmark_graphic != NULL)
	{
		if (creature->LastCreatureTargetObject != NULL)
			creature->bookmark_graphic->SetPosition(GetCreatureTargetFromObject(creature->LastCreatureTargetObject));
		else
			creature->bookmark_graphic->SetPosition(creature->LastCreatureTargetPos);
		creature->bookmark_graphic->AddDrawing();
	}
}

void CreatureReceiveSpell::Process()
{
	for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
	{
		CreatureReceiveSpell_TPerSpellData& spell = data[i];
		if (spell.Caster != NULL && spell.Caster->IsAvailable() != true)
		{
			spell.Caster = NULL;
			FinishSpellEarly(i);
		}
	}
	for (int j = 0; j < queueData.GetSize(); j++)
	{
		CreatureReceiveSpell_QueueData& queued = queueData[j];
		if (queued.Caster != NULL && queued.Caster->IsAvailable() != true)
			queued.Caster = NULL;
	}
}

bool CreatureReceiveSpell::IsAnySpellActive()
{
	for (uint32_t i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
	{
		if (data[i].State != CREATURE_RECEIVE_SPELL_STATE_INACTIVE)
			return true;
	}
	return false;
}

#ifdef VERSION_BW1WCI
void Creature::TryReceiveSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity)
{
	if (!AntiSpellActive)
	{
		CREATURE_SPELL_SUBTYPE subtype = CreatureReceiveSpellEntry::GetInfo()[type].SubType;
		if (ReceiveSpell->IsCreatureSpellActive(type))
			ReceiveSpell->AddDurationToSpell(type, caster, intensity);
		else if (ReceiveSpell->IsCreatureSubTypeSpellActive(subtype))
		{
			ReceiveSpell->FinishSubTypeEarly(subtype);
			ReceiveSpell->QueueReceiveSpell(type, caster, intensity);
		}
		else
			ReceiveSpell->ActualReceiveSpell(type, caster, intensity);
	}
	else
		GetCreature3D()->AddAntiVisualShield(true);
}
#else
void Creature::TryReceiveSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity)
{
	CREATURE_SPELL_SUBTYPE subtype = CreatureReceiveSpellEntry::GetInfo()[type].SubType;
	if (ReceiveSpell->IsCreatureSpellActive(type))
		ReceiveSpell->AddDurationToSpell(type, caster, intensity);
	else if (ReceiveSpell->IsCreatureSubTypeSpellActive(subtype))
	{
		ReceiveSpell->FinishSubTypeEarly(subtype);
		ReceiveSpell->QueueReceiveSpell(type, caster, intensity);
	}
	else
		ReceiveSpell->ActualReceiveSpell(type, caster, intensity);
}
#endif

void CreatureReceiveSpell::TryQueuedSpells()
{
	for (int i = 0; i < queueData.GetSize(); i++)
	{
		CreatureReceiveSpell_QueueData& queued = queueData[i];
		CREATURE_SPELL_SUBTYPE          subtype = CreatureReceiveSpellEntry::GetInfo()[queued.SpellType].SubType;
		if (!IsCreatureSubTypeSpellActive(subtype))
		{
			ActualReceiveSpell(queued.SpellType, queued.Caster, queued.Intensity);
			queueData.RemoveAt(i);
			i--;
		}
	}
}

void CreatureReceiveSpell::AddDurationToSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity)
{
	CreatureReceiveSpell_TPerSpellData* spell = &data[type];
	SpellCreature*                      oldCaster;
	if (spell->State == CREATURE_RECEIVE_SPELL_STATE_PENDING || spell->State == CREATURE_RECEIVE_SPELL_STATE_STARTING)
	{
		oldCaster = spell->Caster;
		if (intensity >= 0.0f && spell->Duration >= 0)
			spell->Duration += (int)(GGameInfo::Info.NumGameTicksPerSecond() * intensity);
		else
			spell->Duration = -1;
		spell->Caster = caster;
		if (oldCaster != NULL)
			oldCaster->CloseDown();
	}
	else if (spell->State == CREATURE_RECEIVE_SPELL_STATE_ACTIVE)
	{
		oldCaster = spell->Caster;
		if (intensity >= 0.0f && spell->StartTime >= 0)
			spell->StartTime += (int)(GGameInfo::Info.NumGameTicksPerSecond() * intensity);
		else
			spell->StartTime = -1;
		spell->Caster = caster;
		if (oldCaster != NULL)
			oldCaster->CloseDown();
	}
	else if (spell->State == CREATURE_RECEIVE_SPELL_STATE_FINISHING)
		QueueReceiveSpell(type, caster, intensity);
}

void CreatureReceiveSpell::ActualReceiveSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity)
{
	CreatureReceiveSpell_TPerSpellData& spell = data[type];
	spell.Duration = (int)(GGameInfo::Info.NumGameTicksPerSecond() * intensity);
	spell.State = CREATURE_RECEIVE_SPELL_STATE_PENDING;
	spell.StartTime = (int)(GGameInfo::Info.NumGameTicksPerSecond() * CREATURE_RECEIVE_SPELL_PENDING_SECONDS);
	spell.Caster = caster;
}

void CreatureReceiveSpell::QueueReceiveSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity)
{
	CreatureReceiveSpell_QueueData queued(type, intensity, caster);
	queueData.PushBack(queued);
}

bool32_t CreatureReceiveSpell::IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_TYPE type)
{
	return data[type].State != CREATURE_RECEIVE_SPELL_STATE_INACTIVE;
}

bool32_t CreatureReceiveSpell::IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE subtype)
{
	for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
	{
		if (data[i].State != CREATURE_RECEIVE_SPELL_STATE_INACTIVE &&
		    CreatureReceiveSpellEntry::GetInfo()[i].SubType == subtype)
			return true;
	}
	return false;
}

bool CreatureReceiveSpell::IsQueueFull()
{
	return queueData.GetSize() > CREATURE_RECEIVE_SPELL_MAX_QUEUED;
}

CreatureReceiveSpell::CreatureReceiveSpell(Creature* creature) : creature(creature)
{
	GestureEffect = NULL;
	for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
		data[i].SpellType = i;
}

CreatureReceiveSpell::~CreatureReceiveSpell()
{
	CtrGestureDelete();
}

void CreatureReceiveSpell::CtrGestureDelete()
{
	if (GestureEffect != NULL)
	{
		delete GestureEffect;
		GestureEffect = NULL;
	}
}

float CreatureReceiveSpell_TPerSpellData::GetTimeRatio()
{
	switch (State)
	{
	case CREATURE_RECEIVE_SPELL_STATE_STARTING: {
		float    elapsed = (float)StartTime;
		uint32_t ticks = GGameInfo::Info.NumGameTicksPerSecond();
		return 1.0f - elapsed / (ticks * GetInfo()->FadeInTime);
	}
	case CREATURE_RECEIVE_SPELL_STATE_ACTIVE:
		return 1.0f;
	case CREATURE_RECEIVE_SPELL_STATE_FINISHING: {
		float    elapsed = (float)StartTime;
		uint32_t ticks = GGameInfo::Info.NumGameTicksPerSecond();
		return elapsed / (ticks * GetInfo()->FadeOutTime);
	}
	case CREATURE_RECEIVE_SPELL_STATE_INACTIVE:
		return 0.0f;
	case CREATURE_RECEIVE_SPELL_STATE_PENDING:
		return 0.0f;
	}
	return 0.0f;
}

const GMagicCreatureSpellInfo* CreatureReceiveSpell_TPerSpellData::GetInfo()
{
	return GMagicCreatureSpellInfo::GetCreatureReceiveSpellInfo((CREATURE_RECEIVE_SPELL_TYPE)SpellType);
}

void Creature::ReceiveSpellStartFreeze()
{
	FinishActionUnsuccessfully("frozen by spell", true, true);
	mind->debug.IsProcessing = false;
	GetCreature3D()->StopMoving();
	FrozAmount = 0.0f;
}

void Creature::ReceiveSpellTransitionFreeze()
{
	float    ratio = ReceiveSpell->data[CREATURE_RECEIVE_SPELL_FREEZE].GetTimeRatio();
	bool32_t inRange = ratio >= 0.0f && ratio <= 1.0f;
	if (!inRange)
	{
		if (ratio < 0.0f)
			ratio = 0.0f;
		else if (ratio > 1.0f)
			ratio = 1.0f;
	}
	if (ratio < 0.0f)
		ratio = 0.0f;
	if (ratio > 1.0f)
		ratio = 1.0f;
	physical->TimeScale = 1.0f - ratio;
	FrozAmount = ratio;
}

void Creature::ReceiveSpellInitialiseFinishFreeze() {}

void Creature::ReceiveSpellFinishFreeze()
{
	mind->debug.IsProcessing = true;
	physical->TimeScale = 1.0f;
	FrozAmount = 0.0f;
}

void Creature::ReceiveSpellStartSmall()
{
	ReceiveSpell->data[CREATURE_RECEIVE_SPELL_SMALL].Intensity = physical->Size;
}

void Creature::ReceiveSpellTransitionSmall()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_SMALL];
	float                               size = min(spell->Intensity, GetSmallSize());
	physical->Size = (size - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
}

void Creature::ReceiveSpellInitialiseFinishSmall() {}

void Creature::ReceiveSpellFinishSmall()
{
	physical->Size = ReceiveSpell->data[CREATURE_RECEIVE_SPELL_SMALL].Intensity;
}

void Creature::ReceiveSpellStartBig()
{
	ReceiveSpell->data[CREATURE_RECEIVE_SPELL_BIG].Intensity = physical->Size;
}

void Creature::ReceiveSpellTransitionBig()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_BIG];
	float                               size = max(spell->Intensity, GetBigSize());
	physical->Size = (size - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
}

void Creature::ReceiveSpellInitialiseFinishBig() {}

void Creature::ReceiveSpellFinishBig()
{
	physical->Size = ReceiveSpell->data[CREATURE_RECEIVE_SPELL_BIG].Intensity;
}

void Creature::ReceiveSpellStartWeak()
{
	ReceiveSpell->data[CREATURE_RECEIVE_SPELL_WEAK].Intensity = physical->GetStrength();
}

void Creature::ReceiveSpellTransitionWeak()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_WEAK];
	float strength = (CREATURE_SPELL_WEAK_STRENGTH - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
	physical->SetStrength(strength);
}

void Creature::ReceiveSpellInitialiseFinishWeak() {}

void Creature::ReceiveSpellFinishWeak()
{
	physical->SetStrength(ReceiveSpell->data[CREATURE_RECEIVE_SPELL_WEAK].Intensity);
}

void Creature::ReceiveSpellStartStrong()
{
	ReceiveSpell->data[CREATURE_RECEIVE_SPELL_STRONG].Intensity = physical->GetStrength();
}

void Creature::ReceiveSpellTransitionStrong()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_STRONG];
	float strength = (CREATURE_SPELL_STRONG_STRENGTH - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
	physical->SetStrength(strength);
}

void Creature::ReceiveSpellInitialiseFinishStrong() {}

void Creature::ReceiveSpellFinishStrong()
{
	physical->SetStrength(ReceiveSpell->data[CREATURE_RECEIVE_SPELL_STRONG].Intensity);
}

void Creature::ReceiveSpellStartFat()
{
	ReceiveSpell->data[CREATURE_RECEIVE_SPELL_FAT].Intensity = physical->GetFatness();
}

void Creature::ReceiveSpellTransitionFat()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_FAT];
	physical->Fatness = (CREATURE_SPELL_FAT_FATNESS - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
}

void Creature::ReceiveSpellInitialiseFinishFat() {}

void Creature::ReceiveSpellFinishFat()
{
	float intensity = ReceiveSpell->data[CREATURE_RECEIVE_SPELL_FAT].Intensity;
	physical->Fatness = intensity;
}

void Creature::ReceiveSpellStartThin()
{
	ReceiveSpell->data[CREATURE_RECEIVE_SPELL_THIN].Intensity = physical->GetFatness();
}

void Creature::ReceiveSpellTransitionThin()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_THIN];
	physical->Fatness = (CREATURE_SPELL_THIN_FATNESS - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
}

void Creature::ReceiveSpellInitialiseFinishThin() {}

void Creature::ReceiveSpellFinishThin()
{
	float intensity = ReceiveSpell->data[CREATURE_RECEIVE_SPELL_THIN].Intensity;
	physical->Fatness = intensity;
}

void Creature::ReceiveSpellStartInvisible()
{
	Invisible = true;
	SetFizz(0.0f, 0.0f, false);
}

void Creature::ReceiveSpellTransitionInvisible()
{
	float    ratio = ReceiveSpell->data[CREATURE_RECEIVE_SPELL_INVISIBLE].GetTimeRatio();
	bool32_t inRange = ratio >= 0.0f && ratio <= 1.0f;
	if (!inRange)
	{
		if (ratio < 0.0f)
			ratio = 0.0f;
		else if (ratio > 1.0f)
			ratio = 1.0f;
	}
	SetFizz(InvisibleFizzMin + (InvisibleFizzMax - InvisibleFizzMin) * ratio, 0.0f, false);
}

void Creature::ReceiveSpellInitialiseFinishInvisible() {}

void Creature::ReceiveSpellFinishInvisible()
{
	Invisible = false;
	SetFizz(0.0f, 0.0f, false);
}

void Creature::ReceiveSpellStartNice()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_COMPASSIONATE];
	mind->desires.SetActivated(CREATURE_DESIRE_COMPASSION, true);
	if (!IsControlledByScript())
		FinishActionUnsuccessfully("nice spell started", true, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_COMPASSION, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_COMPASSION, CheatDominantDesireSeconds, true);
	spell->Intensity = alignment->GetValue();
	GInterfaceStatus* status = GetInterfaceStatusLeashOn();
	if (status != NULL)
		status->LeashStatus->SetType(LEASH_TYPE_GOOD, GetPlayer());
}

void Creature::ReceiveSpellTransitionNice()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_COMPASSIONATE];
	float                               value =
		(CREATURE_SPELL_COMPASSIONATE_ALIGNMENT - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
	alignment->CrudeSet(value);
}

void Creature::ReceiveSpellFinishNice()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_COMPASSIONATE];
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_COMPASSION, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
	mind->ClearCheatDominantDesire();
	alignment->CrudeSet(spell->Intensity);
}

void Creature::ReceiveSpellStartNasty()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_ANGRY];
	mind->desires.SetActivated(CREATURE_DESIRE_ANGER, true);
	if (!IsControlledByScript())
		FinishActionUnsuccessfully("nice spell started", true, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_ANGER, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_ANGER, CheatDominantDesireSeconds, true);
	spell->Intensity = alignment->GetValue();
	GInterfaceStatus* status = GetInterfaceStatusLeashOn();
	if (status != NULL)
		status->LeashStatus->SetType(LEASH_TYPE_EVIL, GetPlayer());
}

void Creature::ReceiveSpellTransitionNasty()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_ANGRY];
	float value = (CREATURE_SPELL_ANGRY_ALIGNMENT - spell->Intensity) * spell->GetTimeRatio() + spell->Intensity;
	alignment->CrudeSet(value);
}

void Creature::ReceiveSpellFinishNasty()
{
	CreatureReceiveSpell_TPerSpellData* spell = &ReceiveSpell->data[CREATURE_RECEIVE_SPELL_ANGRY];
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_ANGER, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
	mind->ClearCheatDominantDesire();
	alignment->CrudeSet(spell->Intensity);
}

void Creature::ReceiveSpellStartHungry()
{
	mind->desires.SetActivated(CREATURE_DESIRE_HUNGER, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_HUNGER, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_HUNGER, CheatDominantDesireSeconds, true);
}

void Creature::ReceiveSpellFinishHungry()
{
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_HUNGER, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
}

void Creature::ReceiveSpellStartFrightened()
{
	mind->desires.SetActivated(CREATURE_DESIRE_FEAR, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_FEAR, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_FEAR, CheatDominantDesireSeconds, true);
}

void Creature::ReceiveSpellFinishFrightened()
{
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_FEAR, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
}

void Creature::ReceiveSpellStartTired()
{
	mind->desires.SetActivated(CREATURE_DESIRE_TIREDNESS, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_TIREDNESS, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_TIREDNESS, CheatDominantDesireSeconds, true);
}

void Creature::ReceiveSpellFinishTired()
{
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_TIREDNESS, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
}

void Creature::ReceiveSpellStartIll()
{
	mind->desires.SetActivated(CREATURE_DESIRE_ILLNESS, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_ILLNESS, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_ILLNESS, CheatDominantDesireSeconds, true);
}

void Creature::ReceiveSpellFinishIll()
{
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_ILLNESS, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
}

void Creature::ReceiveSpellStartThirsty()
{
	mind->desires.SetActivated(CREATURE_DESIRE_FOR_WATER, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_FOR_WATER, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_FOR_WATER, CheatDominantDesireSeconds, true);
}

void Creature::ReceiveSpellFinishThirsty()
{
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_FOR_WATER, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
}

void Creature::ReceiveSpellStartItchy()
{
	if (!IsControlledByScript())
		FinishActionUnsuccessfully("made itchy", true, true);
	mind->desires.SetActivated(CREATURE_DESIRE_TO_SCRATCH, true);
	MakeDesireFullyDominantAndChangeSource(CREATURE_DESIRE_TO_SCRATCH, GetInfo());
	mind->SetCheatDominantDesire(CREATURE_DESIRE_TO_SCRATCH, CheatDominantDesireSeconds, true);
}

void Creature::ReceiveSpellPerformItchy()
{
	GInterfaceStatus* status = GetInterfaceStatusLeashOn();
	if (status != NULL)
		status->LeashStatus->SetOn(this, false);
	mind->SetCheatDominantDesire(CREATURE_DESIRE_TO_SCRATCH, CheatDominantDesireSeconds, true);
}

void Creature::ReceiveSpellFinishItchy()
{
	mind->desires.MakeDesireLeastDominant(CREATURE_DESIRE_TO_SCRATCH, GetInfo(), CREATURE_SPELL_DESIRE_FINISH_DIVISOR);
	mind->ClearCheatDominantDesire();
}

#ifdef VERSION_BW1WCI
void Creature::ReceiveSpellStartAntiSpell()
{
	ReceiveSpell->TryFinishAllSpells();
	AntiSpellActive = true;
	bool32_t anySpell = false;
	for (int i = 0; i < CREATURE_RECEIVE_SPELL_ANTI_SPELL; i++)
	{
		if (ReceiveSpell->data[i].State != CREATURE_RECEIVE_SPELL_STATE_INACTIVE)
			anySpell = true;
	}
	GetCreature3D()->AddAntiVisualShield(anySpell);
}

void Creature::ReceiveSpellFinishAntiSpell()
{
	AntiSpellActive = false;
	GetCreature3D()->StartFadeOutAntiVisualShield();
}

void Creature::ReceiveSpellStartFast()
{
	FastActive = true;
	GetCreature3D()->SetSpeedCopiesActive(FastActive);
	GetCreature3D()->SetSize(physical->Size);
}

void Creature::ReceiveSpellFinishFast()
{
	FastActive = false;
	GetCreature3D()->SetSpeedCopiesActive(FastActive);
}
#endif

#ifdef VERSION_BW1WCI
float CreatureReceiveSpell::GetPhysicalHeightToMentalSave()
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_SIZE))
	{
		if (data[CREATURE_RECEIVE_SPELL_BIG].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_BIG))
			return data[CREATURE_RECEIVE_SPELL_BIG].Intensity;
		if (data[CREATURE_RECEIVE_SPELL_SMALL].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_SMALL))
			return data[CREATURE_RECEIVE_SPELL_SMALL].Intensity;
	}
	return creature->physical->Size;
}

void CreatureReceiveSpell::SetPhysicalHeightMentalLoaded(float height)
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_SIZE))
	{
		if (data[CREATURE_RECEIVE_SPELL_BIG].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_BIG))
		{
			data[CREATURE_RECEIVE_SPELL_BIG].Intensity = height;
			return;
		}
		if (data[CREATURE_RECEIVE_SPELL_SMALL].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_SMALL))
		{
			data[CREATURE_RECEIVE_SPELL_SMALL].Intensity = height;
			return;
		}
	}
	creature->physical->Size = height;
}

float CreatureReceiveSpell::GetPhysicalStrengthToMentalSave()
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_STRENGTH))
	{
		if (data[CREATURE_RECEIVE_SPELL_STRONG].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_STRONG))
			return data[CREATURE_RECEIVE_SPELL_STRONG].Intensity;
		if (data[CREATURE_RECEIVE_SPELL_WEAK].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_WEAK))
			return data[CREATURE_RECEIVE_SPELL_WEAK].Intensity;
	}
	return creature->physical->GetStrength();
}

void CreatureReceiveSpell::SetPhysicalStrengthMentalLoaded(float strength)
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_STRENGTH))
	{
		if (data[CREATURE_RECEIVE_SPELL_STRONG].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_STRONG))
		{
			data[CREATURE_RECEIVE_SPELL_STRONG].Intensity = strength;
			return;
		}
		if (data[CREATURE_RECEIVE_SPELL_WEAK].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
		    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_WEAK))
		{
			data[CREATURE_RECEIVE_SPELL_WEAK].Intensity = strength;
			return;
		}
	}
	creature->physical->SetStrength(strength);
}

float CreatureReceiveSpell::GetAlignmentToMentalSave()
{
	if (data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
	    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_COMPASSIONATE))
		return data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].Intensity;
	if (data[CREATURE_RECEIVE_SPELL_ANGRY].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
	    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_ANGRY))
		return data[CREATURE_RECEIVE_SPELL_ANGRY].Intensity;
	return creature->alignment->Value;
}

void CreatureReceiveSpell::SetAlignmentMentalLoaded(float alignmentValue)
{
	if (data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
	    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_COMPASSIONATE))
	{
		data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].Intensity = alignmentValue;
		return;
	}
	if (data[CREATURE_RECEIVE_SPELL_ANGRY].State != CREATURE_RECEIVE_SPELL_STATE_PENDING &&
	    IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_ANGRY))
	{
		data[CREATURE_RECEIVE_SPELL_ANGRY].Intensity = alignmentValue;
		return;
	}
	creature->alignment->CrudeSet(alignmentValue);
}
#else
float CreatureReceiveSpell::GetPhysicalHeightToMentalSave()
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_SIZE))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_BIG))
			return data[CREATURE_RECEIVE_SPELL_BIG].Intensity;
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_SMALL))
			return data[CREATURE_RECEIVE_SPELL_SMALL].Intensity;
	}
	return creature->physical->Size;
}

void CreatureReceiveSpell::SetPhysicalHeightMentalLoaded(float height)
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_SIZE))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_BIG))
			data[CREATURE_RECEIVE_SPELL_BIG].Intensity = height;
		else if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_SMALL))
			data[CREATURE_RECEIVE_SPELL_SMALL].Intensity = height;
	}
	else
		creature->physical->Size = height;
}

float CreatureReceiveSpell::GetPhysicalStrengthToMentalSave()
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_STRENGTH))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_STRONG))
			return data[CREATURE_RECEIVE_SPELL_STRONG].Intensity;
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_WEAK))
			return data[CREATURE_RECEIVE_SPELL_WEAK].Intensity;
	}
	return creature->physical->GetStrength();
}

void CreatureReceiveSpell::SetPhysicalStrengthMentalLoaded(float strength)
{
	if (IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE_STRENGTH))
	{
		if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_STRONG))
			data[CREATURE_RECEIVE_SPELL_STRONG].Intensity = strength;
		else if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_WEAK))
			data[CREATURE_RECEIVE_SPELL_WEAK].Intensity = strength;
	}
	else
		creature->physical->SetStrength(strength);
}

float CreatureReceiveSpell::GetAlignmentToMentalSave()
{
	if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_COMPASSIONATE))
		return data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].Intensity;
	if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_ANGRY))
		return data[CREATURE_RECEIVE_SPELL_ANGRY].Intensity;
	return creature->alignment->Value;
}

void CreatureReceiveSpell::SetAlignmentMentalLoaded(float alignmentValue)
{
	if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_COMPASSIONATE))
	{
		data[CREATURE_RECEIVE_SPELL_COMPASSIONATE].Intensity = alignmentValue;
		return;
	}
	if (IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_ANGRY))
	{
		data[CREATURE_RECEIVE_SPELL_ANGRY].Intensity = alignmentValue;
		return;
	}
	creature->alignment->CrudeSet(alignmentValue);
}
#endif
