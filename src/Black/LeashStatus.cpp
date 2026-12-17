#include "LeashStatus.h"
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"

#include "ColourConstants.h" /* For White */
#include "GestureConstants.h"

#include <Lionhead/LH3DLib/development/Leash.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#include "Audio.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureAgenda.h"
#include "CreatureMental.h"
#include "CreatureMentalDesire.h"
#include "Game.h"
#include "GameOSFile.h"
#include "GestureSystem.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "ShowNeeds.h"
#include "ShowNeedsVisuals.h"
#include "TownCentre.h"
#include "TownDesireFlags.h"
#include "Utils.h"
#include "WorshipTotem.h"

void GLeashStatus::SetToZero()
{
	Activated = false;
	LeashWorks = true;
	LeashType = LEASH_TYPE_ROPE;
	AppliedForce = 0.0f;
	ObjectAttachedTo = NULL;
	ClearLeashLength();
	InterfaceStatus = NULL;
	TimeAttached = 0;
}

void GLeashStatus::ClearLeashLength()
{
	HalfLeashLength = LeashLength = 0.0f;
}

void GLeashStatus::CalculateLeashLengthFromCreature(Creature* creature)
{
	if (ObjectAttachedTo != NULL)
	{
		UpdateLeashLengthWhenAttachedToObject(creature, ObjectAttachedTo);
	}
	else
	{
		float size = creature->GetCreature3D()->Size1 * LEASH_CREATURE_SIZE_SCALE;
		HalfLeashLength = LeashHalfLengthScale * size + LeashHalfLengthBase;
		LeashLength = LeashLengthScale * size + LeashLengthBase;
	}
}

void GLeashStatus::UpdateLeashLengthWhenAttachedToObject(Creature* creature, GameThingWithPos* object)
{
	if (creature != NULL && object != NULL)
	{
		if (object->IsTree())
		{
			LeashLength = min(LEASH_TREE_MAX_LENGTH, creature->GetHeight() * LEASH_TREE_HEIGHT_SCALE);
			HalfLeashLength = LeashLength * 0.5f;
		}
		else
		{
			LeashLength = GUtils::GetDistanceInMetres(creature->Pos, object->Pos) * LEASH_OBJECT_DISTANCE_SCALE;
			creature->GetCreature3D();
			if (LeashLength < LEASH_OBJECT_MIN_LENGTH)
			{
				LeashLength = LEASH_OBJECT_MIN_LENGTH;
			}
			else if (LeashLength > LEASH_OBJECT_MAX_LENGTH)
			{
				LeashLength = LEASH_OBJECT_MAX_LENGTH;
			}
			HalfLeashLength = LeashLength * 0.5f;
		}
	}
}

void GLeashStatus::SetType(LEASH_TYPE type, GPlayer* player)
{
	LeashType = type;
	DoConsequencesOfTypeChange(type, player);
}

void GLeashStatus::DoConsequencesOfTypeChange(LEASH_TYPE type, GPlayer* player)
{
	if (player != NULL)
	{
		Citadel* citadel = player->GetCitadel();
		if (citadel != NULL)
		{
			CitadelHeart* heart = citadel->GetCitadelHeart();
			if (heart != NULL)
			{
				heart->SetLeash(type);
			}
		}
		Creature* creature = player->GetCreature();
		if (creature != NULL)
		{
			creature->UpdateMoodsFromLeash(type);
		}
		if (player == GGame::g_game->MyPlayer())
		{
			GGame::g_game->gesture_system->Reset();
		}
	}
}

void GLeashStatus::Validate()
{
	if (ObjectAttachedTo != NULL && ObjectAttachedTo->IsAvailable() != true)
	{
		ObjectAttachedTo = NULL;
		InterfaceStatus->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL, IMM_EFFECT_DONT_CHANGE);
	}
}

void GLeashStatus::SetOnObject(Creature* creature, GameThingWithPos* object)
{
	if (object != NULL || ObjectAttachedTo != NULL)
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.Follow = false;
		static bool32_t toggle = true;
		toggle = !toggle;
		options.SampleNumber = LH_SAMPLE_G_LEASHATTACH_01 + toggle;
		if (creature->GetPlayer() == GGame::g_game->MyPlayer() &&
		    GetInterfaceStatus() == GGame::g_game->MyInterfaceStatus())
		{
			options.AttachedObject = NULL;
			options.Positional = false;
		}
		else
		{
			LHPoint pos;
			if (object != NULL)
			{
				pos = object->GetPos().GetLHPoint();
			}
			else
			{
				pos = GetObjectAttachedTo()->GetPos().GetLHPoint();
			}
			options.XPos = pos.x;
			options.YPos = pos.y;
			options.ZPos = pos.z;
			options.AttachedObject = creature->GetPlayer();
			options.Positional = true;
		}
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	ObjectAttachedTo = object;
	TimeAttached = GGame::g_game->GetGameTurn();
	SetOn(creature, true);
	UpdateLeashLengthWhenAttachedToObject(creature, object);
	creature->LearnLessonFromLeashInstruction((Object*)object);

	TownDesireFlags* flags = dynamic_cast<TownDesireFlags*>(object);
	if (flags != NULL)
	{
		creature->mind->TownDesireToHelp = flags->DesireType;
		if (CreatureDesireActionEntry::GetCompassionForTownActionTable()[creature->mind->TownDesireToHelp].Actions[0] !=
		    CREATURE_ERROR)
		{
			creature->mind->CanChooseTownDesireToHelp = false;
		}
		else
		{
			creature->mind->TownDesireToHelp = TOWN_DESIRE_INFO_NONE;
			creature->mind->CanChooseTownDesireToHelp = true;
		}
	}
	if (dynamic_cast<TownCentre*>(object) != NULL && LeashType != LEASH_TYPE_EVIL)
	{
		creature->mind->desires.FindDominantDesire(NUM_CREATURE_DESIRES);
		creature->mind->SetCheatDominantDesire(CREATURE_DESIRE_TO_IMPRESS, LEASH_TOWN_CENTRE_IMPRESS_SECONDS, false);
	}
	ShowNeedsVisuals* visuals = dynamic_cast<ShowNeedsVisuals*>(object);
	if (visuals != NULL && visuals->game_thing.Get() != NULL)
	{
		ShowNeeds* needs = dynamic_cast<ShowNeeds*>(visuals->game_thing.Get());
		if (needs != NULL && needs->thing.Get() != NULL)
		{
			WorshipTotem* totem = dynamic_cast<WorshipTotem*>(needs->thing.Get());
			if (totem != NULL && totem->Site.Get() != NULL)
			{
				creature->mind->agenda.ForcedActionFunction = &Creature::GiveFoodToWorshippers;
				creature->mind->agenda.ForcedActionBelief = creature->mind->AddBeliefAboutObject(creature, visuals);
			}
		}
	}
}

void GLeashStatus::SetOnHand(Creature* creature)
{
	ObjectAttachedTo = NULL;
	SetOn(creature, true);
	if (creature != NULL && creature->GetPlayer() == GGame::g_game->MyPlayer() &&
	    GetInterfaceStatus() == GGame::g_game->MyInterfaceStatus())
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		static bool32_t toggle = true;
		toggle = !toggle;
		options.Follow = false;
		options.AttachedObject = NULL;
		options.Positional = false;
		options.SampleNumber = LH_SAMPLE_G_LEASHATTACH_01 + toggle;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
}

void GLeashStatus::SetOn(Creature* creature, bool32_t on)
{
	if (creature != NULL)
	{
		if (on && creature->LeashEnabled[LEASH_TYPE_ROPE])
		{
			Activated = true;
			LH3DCreature* creature3D = creature->GetCreature3D();
			LHPoint       handPos;
			InterfaceStatus->GetInterface()->GetLeashStartPoint(&handPos, true);
			LHMatrix* matrices = creature3D->SafeBuffer0;
			GetInterfaceStatus()->GetInterface()->LocalLeash->Init(&matrices[creature3D->HeadGrowBone].GetPos(),
			                                                       &handPos);
			DoConsequencesOfTypeChange(LeashType, creature->GetPlayer());
			CalculateLeashLengthFromCreature(creature);
			if (this == GGame::g_game->MyInterfaceStatus()->LeashStatus)
			{
				if (ObjectAttachedTo == NULL)
				{
					GetInterfaceStatus()->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL,
					                                                     IMM_EFFECT_DONT_CHANGE);
				}
				else
				{
					GetInterfaceStatus()->GetInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL);
				}
			}
		}
		else
		{
			Activated = false;
			ObjectAttachedTo = NULL;
			if (creature != NULL)
			{
				if (LeashType != LEASH_TYPE_ROPE)
				{
					if (creature->mind->desires.CheatDominantDesire != NUM_CREATURE_DESIRES)
					{
						creature->mind->desires.UnsuppressAllDesires();
					}
					creature->mind->desires.CheatDominantDesire = NUM_CREATURE_DESIRES;
				}
				creature->GetCreature3D()->LeashForce = 0.0f;
				creature->LeashControl = LEASH_CONTROL_NONE;
				creature->ConfinementRadius = 0.0f;
				for (uint32_t i = 0; i < NUM_CREATURE_ACTIONS; i++)
				{
					creature->mind->agenda.ActionUnavailableWhenConfined[i] = false;
				}
			}
			InterfaceStatus->GetInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL);
			if (GetPlayer() == GGame::g_game->MyPlayer())
			{
				GGame::g_game->gesture_system->Reset();
			}
		}
	}
}

void GLeashStatus::Toggle(Creature* creature)
{
	if (ObjectAttachedTo != NULL)
	{
		if (dynamic_cast<TownDesireFlags*>(ObjectAttachedTo) != NULL)
		{
			creature->mind->TownDesireToHelp = TOWN_DESIRE_INFO_NONE;
			creature->mind->CanChooseTownDesireToHelp = true;
		}
		ObjectAttachedTo = NULL;
		InterfaceStatus->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL, IMM_EFFECT_DONT_CHANGE);
	}
	else
	{
		SetOn(creature, !Activated);
	}
}

void GLeashStatus::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t GLeashStatus::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Activated);
		file.WriteIt(LeashWorks);
		file.WriteIt(LeashType);
		file.WriteIt(player_number);
		file.WriteIt(AppliedForce);
		file.WritePtr(ObjectAttachedTo);
		file.WriteIt(HalfLeashLength);
		file.WriteIt(LeashLength);
		file.WritePtr(InterfaceStatus);
		file.WriteIt(TimeAttached);
		return true;
	}
	return false;
}

bool32_t GLeashStatus::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Activated);
		file.ReadIt(LeashWorks);
		file.ReadIt(LeashType);
		file.ReadIt(player_number);
		file.ReadIt(AppliedForce);
		file.ReadPtr((GameThing**)&ObjectAttachedTo);
		file.ReadIt(HalfLeashLength);
		file.ReadIt(LeashLength);
		file.ReadPtr((GameThing**)&InterfaceStatus);
		file.ReadIt(TimeAttached);
		return true;
	}
	return false;
}

GPlayer* GLeashStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(player_number);
}

void GLeashStatus::ResolveLoad() {}

void GLeashStatus::ResolveLoadForCreature()
{
	GPlayer* player = GetPlayer();
	if (player != NULL && player->GetCreature() != NULL)
	{
		SetOn(player->GetCreature(), Activated);
	}
}
