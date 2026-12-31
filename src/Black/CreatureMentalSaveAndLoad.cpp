#include "CreatureMindVersion.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "HalfLifeConstants.h"

#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For strcpy, wcscpy, wcslen */
#include <windows.h> /* For min, max */

#include <Lionhead/LH3DLib/development/LH3DMath.h>    /* For angle_correct */
#include <Lionhead/LH3DLib/development/LH3DMem.h>     /* For LH3DMem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHLogger.h>           /* For LHLogger */
#include <Lionhead/LHLog/ver4.0/LHVersion.h>          /* For LHVersion */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h> /* For LHNetGetCurrentUsedProfile */
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>   /* For LHPlayer */

#include "Alignment.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureActionsKnownAbout.h"
#include "CreatureAttitudeToCreature.h"
#include "CreatureFileName.h"
#include "CreatureInfo.h"
#include "CreatureLearning.h"
#include "CreatureMental.h"
#include "CreatureMentalAttributeTest.h"
#include "CreatureMentalBelief.h"
#include "CreatureMindPath.h" /* For CREATURE_MIND_PATH */
#include "CreaturePhysical.h"
#include "CreatureReceiveSpell.h"
#include "GJUtils.h" /* For boundf */
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "MPFEStartGameData.h"
#include "MusicMoodController.h"
#include "Player.h"
#include "PlayerSymbol.h"
#include "SaveGameRoom.h"
#include "Script.h"
#include "Serialise.h"
#include "Spell.h"
#include "Utils.h"

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line)                                                                                            \
	((line) - ((line) < 577 ? 8 : (line) < 882 ? 12 : (line) < 1264 ? 24 : (line) < 1484 ? 30 : 39))
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line)                                                                                            \
	((line) + ((line) < 577    ? 26                                                                                    \
	           : (line) < 882  ? 101                                                                                   \
	           : (line) < 890  ? 142                                                                                   \
	           : (line) < 1056 ? 143                                                                                   \
	           : (line) < 1264 ? 160                                                                                   \
	                           : 221))
#endif

#define NO_SAVED_CREATURE (-1)
#define NO_SAVED_PLAYER   0xff

#define SAVED_CREATURE_PATH     "%s\\SavedCreature%d"
#define SAVE_SLOT_PATH          "%s\\%i"
#define CREATURE_PHYSIQUE_PATH  ".\\scripts\\CreatureMind\\Physique%s"
#define CREATURE_MIND_FILE_PATH ".\\scripts\\CreatureMind\\%s"

#ifdef VERSION_BW1WCI
// BW1WCI 00d231c0 BW1MCI119 01b5ca4c
static unsigned long SavedCreatureType;
#endif

// BW1W120 008d0598 BW1M119 016d47f8
const uint32_t CreatureSaveVersion = CREATURE_MIND_VERSION_CURRENT;

bool32_t Creature::Save(GameOSFile& file)
{
	if (Living::Save(file))
	{
		file.WriteIt((uint32_t&)CreatureSaveVersion);
		uint32_t insideCitadel = GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL;
		file.WriteIt(insideCitadel);
		int index = 0;
		for (LHLinkedNode<Creature*>* node = CreatureList.GetStart();; node = node->next.Get())
		{
			if (node == NULL)
			{
				index = NO_SAVED_CREATURE;
				break;
			}
			if (node->payload == this)
			{
				break;
			}
			index++;
		}
		uint8_t creatureIndex = index;
		file.WriteIt(creatureIndex);
		uint8_t playerNumber;
		if (GetPlayer() != NULL)
		{
			playerNumber = (uint8_t)GetPlayer()->GetPlayerNumber();
		}
		else
		{
			playerNumber = NO_SAVED_PLAYER;
		}
		file.WriteIt(playerNumber);
		char path[0x100];
		char mindPath[MAX_PATH];
		GGame::g_game->path_creator.GetSaveGamePath(path);
		sprintf(path, SAVE_SLOT_PATH, path, SaveGameRoom::CurrentSlot);
		if (SaveGameRoom::CurrentSlot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT &&
		    SaveGameRoom::CurrentSlot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
		{
			sprintf(path, SAVE_SLOT_PATH, path, GGame::g_game->LandNumber);
		}
		sprintf(mindPath, SAVED_CREATURE_PATH, path, creatureIndex);
		mind->SaveMind(mindPath);
		for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
		{
			file.WriteSafe(ReceiveSpell->data[i]);
		}
		file.WriteSafe(ReceiveSpell->queueData);
		file.WriteIt(mind->debug.IsProcessing);
		file.WriteIt(MaxBigSize);
		file.WriteIt(MaxSmallSize);
		file.WriteIt(CanGoThroughVortex);
		if (ReceiveSpell->data[CREATURE_RECEIVE_SPELL_INVISIBLE].State == 0)
		{
			FizzSpeed = 0.0f;
			FizzDest = 0.0f;
			FizzCurr = 0.0f;
		}
		file.WriteIt(FizzLocked);
		file.WriteIt(FizzCurr);
		file.WriteIt(FizzDest);
		file.WriteIt(FizzSpeed);
		file.WriteIt(FrozAmount);
		file.WriteIt(IgnoredByVillagers);
		file.WritePtr(ActiveSpell);
		file.WritePtr(SpotVisual);
		file.WritePtr(SwapMindEffect);
		file.WritePtr(LeftHandMagicBeam);
		file.WritePtr(RightHandMagicBeam);
		file.WriteIt(LastCreatureTargetPos);
		file.WritePtr(LastCreatureTargetVisual);
		file.WritePtr(LastCreatureTargetObject);
		file.WriteIt(LastCreatureTargetActive);
		file.WritePtr(arena);
		file.WriteIt(HomePos);
		LH3DCreature* creature3d = GetCreature3D();
		file.WriteIt((uint32_t&)creature3d->FightHealth);
		uint32_t autoFightStatus = GetAutoFightStatus();
		file.WriteIt(autoFightStatus);
		file.WriteSafe(ControlledVillagers);
		file.WritePtr(dance);
		file.WriteIt(CanDie);
		float strength = physical->GetStrength();
		file.WriteIt(strength);
		file.WriteIt(physical->Size);
		float alignment = this->alignment->GetValue();
#ifndef VERSION_BW1W100
		if (GetPlayer() == GGame::g_game->MyPlayer() && GGame::g_game->script->IsScriptRunning("CreatureCurse"))
		{
			alignment = GGame::g_game->script->GetGlobalVariableValue("OriginalAlignmentOfMyCreature");
		}
#endif
		file.WriteIt(alignment);
		float timeScale = physical->GetTimeScale();
		file.WriteIt(timeScale);
		file.WriteIt(AutoScaleEnabled);
		file.WriteIt(AutoScaleValue);
#ifdef VERSION_BW1WCI
		file.WriteIt(ConfinedToObject);
		file.WritePtr(ConfinementObject);
#endif
		SubActionAgendaSaved = (Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) != 0 || IsFighting() ||
		                       ControlledVillagers.count > 0;
		file.WriteIt(SubActionAgendaSaved);
		if (SubActionAgendaSaved)
		{
			file.WriteIt(mind->agenda.CurrentPlan.CreatureDesire);
			file.WriteIt(mind->agenda.CurrentPlan.creature_action);
			file.WritePtr(mind->agenda.CurrentPlan.ActivityObject ? mind->agenda.CurrentPlan.ActivityObject->Pointer
			                                                      : NULL);
			file.WritePtr(mind->agenda.CurrentPlan.ObjectToActOn ? mind->agenda.CurrentPlan.ObjectToActOn->Pointer
			                                                     : NULL);
			file.WritePtr(mind->agenda.CurrentPlan.ObjectToUse ? mind->agenda.CurrentPlan.ObjectToUse->Pointer : NULL);
			if (mind->agenda.CurrentPlan.creature_action == CREATURE_DEAD_FOREVER)
			{
				mind->agenda.SubActionAgenda.CurrentSubAction = 0;
			}
			mind->agenda.SubActionAgenda.Save(file);
		}
		for (int glow = 0; glow < HAND_GLOW_TYPE_LAST; glow++)
		{
			float scale;
			float power;
			GetCreedPower((HAND_GLOW_TYPE)glow, &scale, &power);
			file.WriteIt(scale);
			file.WriteIt(power);
		}
#ifdef VERSION_BW1WCI
		file.WriteIt(ConfinedToObject);
		file.WritePtr(ConfinementObject);
		file.WritePtr(physical->GetObjectCarried());
		float heading = GetCreature3D()->GetHeading();
		file.WriteIt(heading);
		file.WriteIt(ScriptScale);
		file.WriteIt(AntiSpellActive);
		file.WriteIt(FastActive);
		int numAttitudes = mind->AttitudesToCreatures.count;
		file.WriteIt(numAttitudes);
		for (LHLinkedNode<CreatureAttitudeToCreature*>* attitude = mind->AttitudesToCreatures.GetStart();
		     attitude != NULL; attitude = attitude->next.Get())
		{
			CreatureAttitudeToCreature* entry = attitude->payload;
			file.WritePtr(entry->creature);
			file.WriteIt(entry->HowNice);
			file.WriteIt(entry->HowImpressive);
			file.WriteIt(entry->HowMuchAttentionPaidToMe);
		}
		file.WriteIt(HasYoung);
#endif
		return true;
	}
	return false;
}

bool32_t CreatureSubActionAgenda::Save(GameOSFile& file)
{
	file.WriteIt(IsNewSubAction);
	file.WriteIt(CurrentSubAction);
	file.WriteIt(SubActionState);
	file.WriteIt(NumSubActions);
	file.WriteIt(field_0x18);
	file.WriteIt(MainSubAction);
	file.WriteIt(WaitingForBodyAction);
	for (unsigned long i = CurrentSubAction; i < NumSubActions; i++)
	{
		CreatureSubAction& subAction = SubActions[i];
		file.WriteIt((int&)subAction.Action);
		if (subAction.Belief != NULL)
		{
			file.WritePtr(subAction.Belief->Pointer);
		}
		else
		{
			file.WritePtr(NULL);
		}
		file.WriteIt(subAction.Integer);
		file.WriteIt(subAction.Point);
		file.WriteIt((uint32_t&)subAction.Float);
		file.WriteIt(subAction.Spell);
		file.WriteIt(subAction.SecondInteger);
		if (subAction.OrderTarget != NULL)
		{
			file.WritePtr(subAction.OrderTarget);
		}
		else
		{
			file.WritePtr(NULL);
		}
		file.WriteIt(subAction.OrderAction);
	}
	file.WritePtr(creature);
	file.WritePtr(Partner);
	return true;
}

bool32_t CreatureSubActionAgenda::Load(GameOSFile& file, Creature* owner)
{
	file.ReadIt(IsNewSubAction);
	IsNewSubAction = true;
	file.ReadIt(CurrentSubAction);
	file.ReadIt(SubActionState);
	SubActionState = 0;
	file.ReadIt(NumSubActions);
	file.ReadIt(field_0x18);
	file.ReadIt(MainSubAction);
	file.ReadIt(WaitingForBodyAction);
	WaitingForBodyAction = true;
	for (unsigned long i = CurrentSubAction; i < NumSubActions; i++)
	{
		CreatureSubAction& subAction = SubActions[i];
		file.ReadIt((uint32_t&)subAction.Action);
		file.ReadPtr((GameThing**)&subAction.Belief);
		file.ReadIt(subAction.Integer);
		file.ReadIt(subAction.Point);
		file.ReadIt((uint32_t&)subAction.Float);
		file.ReadIt(subAction.Spell);
		file.ReadIt(subAction.SecondInteger);
		GameThing* thing;
		file.ReadPtr(&thing);
		if (thing != NULL)
		{
			subAction.OrderTarget = thing;
		}
		else
		{
			subAction.OrderTarget = NULL;
		}
		file.ReadIt(subAction.OrderAction);
	}
	file.ReadPtr((GameThing**)&creature);
	file.ReadPtr((GameThing**)&Partner);
	return true;
}

bool32_t Creature::Load(GameOSFile& file)
{
	if (Living::Load(file))
	{
		if (GetAlignment() == NULL)
		{
			alignment = NEW(281) GAlignment();
		}
		file.ReadIt(MindVersion);
		file.ReadIt(MindSavedInsideCitadel);
		file.ReadIt(SavedCreatureIndex);
		file.ReadIt(SavedPlayerNumber);
		GPlayer* player = NULL;
		if (SavedPlayerNumber != NO_SAVED_PLAYER)
		{
			player = GGame::g_game->GetPlayer(SavedPlayerNumber);
		}
		if (!GGame::g_game->IsMultiplayerGame() && player == GGame::g_game->GetPlayer(0))
		{
			GInterfaceStatus* status = player->GetLeaderInterfaceStatus();
			if (status != NULL)
			{
				GInterface* playerInterface = status->GetInterface();
				if (playerInterface != NULL)
				{
					LHPlayer* netPlayer = playerInterface->player;
					if (netPlayer != NULL)
					{
						char path[MAX_PATH];
						sprintf(path, CREATURE_MIND_PATH "\\%s", netPlayer->UserFilename);
						Archive        archive(path, LH_FILE_READ_ONLY);
						uint32_t       length;
						LH_FILE_RESULT result = archive.File.Length(&length);
						if (archive.IsOpen() && result == LH_FILE_RESULT_OK && length > 0)
						{
							unsigned long creatureType;
							archive >> MindVersion;
							archive >> creatureType;
#ifdef VERSION_BW1WCI
							if (MindVersion >= CREATURE_MIND_VERSION_BODY_FLAGS_HEADER)
							{
								char bodyFlags;
								archive >> bodyFlags;
								CreaturePhysical::CreatingFemale = bodyFlags < 0;
							}
#endif
							info = &CreatureInfo::GetInfo()[creatureType];
						}
					}
				}
			}
		}
		Initialise(Pos, GetInfo(), player);
#ifdef VERSION_BW1WCI
		CreaturePhysical::CreatingFemale = false;
#endif
		for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
		{
			file.ReadSafe(ReceiveSpell->data[i]);
		}
		file.ReadSafe(ReceiveSpell->queueData);
		if (MindVersion >= CREATURE_MIND_VERSION_CREATURE_FLAGS)
		{
			file.ReadIt(mind->debug.IsProcessing);
		}
		file.ReadIt(MaxBigSize);
		file.ReadIt(MaxSmallSize);
		file.ReadIt(CanGoThroughVortex);
		file.ReadIt(FizzLocked);
		file.ReadIt(FizzCurr);
		file.ReadIt(FizzDest);
		file.ReadIt(FizzSpeed);
		file.ReadIt(FrozAmount);
		file.ReadIt(IgnoredByVillagers);
		file.ReadPtr((GameThing**)&ActiveSpell);
		file.ReadPtr((GameThing**)&SpotVisual);
		file.ReadPtr((GameThing**)&SwapMindEffect);
		file.ReadPtr((GameThing**)&LeftHandMagicBeam);
		file.ReadPtr((GameThing**)&RightHandMagicBeam);
		file.ReadIt(LastCreatureTargetPos);
		file.ReadPtr((GameThing**)&LastCreatureTargetVisual);
		file.ReadPtr((GameThing**)&LastCreatureTargetObject);
		file.ReadIt(LastCreatureTargetActive);
		file.ReadPtr((GameThing**)&arena);
		file.ReadIt(HomePos);
		LH3DCreature* creature3d = GetCreature3D();
		file.ReadIt((uint32_t&)creature3d->FightHealth);
		uint32_t autoFightStatus;
		file.ReadIt(autoFightStatus);
		SetAutoFightStatus(autoFightStatus);
		file.ReadSafe(ControlledVillagers);
		file.ReadPtr((GameThing**)&dance);
		file.ReadIt(CanDie);
		float strength;
		file.ReadIt(strength);
		physical->SetStrength(strength);
		file.ReadIt(physical->Size);
		float alignment;
		file.ReadIt(alignment);
		GetAlignment()->CrudeSet(alignment);
		float timeScale;
		file.ReadIt(timeScale);
		physical->SetTimeScale(timeScale);
		file.ReadIt(AutoScaleEnabled);
		file.ReadIt(AutoScaleValue);
#ifdef VERSION_BW1WCI
		file.ReadIt(ConfinedToObject);
		file.ReadPtr((GameThing**)&ConfinementObject);
#endif
		file.ReadIt(SubActionAgendaSaved);
		if (SubActionAgendaSaved)
		{
			file.ReadIt(SavedPlanDesire);
			file.ReadIt(SavedPlanAction);
			file.ReadPtr((GameThing**)&SavedActivityObject);
			file.ReadPtr((GameThing**)&SavedObjectToActOn);
			file.ReadPtr((GameThing**)&SavedObjectToUse);
			SubActionAgenda.Load(file, this);
		}
		for (int glow = 0; glow < HAND_GLOW_TYPE_LAST; glow++)
		{
			float scale;
			float power;
			file.ReadIt(scale);
			file.ReadIt(power);
			SetCreedPower((HAND_GLOW_TYPE)glow, scale, power, 0.0f);
		}
#ifdef VERSION_BW1WCI
		file.ReadIt(ConfinedToObject);
		file.ReadPtr((GameThing**)&ConfinementObject);
		if (ConfinementObject != NULL && GameThing::IsAvailable())
		{
			((Creature*)ConfinementObject)->ConfinedCreatures.AddToLast(this);
		}
		GameThing* carried;
		file.ReadPtr(&carried);
		physical->ObjectCarried = (Object*)carried;
		float heading;
		file.ReadIt(heading);
		GetCreature3D()->Heading = angle_correct(heading);
		file.ReadIt(ScriptScale);
		file.ReadIt(AntiSpellActive);
		file.ReadIt(FastActive);
		int numAttitudes;
		file.ReadIt(numAttitudes);
		for (int index = 0; index < numAttitudes; index++)
		{
			CreatureAttitudeToCreature* attitude = NEW(446) CreatureAttitudeToCreature(NULL);
			file.ReadPtr((GameThing**)&attitude->creature);
			file.ReadIt(attitude->HowNice);
			file.ReadIt(attitude->HowImpressive);
			file.ReadIt(attitude->HowMuchAttentionPaidToMe);
			mind->AttitudesToCreatures.AddToLast(attitude);
		}
		file.ReadIt(HasYoung);
#endif
		return true;
	}
	return false;
}

void Creature::ResolveLoad()
{
	GArena*  savedArena = arena;
	GPlayer* player = NULL;
	if (SavedPlayerNumber != NO_SAVED_PLAYER)
	{
		player = GGame::g_game->GetPlayer(SavedPlayerNumber);
	}
	char path[0x100];
	char mindPath[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePath(path);
	sprintf(path, SAVE_SLOT_PATH, path, SaveGameRoom::CurrentSlot);
	if (SaveGameRoom::CurrentSlot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT &&
	    SaveGameRoom::CurrentSlot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
	{
		sprintf(path, SAVE_SLOT_PATH, path, GGame::g_game->LandNumber);
	}
	if (GGame::g_game->MyPlayer() == player)
	{
		sprintf(mindPath, CREATURE_MIND_PATH "\\%s",
		        player->GetLeaderInterfaceStatus()->GetInterface()->player->UserFilename);
	}
#ifdef VERSION_BW1WCI
	else if (ConfinedToObject && ConfinementObject != NULL &&
	         ConfinementObject->GetPlayer() == GGame::g_game->MyPlayer())
	{
		sprintf(mindPath, CREATURE_MIND_PATH "\\T%s",
		        GGame::g_game->MyPlayer()->GetLeaderInterfaceStatus()->GetInterface()->player->UserFilename);
	}
#endif
	else
	{
		sprintf(mindPath, SAVED_CREATURE_PATH, path, SavedCreatureIndex);
	}
	Archive        archive(mindPath, LH_FILE_READ_ONLY);
	uint32_t       length;
	LH_FILE_RESULT result = archive.File.Length(&length);
	if (archive.IsOpen() && result == LH_FILE_RESULT_OK && length > 0)
	{
		unsigned long creatureType;
		archive >> MindVersion;
		archive >> creatureType;
#ifdef VERSION_BW1WCI
		if (MindVersion >= CREATURE_MIND_VERSION_BODY_FLAGS_HEADER)
		{
			char bodyFlags;
			archive >> bodyFlags;
		}
#endif
		CheckValidation(archive);
		mind->LoadMind(archive);
		Living::ResolveLoad();
	}
	LH3DCreature* creature3d = GetCreature3D();
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
	}
	Game3dObject = (Game3DObject*)creature3d->DynamicShadow;
#ifdef VERSION_BW1W100
	if (GetPlayer() != NULL)
	{
		GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ResolveLoadForCreature();
	}
#endif
	if (SubActionAgendaSaved)
	{
		for (unsigned long i = SubActionAgenda.CurrentSubAction; i < SubActionAgenda.NumSubActions; i++)
		{
			CreatureSubAction& subAction = SubActionAgenda.SubActions[i];
			if (subAction.Belief != NULL)
			{
				subAction.Belief = mind->AddBeliefAboutObject(this, (GameThingWithPos*)subAction.Belief);
			}
		}
		CreaturePlan plan;
		plan.CreatureDesire = SavedPlanDesire;
		plan.creature_action = SavedPlanAction;
		if (SavedActivityObject != NULL)
		{
			plan.ActivityObject = mind->AddBeliefAboutObject(this, SavedActivityObject);
		}
		if (SavedObjectToActOn != NULL)
		{
			plan.ObjectToActOn = mind->AddBeliefAboutObject(this, SavedObjectToActOn);
		}
		if (SavedObjectToUse != NULL)
		{
			plan.ObjectToUse = mind->AddBeliefAboutObject(this, SavedObjectToUse);
		}
		mind->agenda.CurrentPlan = plan;
		arena = savedArena;
		mind->agenda.CommandState.Commanded = true;
		mind->agenda.SubActionAgenda = SubActionAgenda;
	}
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
	GetCreature3D()->SetSpeedCopiesActive(FastActive);
	if (physical->ObjectCarried != NULL)
	{
		physical->Creature3d->HeldObject = physical->GetObjectCarried();
		physical->ObjectCarried->RemoveMapObject();
	}
	if (ScriptScale > 0.0f)
	{
		float scale = ScriptScale;
		ScriptScale = 0.0f;
		GetCreature3D()->SetSize(scale);
		ScriptScale = scale;
	}
	GetCreature3D()->UpdateTime(1);
#elif !defined(VERSION_BW1W100)
	if (ConfinedToObject && ConfinementPlayerNumber != -1)
	{
		GPlayer*  owner = GGame::g_game->GetPlayer(ConfinementPlayerNumber);
		Creature* creature = owner->creature.Get();
		if (creature != NULL)
		{
			ConfinementObject = creature;
			creature->ConfinedCreatures.AddToLast(this);
		}
	}
#endif // VERSION_BW1W100
}

#ifndef VERSION_BW1W100
void CreatureMental::SaveMindToChosenFile()
{
	char* path = GUtils::GetFileNameFromDialog(false, "Save Mind", "", CREATURE_MIND_PATH);
	SaveMind(path);
}
#endif // VERSION_BW1W100

void Creature::Save3D(char* path)
{
	Archive archive(path, LH_FILE_NEW);
	archive << (int)GetInfo()->CreatureType;
	archive << physical->Creature3d->GetSize();
	archive << physical->GetStrength();
	archive << physical->GetFatness();
	float alignment = ReceiveSpell->GetAlignmentToMentalSave();
	archive << alignment;
	physical->Creature3d->SaveDamage(archive);
}

bool Creature::CanLoad3D(char* name)
{
	char path[0x100];
	sprintf(path, CREATURE_PHYSIQUE_PATH, name);
	if (LHOSFile::Exists(path) == LH_FILE_RESULT_OK)
	{
		return true;
	}
	return false;
}

LH3DCreature* Creature::Load3D(char* name)
{
	char path[0x100];
	sprintf(path, CREATURE_PHYSIQUE_PATH, name);
	Archive archive(path, LH_FILE_READ_ONLY);
	if (archive.IsOpen())
	{
		unsigned long creatureType;
		archive >> creatureType;
		LH3DCreature* creature3d = NEW(577) LH3DCreature(NULL, LHPoint(0.0f, 0.0f, 0.0f), NULL);
		char          binaryName[0x100];
		sprintf(binaryName, "%s", Creature::FileName[creatureType].BinaryName);
		if (!creature3d->LoadBinary(binaryName, false))
		{
			return NULL;
		}
		{
			float size;
			float strength;
			float fatness;
			float alignment;
			archive >> size;
			archive >> strength;
			archive >> fatness;
			archive >> alignment;
			creature3d->SetSize(size);
			creature3d->WeakStrong = boundf(-1.0f, CreaturePhysical::ConvertStrengthTo3D(strength, creatureType), 1.0f);
			creature3d->ThinFat = boundf(-1.0f, fatness * 2.0f - 1.0f, 1.0f);
			creature3d->EvilGood = boundf(-1.0f, alignment, 1.0f);
			creature3d->LoadDamage(archive);
			creature3d->MorphTexture();
			creature3d->UpdateMorphing();
			return creature3d;
		}
	}
	return NULL;
}

unsigned long Creature::SaveMindToMemory(char** buffer)
{
	Archive archive(buffer, 0);
	mind->SaveMind(archive);
	archive.CloseMemory();
	return archive.Size;
}

#ifdef VERSION_BW1WCI
void CreatureMental::SaveMind(char* path, bool32_t substitute_type)
#else
void CreatureMental::SaveMind(char* path)
#endif
{
	if (creature.Get()->RemoteCreature != true)
	{
#ifdef VERSION_BW1WCI
		{
			Archive previous(path, LH_FILE_READ_ONLY);
			if (previous.IsOpen())
			{
				unsigned long version;
				previous >> version;
				previous >> SavedCreatureType;
			}
		}
		Archive archive(path, LH_FILE_NEW);
		SaveMind(archive, substitute_type);
#else
		Archive archive(path, LH_FILE_NEW);
		SaveMind(archive);
#endif
	}
}

#ifdef VERSION_BW1WCI
void CreatureMental::SaveMind(Archive& archive, bool32_t substitute_type)
#else
void CreatureMental::SaveMind(Archive& archive)
#endif
{
	wchar_t name[256];
	archive << (unsigned long)CREATURE_MIND_VERSION_CURRENT;
#ifdef VERSION_BW1WCI
	if (substitute_type && creature.Get()->GetInfo()->CreatureType == CREATURE_TYPE_CROCODILE)
	{
		archive << SavedCreatureType;
	}
	else
	{
		archive << (int)creature.Get()->GetInfo()->CreatureType;
	}
	archive << (char)creature.Get()->BodyFlags;
#else
	archive << (int)creature.Get()->GetInfo()->CreatureType;
#endif
	if (creature.Get()->GetPlayer() != NULL && creature.Get()->GetPlayer()->GetLeaderInterfaceStatus() != NULL &&
	    creature.Get()->GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->player != NULL)
	{
		strcpy((char*)name,
		       creature.Get()->GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->player->UserFilename);
	}
	else
	{
		strcpy((char*)name, "Graeme");
	}
	unsigned char length = strlen((char*)name) + 1;
	LHVersion::EncryptBlock((uint8_t*)name, length);
	archive << length;
	unsigned long i;
	for (i = 0; i < length; i++)
	{
		archive << ((char*)name)[i];
	}
	wcscpy(name, LHNetGetCurrentUsedProfile());
	length = (wcslen(name) + 1) * sizeof(wchar_t);
	LHVersion::EncryptBlock((uint8_t*)name, length);
	archive << length;
	for (i = 0; i < length; i++)
	{
		archive << ((char*)name)[i];
	}
	unsigned long nameLength = wcslen((wchar_t*)creature.Get()->name);
	archive << nameLength;
	for (i = 0; i < nameLength; i++)
	{
		archive << (unsigned short)creature.Get()->name[i];
	}
	archive << (unsigned long)creature.Get()->NumPeopleKilled;
	archive << (unsigned long)creature.Get()->NumAnimalsKilled;
	archive << (unsigned long)creature.Get()->NumCreaturesKilled;
	archive << (unsigned long)creature.Get()->NumBattlesFought;
	archive << (unsigned long)creature.Get()->NumBattlesWon;
	archive << (unsigned long)creature.Get()->NumPoos;
	archive << (unsigned long)creature.Get()->NumMushroomsEaten;
	archive << (int)NUM_CREATURE_DESIRES;
	for (i = 0; i < NUM_CREATURE_DESIRES; i++)
	{
		archive << (int)desires.Activated[i];
		archive << desires.Levels[i];
		archive << desires.MaxLevels[i];
		archive << desires.IncreaseTime[i];
		archive << (unsigned long)desires.SourceLists[i].count;
		for (LHLinkedNode<CreatureDesireSource*>* node = desires.SourceLists[i].GetStart(); node != NULL;
		     node = node->next.Get())
		{
			CreatureDesireSource* source = node->payload;
			archive << source->Value;
			archive << source->Threshold;
			archive << (int)source->Type;
		}
	}
	decision_tree_collection.Save(archive);
	ActionOpinions.Save(archive);
	for (i = 0; i < NUM_CREATURE_DESIRES; i++)
	{
		archive << learning.DesireFeedback[i].Feedback;
		archive << learning.DesireFeedback[i].GameTurn;
	}
	archive << (int)CREATURE_ACTION_KNOWN_ABOUT_LAST;
	for (i = 0; i < CREATURE_ACTION_KNOWN_ABOUT_LAST; i++)
	{
		archive << (unsigned long)learning.NumTimesNormalActionSeen[i];
		archive << (unsigned long)learning.GameTurnNormalActionFirstSeen[i];
#ifdef VERSION_BW1WCI
		archive << learning.CanLearn[i];
#endif
	}
	archive << (int)MAGIC_TYPE_LAST;
	for (i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		archive << (unsigned long)learning.NumTimesMagicActionSeen[i];
		archive << (unsigned long)learning.GameTurnMagicActionLastSeen[i];
	}
	archive << (unsigned long)AttitudeToPlayer.TotalNumGameTicksPlayerHasBeenWatchingMe;
	archive << AttitudeToPlayer.HowNicePlayerHasBeenToMe;
	for (i = 0; i < NUM_CREATURE_DESIRES; i++)
	{
		archive << AttitudeToPlayer.PerceivedPlayerDesires.Desires[i];
	}
	for (i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		archive << AttitudeToPlayer.PerceivedPlayerDesires.TownDesires[i];
	}
	ActionsKnownAbout.Save(archive);
	archive << (int)AvoidOwnPlayersThingsWhenAngry;
	float alignment = creature.Get()->ReceiveSpell->GetAlignmentToMentalSave();
#ifndef VERSION_BW1W100
	if (creature.Get()->GetPlayer() == GGame::g_game->MyPlayer() &&
	    GGame::g_game->script->IsScriptRunning("CreatureCurse"))
	{
		alignment = GGame::g_game->script->GetGlobalVariableValue("OriginalAlignmentOfMyCreature");
	}
#endif
	archive << alignment;
	archive << (unsigned long)creature.Get()->GameTurnsInDevelopmentPhase;
	archive << (int)creature.Get()->DevelopmentPhase;
	creature.Get()->physical->SaveBody(archive);
	MusicMoodController::WriteDatabase(&archive);
	archive << (int)creature.Get()->IsShowingDevelopmentHelpScript;
	for (i = 0; i < ARRAY_SIZE(creature.Get()->LeashEnabled); i++)
	{
		archive << (int)creature.Get()->LeashEnabled[i];
	}
	for (i = 0; i < ARRAY_SIZE(creature.Get()->Tattoos); i++)
	{
		archive << (unsigned long&)creature.Get()->Tattoos[i];
	}
	if (creature.Get()->TattooData != NULL)
	{
		archive << (long)*creature.Get()->TattooData;
		for (i = 0; i < *creature.Get()->TattooData; i++)
		{
			archive << ((char*)creature.Get()->TattooData)[i];
		}
	}
	else
	{
		archive << (long)0;
	}
	for (i = 0; i < OBJECT_TYPE_LAST; i++)
	{
		archive << (unsigned long)learning.HeldObjectActionCounts[i];
		archive << (unsigned long)learning.ObjectEatenCounts[i];
		archive << (unsigned long)learning.ObjectEatenNoFoodCounts[i];
	}
	archive << creature.Get()->GetCreature3D()->FightHealth;
	archive << learning.FightStyle;
#ifndef VERSION_BW1W100
	archive << (int)creature.Get()->ConfinedToObject;
	archive << (long)creature.Get()->ConfinementPlayerNumber;
#endif // VERSION_BW1W100
#ifdef VERSION_BW1WCI
	archive << creature.Get()->FollowMaster;
	archive << creature.Get()->DistanceFromHome;
	archive << creature.Get()->AntiSpellActive;
	archive << creature.Get()->FastActive;
	archive << creature.Get()->Navigation;
	archive << creature.Get()->CanDrop;
	archive << creature.Get()->Dumb;
	archive << (char)creature.Get()->BodyFlags;
	archive << creature.Get()->RightHandOnly;
	archive << (unsigned long)creature.Get()->GameTurnLastCastFastSpell;
	archive << (int)UsesSmallBeliefPools;
	float life = creature.Get()->GetLife();
	archive << life;
#endif
}

#ifdef VERSION_BW1WCI
Creature* Creature::Load(char* name, const MapCoords& coords, GPlayer* player, MPFEStartGameData* data, bool tyke)
{
	char path[256];
	sprintf(path, CREATURE_MIND_FILE_PATH, name);
	return LoadFullyQualified(path, coords, player, data, tyke);
}

Creature* Creature::LoadFullyQualified(char* path, const MapCoords& coords, GPlayer* player, MPFEStartGameData* data,
                                       bool tyke)
#else
Creature* Creature::Load(char* name, const MapCoords& coords, GPlayer* player, MPFEStartGameData* data)
{
	char path[0x100];
	sprintf(path, CREATURE_MIND_FILE_PATH, name);
	return LoadFullyQualified(path, coords, player, data);
}

Creature* Creature::LoadFullyQualified(char* path, const MapCoords& coords, GPlayer* player, MPFEStartGameData* data)
#endif // VERSION_BW1WCI
{
	uint32_t length = 0;
	if (LHFileLength(path, &length) != LH_FILE_RESULT_OK)
	{
		length = 0;
	}
	Archive* archive;
	if (data == NULL)
	{
		archive = NEW(882) Archive(path, LH_FILE_READ_ONLY);
	}
	else
	{
#ifdef VERSION_BW1WCI
		char*    memory = tyke ? data->TykeData : data->CreatureData;
		uint32_t memory_length = tyke ? data->TykeLength : data->CreatureLength;
		if (memory == NULL || memory_length == 0)
		{
			return NULL;
		}
		archive = NEW(890) Archive(&memory, memory_length);
#else
		char* memory = data->CreatureData;
		if (memory == NULL || data->CreatureLength == 0)
		{
			return NULL;
		}
		archive = NEW(890) Archive(&memory, data->CreatureLength);
#endif // VERSION_BW1WCI
	}
	if (archive != NULL && archive->IsOpen())
	{
		if (length > 0 || data != NULL)
		{
			unsigned long creatureType;
			*archive >> MindVersion;
			*archive >> creatureType;
			if (creatureType >= CREATURE_TYPE_LAST)
			{
				return NULL;
			}
#ifdef VERSION_BW1WCI
			if (MindVersion >= CREATURE_MIND_VERSION_BODY_FLAGS_HEADER)
			{
				char bodyFlags = 0;
				*archive >> bodyFlags;
				CreaturePhysical::CreatingFemale = bodyFlags < 0;
			}
#endif
			Creature* creature = CreateCreature(coords, &CreatureInfo::GetInfo()[creatureType], player);
#ifdef VERSION_BW1WCI
			CreaturePhysical::CreatingFemale = false;
#endif
			if (creature != NULL)
			{
				creature->RemoteCreature = data != NULL ? data->LocalCreature != true : false;
				strcpy(creature->MindFileName, path);
				if (MindVersion >= CREATURE_MIND_VERSION_VALIDATION)
				{
					creature->CheckValidation(*archive);
					creature->mind->LoadMind(*archive);
				}
				else
				{
					creature->mind->LoadMind(*archive);
				}
			}
			delete archive;
			return creature;
		}
		delete archive;
		return NULL;
	}
	delete archive;
	return NULL;
}

bool32_t Creature::CheckValidation(Archive& archive)
{
	wchar_t       name[256];
	unsigned char length;
	unsigned long i;
	archive >> length;
	for (i = 0; i < length; i++)
	{
		archive >> ((char*)name)[i];
	}
	LHVersion::DecryptBlock((uint8_t*)name, length);
	LHLogger::GetFileName(archive.Name);
	archive >> length;
	for (i = 0; i < length; i++)
	{
		archive >> ((char*)name)[i];
	}
	LHVersion::DecryptBlock((uint8_t*)name, length);
	if (GetPlayer() == GGame::g_game->MyPlayer())
	{
		if (wcscmp(name, LHNetGetCurrentUsedProfile()) != 0)
		{
			return false;
		}
	}
	return true;
}

void CreatureMental::LoadMindIntoPreexistingCreature(Archive& archive)
{
	unsigned long creatureType;
	archive >> MindVersion;
	archive >> creatureType;
#ifdef VERSION_BW1WCI
	if (MindVersion >= CREATURE_MIND_VERSION_BODY_FLAGS_HEADER)
	{
		char bodyFlags;
		archive >> bodyFlags;
	}
#endif
	creature.Get()->CheckValidation(archive);
	LoadMind(archive);
	creature.Get()->SendCandidateHelpScript(
		(CREATURE_HELP_TYPE)(CREATURE_HELP_TYPE_DEVELOPMENT_PHASE_INITIAL + creature.Get()->DevelopmentPhase), 0, NULL,
		NULL, 0);
}

void CreatureMental::LoadMind(Archive& archive)
{
	wchar_t       name[64];
	unsigned long nameLength;
	unsigned long i;
	archive >> nameLength;
	for (i = 0; i < nameLength; i++)
	{
		archive >> (unsigned short&)name[i];
	}
	name[i] = 0;
	if (creature.Get() == NULL || creature.Get()->GetPlayer() == NULL ||
	    creature.Get()->GetPlayer()->type != PLAYER_TYPE_COMPUTER)
	{
		for (i = 0; i < nameLength; i++)
		{
			creature.Get()->name[i] = name[i];
		}
		creature.Get()->name[i] = 0;
	}
	archive >> (unsigned long&)creature.Get()->NumPeopleKilled;
	archive >> (unsigned long&)creature.Get()->NumAnimalsKilled;
	archive >> (unsigned long&)creature.Get()->NumCreaturesKilled;
	archive >> (unsigned long&)creature.Get()->NumBattlesFought;
	archive >> (unsigned long&)creature.Get()->NumBattlesWon;
	archive >> (unsigned long&)creature.Get()->NumPoos;
	if (MindVersion >= CREATURE_MIND_VERSION_MUSHROOMS)
	{
		archive >> (unsigned long&)creature.Get()->NumMushroomsEaten;
	}
	unsigned long numDesires;
	archive >> numDesires;
	for (i = 0; i < numDesires; i++)
	{
		archive >> (int&)desires.Activated[i];
		archive >> desires.Levels[i];
		archive >> desires.MaxLevels[i];
		archive >> desires.IncreaseTime[i];
		if (MindVersion < CREATURE_MIND_VERSION_DESIRE_SOURCE_LEVELS)
		{
			float value;
			archive >> value;
		}
		if (MindVersion >= CREATURE_MIND_VERSION_DESIRE_SOURCE_THRESHOLDS &&
		    MindVersion < CREATURE_MIND_VERSION_DESIRE_SOURCE_SUMMARY)
		{
			float value;
			archive >> value;
		}
		if (MindVersion >= CREATURE_MIND_VERSION_DESIRE_SOURCE_LISTS)
		{
			desires.SourceLists[i].DeleteAll();
			unsigned long numSources;
			archive >> numSources;
			for (unsigned long j = 0; j < numSources; j++)
			{
				float value;
				float threshold;
				long  type;
				archive >> value;
				archive >> threshold;
				archive >> type;
				CreatureDesireSource* source =
					NEW(1056) CreatureDesireSource((CREATURE_DESIRE_SOURCE)type, creature.Get());
				source->Value = value;
				source->Threshold = threshold;
				desires.SourceLists[i].AddToLast(source);
			}
			if (MindVersion < CREATURE_MIND_VERSION_DESIRE_SOURCE_DECAY)
			{
				long decay;
				archive >> decay;
			}
		}
	}
	if (MindVersion >= CREATURE_MIND_VERSION_DESIRE_SOURCE_THRESHOLDS &&
	    MindVersion < CREATURE_MIND_VERSION_DESIRE_SOURCE_SUMMARY)
	{
		float value;
		archive >> value;
		archive >> value;
		archive >> value;
		archive >> value;
		archive >> value;
	}
	decision_tree_collection.Load(archive);
	if (MindVersion >= CREATURE_MIND_VERSION_ACTION_OPINIONS)
	{
		ActionOpinions.Load(archive);
	}
	for (i = 0; i < numDesires; i++)
	{
		archive >> learning.DesireFeedback[i].Feedback;
		archive >> learning.DesireFeedback[i].GameTurn;
	}
	unsigned long numActions;
	archive >> numActions;
	for (i = 0; i < numActions; i++)
	{
		archive >> (unsigned long&)learning.NumTimesNormalActionSeen[i];
		if (MindVersion >= CREATURE_MIND_VERSION_ACTION_SEEN_TURNS)
		{
			archive >> (unsigned long&)learning.GameTurnNormalActionFirstSeen[i];
		}
#ifdef VERSION_BW1WCI
		if (MindVersion >= CREATURE_MIND_VERSION_CAN_LEARN)
		{
			archive >> learning.CanLearn[i];
		}
#endif
	}
	archive >> numActions;
	for (i = 0; i < numActions; i++)
	{
		archive >> (unsigned long&)learning.NumTimesMagicActionSeen[i];
		if (MindVersion >= CREATURE_MIND_VERSION_ACTION_SEEN_TURNS)
		{
			archive >> (unsigned long&)learning.GameTurnMagicActionLastSeen[i];
		}
	}
	archive >> (unsigned long&)AttitudeToPlayer.TotalNumGameTicksPlayerHasBeenWatchingMe;
	archive >> AttitudeToPlayer.HowNicePlayerHasBeenToMe;
	if (MindVersion >= CREATURE_MIND_VERSION_PERCEIVED_PLAYER_DESIRES)
	{
		for (i = 0; i < NUM_CREATURE_DESIRES; i++)
		{
			archive >> AttitudeToPlayer.PerceivedPlayerDesires.Desires[i];
		}
		for (i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			archive >> AttitudeToPlayer.PerceivedPlayerDesires.TownDesires[i];
		}
	}
	ActionsKnownAbout.Load(archive);
	if (MindVersion >= CREATURE_MIND_VERSION_AVOID_OWN_PLAYERS_THINGS)
	{
		archive >> (int&)AvoidOwnPlayersThingsWhenAngry;
	}
	AvoidOwnPlayersThingsWhenAngry = true;
	if (MindVersion >= CREATURE_MIND_VERSION_ALIGNMENT)
	{
		float alignment;
		archive >> alignment;
		creature.Get()->ReceiveSpell->SetAlignmentMentalLoaded(alignment);
	}
	else
	{
		unsigned long numAlignments;
		archive >> numAlignments;
		for (i = 0; i < numAlignments; i++)
		{
			float alignment;
			archive >> alignment;
		}
		creature.Get()->GetAlignment()->Value = 0.0f;
	}
	archive >> (unsigned long&)creature.Get()->GameTurnsInDevelopmentPhase;
	archive >> (long&)creature.Get()->DevelopmentPhase;
	creature.Get()->physical->LoadBody(archive);
	creature.Get()->Update3DCreatureFromAttributes();
	if (MindVersion >= CREATURE_MIND_VERSION_MUSIC_MOOD)
	{
#ifdef VERSION_BW1W100
		MusicMoodController::ReadDatabase(&archive);
#else
		MusicMoodController::ReadDatabase(&archive, creature.Get()->GetPlayer() == GGame::g_game->MyPlayer());
#endif
	}
	else
	{
#ifdef VERSION_BW1W100
		MusicMoodController::ReadDatabase(NULL);
#else
		MusicMoodController::ReadDatabase(NULL, false);
#endif
	}
	if (MindVersion >= CREATURE_MIND_VERSION_DIRECT_CONTROL)
	{
		archive >> (int&)creature.Get()->IsShowingDevelopmentHelpScript;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_LEASH_ENABLED)
	{
		for (i = 0; i < ARRAY_SIZE(creature.Get()->LeashEnabled); i++)
		{
			archive >> (int&)creature.Get()->LeashEnabled[i];
		}
	}
	if (MindVersion >= CREATURE_MIND_VERSION_TATTOOS)
	{
		for (i = 0; i < ARRAY_SIZE(creature.Get()->Tattoos); i++)
		{
			archive >> (unsigned long&)creature.Get()->Tattoos[i];
		}
		unsigned long tattooSize;
		archive >> tattooSize;
		if (tattooSize != 0)
		{
			creature.Get()->TattooData = (uint32_t*)LH3DMem::Alloc(tattooSize);
			*creature.Get()->TattooData = tattooSize;
			for (i = 0; i < *creature.Get()->TattooData; i++)
			{
				archive >> ((char*)creature.Get()->TattooData)[i];
			}
		}
		else
		{
			creature.Get()->TattooData = NULL;
		}
	}
	if (creature.Get()->GetPlayer() != NULL)
	{
		PlayerSymbol::RebuildLocalTattoo(NULL, creature.Get(), creature.Get()->GetPlayer()->GetPlayerNumber(), 0, NULL);
		creature.Get()->GetCreature3D()->MorphTexture();
	}
	if (MindVersion >= CREATURE_MIND_VERSION_HELD_OBJECT_COUNTS)
	{
		for (i = 0; i < OBJECT_TYPE_LAST; i++)
		{
			archive >> (unsigned long&)learning.HeldObjectActionCounts[i];
			archive >> (unsigned long&)learning.ObjectEatenCounts[i];
			if (MindVersion >= CREATURE_MIND_VERSION_OBJECT_COUNTS)
			{
				archive >> (unsigned long&)learning.ObjectEatenNoFoodCounts[i];
			}
		}
	}
	if (MindVersion >= CREATURE_MIND_VERSION_FIGHT_HEALTH)
	{
#ifdef VERSION_BW1WCI
		float fightHealth;
		archive >> fightHealth;
#else
		archive >> creature.Get()->GetCreature3D()->FightHealth;
#endif
	}
	if (MindVersion >= CREATURE_MIND_VERSION_LESSON_FEEDBACK)
	{
		archive >> learning.FightStyle;
	}
#ifndef VERSION_BW1W100
	if (MindVersion >= CREATURE_MIND_VERSION_CONFINEMENT)
	{
		archive >> (int&)creature.Get()->ConfinedToObject;
		archive >> (long&)creature.Get()->ConfinementPlayerNumber;
	}
#endif // VERSION_BW1W100
#ifdef VERSION_BW1WCI
	if (MindVersion < CREATURE_MIND_VERSION_BODY_FLAGS_HEADER)
	{
		creature.Get()->ConfinedToObject = false;
		creature.Get()->ConfinementPlayerNumber = -1;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_FOLLOW_MASTER)
	{
		archive >> creature.Get()->FollowMaster;
		archive >> creature.Get()->DistanceFromHome;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_SPELL_FLAGS)
	{
		bool32_t spellActive;
		archive >> spellActive;
		archive >> spellActive;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_NAVIGATION)
	{
		archive >> creature.Get()->Navigation;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_CAN_LEARN)
	{
		archive >> creature.Get()->CanDrop;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_DUMB)
	{
		archive >> creature.Get()->Dumb;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_BODY_FLAGS)
	{
		archive >> (char&)creature.Get()->BodyFlags;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_RIGHT_HAND_ONLY)
	{
		archive >> creature.Get()->RightHandOnly;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_FAST_SPELL_TURN)
	{
		archive >> (unsigned long&)creature.Get()->GameTurnLastCastFastSpell;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_SMALL_BELIEF_POOLS)
	{
		archive >> (int&)UsesSmallBeliefPools;
	}
	if (MindVersion >= CREATURE_MIND_VERSION_LIFE)
	{
		float life;
		archive >> life;
		creature.Get()->SetLife(life);
	}
#endif
}

void CreatureActionsKnownAbout::Save(Archive& archive)
{
	for (int type = 0; type < CREATURE_ACTION_LEARNING_TYPE_LAST; type++)
	{
		archive << (unsigned long)ActionsKnown[type].count;
		for (LHLinkedNode<CreatureActionKnownAbout*>* node = ActionsKnown[type].GetStart(); node != NULL;
		     node = node->next.Get())
		{
			archive << node->payload->Action;
		}
	}
}

void CreatureActionsKnownAbout::Load(Archive& archive)
{
	for (int type = 0; type < CREATURE_ACTION_LEARNING_TYPE_LAST; type++)
	{
		unsigned long numActions;
		archive >> numActions;
		for (unsigned long i = 0; i < numActions; i++)
		{
			CreatureActionKnownAbout* action = NEW(1264) CreatureActionKnownAbout();
			archive >> action->Action;
			if (MindVersion < CREATURE_MIND_VERSION_ACTIONS_KNOWN_ABOUT)
			{
				unsigned long unused;
				archive >> unused;
			}
			if (!KnowsAction((CREATURE_ACTION_LEARNING_TYPE)type, action->Action))
			{
				ActionsKnown[type].AddToLast(action);
			}
		}
	}
}

void CreatureBelief::Save(Archive& archive)
{
	archive << (int)GetType();
	archive << (unsigned long)Pos.WholeX();
	archive << (unsigned long)Pos.WholeZ();
	archive << (unsigned long)GetNumAttributes();
	for (unsigned long i = 0; i < GetNumAttributes(); i++)
	{
		archive << (unsigned long)GetNthAttribute(i)->Value;
	}
}

void CreatureBelief::Load(Archive& archive)
{
	unsigned long x;
	unsigned long z;
	unsigned long numAttributes;
	archive >> x;
	archive >> z;
	Pos.SetWholeX(x);
	Pos.SetWholeZ(z);
	archive >> numAttributes;
	for (unsigned long i = 0; i < numAttributes; i++)
	{
		archive >> (unsigned long&)GetNthAttribute(i)->Value;
	}
}

void CreaturePhysical::SaveBody(Archive& archive)
{
	float height = creature->ReceiveSpell->GetPhysicalHeightToMentalSave();
	float strength = creature->ReceiveSpell->GetPhysicalStrengthToMentalSave();
#ifndef VERSION_BW1W100
	if (creature->GetPlayer() == GGame::g_game->MyPlayer() && GGame::g_game->script->IsScriptRunning("CreatureCurse"))
	{
		height = GGame::g_game->script->GetGlobalVariableValue("OriginalSizeOfMyCreature") * CREATURE_HEIGHT_TO_SIZE;
		strength = GGame::g_game->script->GetGlobalVariableValue("OriginalStrengthOfMyCreature");
	}
#endif
	archive << (unsigned long)NumGameTicksAlive;
	archive << (unsigned long)Age;
	archive << strength;
	archive << Fatness;
	archive << PreviousFatness;
	archive << Energy;
	archive << Itchiness;
	archive << Angle;
	archive << AmountOfPoo;
	archive << Exhaustion;
	archive << Dehydration;
	archive << KnackeredSpeedInMetres;
	archive << DefaultSpeedInMetres;
	archive << RunningSpeedInMetres;
	archive << EnvMapped;
	archive << height;
	Creature3d->SaveDamage(archive);
}

void CreaturePhysical::LoadBody(Archive& archive)
{
	float strength;
	float height;
	archive >> (unsigned long&)NumGameTicksAlive;
	archive >> (unsigned long&)Age;
	archive >> strength;
	archive >> Fatness;
	archive >> PreviousFatness;
	if (MindVersion < CREATURE_MIND_VERSION_BODY_AGE)
	{
		float unused;
		archive >> unused;
	}
	archive >> Energy;
	if (MindVersion >= CREATURE_MIND_VERSION_DESIRE_SOURCE_THRESHOLDS)
	{
		archive >> Itchiness;
	}
	archive >> Angle;
	archive >> AmountOfPoo;
	archive >> Exhaustion;
	archive >> Dehydration;
	archive >> KnackeredSpeedInMetres;
	archive >> DefaultSpeedInMetres;
	archive >> RunningSpeedInMetres;
	if (MindVersion >= CREATURE_MIND_VERSION_ENV_MAPPED)
	{
		int envMapped;
		archive >> envMapped;
		SetEnvMapped(envMapped);
		if (MindVersion >= CREATURE_MIND_VERSION_ENV_MAPPED)
		{
			archive >> height;
		}
	}
	creature->ReceiveSpell->SetPhysicalHeightMentalLoaded(height);
	creature->ReceiveSpell->SetPhysicalStrengthMentalLoaded(strength);
	Creature3d->SetSize(Size);
	Creature3d->LoadDamage(archive);
	creature->Update3DCreatureFromAttributes();
	Creature3d->MorphTexture();
	Creature3d->UpdateMorphing();
}

void DecisionTreeCollection::Save(Archive& archive)
{
	archive << (int)NUM_CREATURE_DESIRES;
	for (int desire = 0; desire < NUM_CREATURE_DESIRES; desire++)
	{
		agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire]->Save(archive);
		agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire]->Save(archive);
	}
}

void DecisionTreeCollection::Load(Archive& archive)
{
	CleanUp();
	long numDesires;
	archive >> numDesires;
	for (long desire = 0; desire < numDesires; desire++)
	{
		agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire]->Load(archive);
		agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire]->Load(archive);
	}
}

void CreatureActionOpinions::Save(Archive& archive)
{
	archive << (int)NUM_CREATURE_ACTIONS;
	for (int action = 0; action < NUM_CREATURE_ACTIONS; action++)
	{
		archive << entries[action];
	}
}

void CreatureActionOpinions::Load(Archive& archive)
{
	unsigned long numActions;
	archive >> numActions;
	for (unsigned long action = 0; action < numActions; action++)
	{
		archive >> entries[action];
	}
}

void DecisionTreeAgenda::Save(Archive& archive)
{
	archive << (long)TreeType;
	archive << (long)Desire;
	archive << (long)Action;
	SaveExamples(archive);
}

void DecisionTreeAgenda::Load(Archive& archive)
{
	archive >> (long&)TreeType;
	archive >> (long&)Desire;
	archive >> (long&)Action;
	LoadExamples(archive);
	ConstructBestTreeForExamples();
}

void DecisionTreeAgenda::SaveExamples(Archive& archive)
{
	archive << (unsigned long)Examples.count;
	for (LHLinkedNode<CreatureLearningEpisode*>* node = Examples.GetStart(); node != NULL; node = node->next.Get())
	{
		CreatureLearningEpisode* episode = node->payload;
		archive << (int)episode->Context->Type;
		archive << (int)episode->Context->Goal;
		archive << (int)episode->Context->Action;
		episode->Context->Belief->Save(archive);
		archive << episode->Feedback;
	}
}

void DecisionTreeAgenda::LoadExamples(Archive& archive)
{
	unsigned long numExamples;
	archive >> numExamples;
	for (unsigned long i = 0; i < numExamples; i++)
	{
		CreatureLearningEpisode* episode = NEW(1484) CreatureLearningEpisode();
		CreatureLearningContext* context = NEW(1486) CreatureLearningContext();
		int                      type;
		int                      beliefType;
		archive >> type;
		archive >> (int&)context->Goal;
		archive >> (int&)context->Action;
		archive >> beliefType;
		context->Belief = CreateBelief((CREATURE_BELIEF_TYPE)beliefType);
		context->Belief->Load(archive);
		episode->Context = context;
		archive >> episode->Feedback;
		if (Examples.count < DECISION_TREE_MAX_EXAMPLES)
		{
			Examples.AddToLast(episode);
		}
		else
		{
			delete episode;
		}
	}
}
