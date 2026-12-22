#ifdef VERSION_BW1WCI
#include "MaxFloat.h"
#endif
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureDirectControl.h"

#include "ColourConstants.h" /* For White */

#include <chlasm/CreatureSpec.h> /* For C_CONCURRENT_NOD */

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#include "Audio.h"
#include "BigForest.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureLeashSettings.h"
#include "GameInfo.h"
#include "Rand.h"
#include "Utils.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "CreaturePhysical.h"
#include "FishFarm.h"
#include "Game.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "LeashStatus.h"
#include "CreaturePlan.h"
#include "Object.h"
#include "SubArgument.h"
#ifdef VERSION_BW1WCI
#include "Field.h"
#include "MagicTeleport.h"
#include "MobileStaticInfo.h"
#include "Player.h"
#include "Reaction.h"
#include "RoutePlan.h"
#include "Town.h"
#endif

#define COMMAND_QUEUE_LIMIT              5
#define FORCE_ACT_MAX_EXHAUSTION         1.0f
#define FORCE_ACT_MAX_ENERGY             1.0f
#define FORCE_ACT_THROW_REACH_IN_HEIGHTS 8.0f
#define FORCE_ACT_MAX_REACH              8.0f
#define FORCE_ACT_PUT_DOWN_DISTANCE      5.0f
#define FORCE_ACT_MIN_TIREDNESS          0.1f
#define FORCE_ACT_SLEEP_DISTANCE         12.0f
#define FORCE_ACT_HELP_DISTANCE          40.0f
#define FORCE_ACT_DISCARD_ARGUMENT       0x61
#ifdef VERSION_BW1WCI
#define FORCE_ACT_DEAD_MIN_LEVEL      0.01f
#define FORCE_ACT_DEAD_MAX_EXHAUSTION 0.99f
#define FORCE_ACT_WATER_SPELL_LEARNT  0.7

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 520 ? 163 : 187))
#endif

static int Unused = 0;

uint32_t Creature::FightThisToObject(GInterfaceStatus* status, Object* object)
{
	return ForceActOnObject(object);
}

bool32_t Creature::ForceActOnObject(Object* object)
{
#ifdef VERSION_BW1WCI
	if (mind->agenda.CurrentPlan.creature_action == CREATURE_DEAD &&
	    (GetLife() < FORCE_ACT_DEAD_MIN_LEVEL || physical->GetEnergy() < FORCE_ACT_DEAD_MIN_LEVEL ||
	     physical->GetExhaustion() > FORCE_ACT_DEAD_MAX_EXHAUSTION))
	{
		return true;
	}
	if (Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT)
	{
		return true;
	}
#endif
	if (!mind->debug.IsProcessing)
	{
		return true;
	}
	mind->agenda.MimicState.Mimicking = false;
	if (!IsLeashWorking() || (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING))
	{
		return true;
	}
	if (FightStarted && !IsFighting())
	{
		return true;
	}
	if (GetLife() <= 0.0f || physical->GetExhaustion() >= FORCE_ACT_MAX_EXHAUSTION)
	{
		return true;
	}
#ifdef VERSION_BW1WCI
	Fainted = false;
#endif
	if (dynamic_cast<BigForest*>(object))
	{
		return ForceActOnMapCoord(object->Pos);
	}
#ifdef VERSION_BW1WCI
	if (object->IsField())
	{
		Field* field = dynamic_cast<Field*>(object);
		if (field)
		{
			GInterfaceStatus* leashStatus = GetInterfaceStatusLeashOn();
			if (leashStatus && leashStatus->LeashStatus->LeashType == LEASH_TYPE_GOOD &&
			    mind->learning.NumTimesMagicActionSeen[MAGIC_TYPE_WATER] /
			            NumTimesMagicActionMustBeSeenBeforeItIsLearnt(MAGIC_TYPE_WATER) >
			        FORCE_ACT_WATER_SPELL_LEARNT)
			{
				CreatureBelief* belief = mind->AddBeliefAboutObject(this, field);
				Town*           town = Pos.GetNearestTown(MaxFloat);
				if (town)
				{
					CreatureBelief* townBelief = mind->AddBeliefAboutObject(this, town);
					ForceActivityAndForceAction(CREATURE_DESIRE_COMPASSION, townBelief, CREATURE_WATER_FIELD, belief,
					                            NULL, true, true);
					mind->agenda.CommandState.Commanded = true;
					return true;
				}
			}
			CreatureBelief* fieldBelief = mind->AddBeliefAboutObject(this, field);
			ForceActivityAndForceAction(CREATURE_DESIRE_HUNGER, NULL, CREATURE_EAT_FROM_FIELD, fieldBelief, NULL, true,
			                            true);
			mind->agenda.CommandState.Commanded = true;
			return true;
		}
	}
#endif
	if (dynamic_cast<FishFarm*>(object) && mind->desires.IsActivated(CREATURE_DESIRE_HUNGER))
	{
		CreatureMental* mental = mind;
		if (mental->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL,
		                                          CREATURE_ACTION_KNOWN_ABOUT_FISH) &&
		    physical->GetEnergy() < FORCE_ACT_MAX_ENERGY)
		{
			LHPoint point = object->Pos.GetLHPoint();
			HelpState.TutorialShown[CREATURE_TUTORIAL_DRINK] = true;
			ForceActivityAndForceAction(CREATURE_DESIRE_HUNGER, NULL, CREATURE_FISH_AND_EAT,
			                            mind->GetBeliefAboutObject(this), NULL, true, true);
			mind->agenda.SubActionAgenda.SubActions[0].Point = point;
			mind->agenda.CommandState.Commanded = true;
			if (mind->agenda.CurrentPlan.IsValid())
			{
				SendCandidateHelpScript(CREATURE_HELP_TYPE_CURRENT_DESIRE, mind->agenda.CurrentPlan.CreatureDesire,
				                        mind->agenda.CurrentPlan.ObjectToActOn->GetPointer(), &mind->agenda.Destination,
				                        0);
			}
			LastCreatureTargetPosSet(object);
			GoingBackToConfinedArea = true;
			return true;
		}
	}
	if (object->CastOneOffSpellSeed())
	{
		mind->agenda.ForcedActionFunction = &Creature::ActOnObjectInHand;
	}
#ifdef VERSION_BW1WCI
	if (object->IsToyBall(this))
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_TO_PLAY, NULL, CREATURE_KICK_BALL_AROUND,
		                            mind->GetBeliefAboutObject(object), NULL, true, true);
		mind->agenda.CommandState.Commanded = true;
		return true;
	}
#endif
	LH3DCreature*     creature3d = physical->Creature3d;
	GInterfaceStatus* leashStatus = GetInterfaceStatusLeashOn();
	if (leashStatus == GGame::g_game->MyInterfaceStatus())
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
		options.SampleNumber = LH_SAMPLE_G_ACKNOWLEDGECOMMAND;
		options.AttachedObject = NULL;
		options.Positional = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	creature3d->PlayASoundEffect(SOUND_ACTION_ACKNOWLEDGE, 0, false);
	creature3d->StartConcurrentAction(C_CONCURRENT_NOD);
	mind->AttitudeToPlayer.TicksSinceInteraction = 0;
	CreatureBelief* belief = mind->AddBeliefAboutObject(this, object);
	CreatureBelief* activity = AddBeliefAboutAssociatedObject(belief);
	CreaturePlan    plan;
	bool32_t        forced = false;
	if (mind->agenda.CommandState.Commanded)
	{
		forced = true;
	}
	mind->agenda.Clear();
	FinishActionUnsuccessfully(NULL, false, true);
	creature3d->EndAnyAnimsRapidly();
	if (physical->GetObjectCarried())
	{
		CreatureBelief* carried = mind->GetBeliefAboutObject(physical->GetObjectCarried());
#ifdef VERSION_BW1WCI
		GInterfaceStatus* carryLeashStatus = GetInterfaceStatusLeashOn();
		if (carryLeashStatus)
		{
			MobileStatic* mobileStatic = dynamic_cast<MobileStatic*>(object);
			if (mobileStatic && ((const GMobileStaticInfo*)mobileStatic->info)->BaseOnlyType == MOBILE_STATIC_INFO_EGG)
			{
				ForceActivityAndForceAction(CREATURE_DESIRE_TO_PLAY, NULL, CREATURE_HURL_OBJECT_IN_HAND, belief, NULL,
				                            true, true);
				mind->agenda.CommandState.Commanded = true;
			}
			if (carryLeashStatus->LeashStatus->LeashType == LEASH_TYPE_EVIL)
			{
				ForceActivityAndForceAction(CREATURE_DESIRE_TO_PLAY, NULL, CREATURE_HURL_OBJECT_IN_HAND, belief, NULL,
				                            true, true);
				mind->agenda.CommandState.Commanded = true;
			}
		}
		else
#endif
			if (mind->FindSomethingToDoOnObjectUsingObject(activity, belief, carried, plan))
		{
			ConstructCurrentPlanFromPlan(plan, true);
		}
		else if (mind->FindSomethingToDoOnParticularObject(activity, belief, plan))
		{
			ConstructCurrentPlanFromPlan(plan, true);
		}
		else
		{
			ForceExamineObject(belief);
		}
	}
	else if (dynamic_cast<Object*>(belief->Pointer)->CanBePickedUpByCreature(this))
	{
		ForceExamineObject(belief);
	}
	else if (mind->FindSomethingToDoOnParticularObject(activity, belief, plan))
	{
		ConstructCurrentPlanFromPlan(plan, true);
	}
	else
	{
		ForceExamineObject(belief);
	}
	if (forced)
	{
		creature3d->SetRequiredSpeed(GetInfo()->RunSpeed);
	}
	if (mind->agenda.CurrentPlan.IsValid())
	{
		SendCandidateHelpScript(CREATURE_HELP_TYPE_CURRENT_DESIRE, mind->agenda.CurrentPlan.CreatureDesire,
		                        mind->agenda.CurrentPlan.ObjectToActOn->GetPointer(), &mind->agenda.Destination, 0);
		mind->agenda.CommandState.Commanded = true;
		LastCreatureTargetPosSet(object);
		LearnLessonFromLeashInstruction(object);
	}
	return true;
}

uint32_t Creature::SelectFightThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords)
{
	LH3DCreature* creature3d = physical->Creature3d;
	if (!IsFighting())
	{
		return 0;
	}
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	creature3d->FightClickGround(point, true);
	return 1;
}

uint32_t Creature::ApplyFightThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords)
{
	LH3DCreature* creature3d = physical->Creature3d;
	if (!IsFighting())
	{
		return 0;
	}
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	creature3d->FightClickGround(point, false);
	return 1;
}

bool32_t Creature::ForceActOnMapCoord(const MapCoords& coords)
{
#ifdef VERSION_BW1WCI
	if (mind->agenda.CurrentPlan.creature_action == CREATURE_DEAD &&
	    (GetLife() < FORCE_ACT_DEAD_MIN_LEVEL || physical->GetEnergy() < FORCE_ACT_DEAD_MIN_LEVEL ||
	     physical->GetExhaustion() > FORCE_ACT_DEAD_MAX_EXHAUSTION))
	{
		return true;
	}
#endif
	if (!mind->debug.IsProcessing)
	{
		return true;
	}
	MapCoords pos = coords;
	mind->agenda.MimicState.Mimicking = false;
#ifdef VERSION_BW1WCI
	if (Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT)
#else
	if ((Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) && !CreatureLeashSettings::LeashOverridesScript)
#endif
	{
		return true;
	}
	if (!IsLeashWorking() || (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING))
	{
		return true;
	}
	if (GetLife() <= 0.0f || physical->GetExhaustion() >= FORCE_ACT_MAX_EXHAUSTION)
	{
		return true;
	}
#ifdef VERSION_BW1WCI
	Fainted = false;
	uint32_t       island = LandAvoid[Pos.MapZ() * LAND_MAP_SIZE + Pos.MapX()].Island;
	uint32_t       destIsland = LandAvoid[coords.MapZ() * LAND_MAP_SIZE + coords.MapX()].Island;
	MagicTeleport* nearTeleport = NULL;
	MagicTeleport* farTeleport = NULL;
	float          nearest = MaxFloat;
	if (island != destIsland && GetPlayer())
	{
		LHListHead<MagicTeleport>& teleports = GetPlayer()->teleports;
		FOREACH_LH_LIST_HEAD_SAFE(MagicTeleport, teleport, teleports)
		{
			if (teleport->IsAvailable() == true)
			{
				uint32_t teleportIsland = LandAvoid[teleport->Pos.MapZ() * LAND_MAP_SIZE + teleport->Pos.MapX()].Island;
				if (teleportIsland == island)
				{
					float distance = (teleport->Pos.GetLHPoint() - Pos.GetLHPoint()).GetNorme();
					if (distance < nearest)
					{
						nearest = distance;
						nearTeleport = teleport;
					}
				}
				else if (teleportIsland == destIsland)
				{
					farTeleport = teleport;
				}
			}
		}
		if (nearTeleport && farTeleport)
		{
			DestPosBeforeTeleport = DestPos = coords;
			nearTeleport->AddLivingMapCoordsPair(this, coords);
			CreatureBelief* belief = mind->AddBeliefAboutObject(this, nearTeleport);
			ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_GO_TO_TELEPORT, belief, NULL, false,
			                            true);
			mind->agenda.CommandState.Commanded = true;
			mind->agenda.CommandState.ControlledByTeleport = true;
			ReactionObject = nearTeleport;
			Reaction* reaction = Reaction::GetReactionInitiatedByObject(nearTeleport);
			AddReaction(reaction, VILLAGER_STATE_INVALID_STATE);
			return true;
		}
	}
	if (physical->GetObjectCarried() && CanDrop)
#else
	if (physical->GetObjectCarried())
#endif
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
		mind->agenda.Destination = coords;
		ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, CREATURE_MOVE_TO_POS,
		                            mind->GetBeliefAboutObject(this), NULL, true, true);
		mind->agenda.CommandState.Commanded = true;
		mind->agenda.SubActionAgenda.ClearSubActionAgenda();
		GoingBackToConfinedArea = true;
		LastCreatureTargetPosSet(pos);
		GInterfaceStatus* leashStatus = GetInterfaceStatusLeashOn();
		if ((leashStatus != NULL && leashStatus->LeashStatus->LeashType == LEASH_TYPE_EVIL) ||
		    !GetCreature3D()->IsDestinationValid(&point))
		{
			mind->agenda.SubActionAgenda.AddSubAction(
				CREATURE_SUB_STATE_ACTIONS_MOVE_TO_THROW_AT_POS,
				NEW(314) SubArgumentPointAndFloat(point, GetHeight() * FORCE_ACT_THROW_REACH_IN_HEIGHTS),
				&Creature::LookWhileGoingTowardsPoint, NULL);
			mind->agenda.SubActionAgenda.AddMainSubAction(CREATURE_SUB_STATE_ACTIONS_THROW_AT_POS,
			                                              NEW(315) SubArgumentPoint(point), NULL, NULL);
			if (leashStatus == GGame::g_game->MyInterfaceStatus())
			{
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
				options.SampleNumber = LH_SAMPLE_G_ACKNOWLEDGECOMMAND;
				options.AttachedObject = NULL;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
			}
			LH3DCreature* creature3d = physical->Creature3d;
			creature3d->PlayASoundEffect(SOUND_ACTION_ACKNOWLEDGE, 0, false);
			creature3d->StartConcurrentAction(C_CONCURRENT_NOD);
			return true;
		}
		else
		{
			mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
			                                          NEW(333) SubArgumentPointAndFloat(point, GetHeight()),
			                                          &Creature::LookWhileGoingTowardsPoint, NULL);
			mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_DISCARD,
			                                          NEW(334) SubArgumentInteger(FORCE_ACT_DISCARD_ARGUMENT), NULL,
			                                          NULL);
			if (leashStatus == GGame::g_game->MyInterfaceStatus())
			{
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
				options.SampleNumber = LH_SAMPLE_G_ACKNOWLEDGECOMMAND;
				options.AttachedObject = NULL;
				options.Positional = false;
				GGlobal::Global.audio->PlaySoundEffect(&options);
			}
			LH3DCreature* creature3d = physical->Creature3d;
			creature3d->PlayASoundEffect(SOUND_ACTION_ACKNOWLEDGE, 0, false);
			creature3d->StartConcurrentAction(C_CONCURRENT_NOD);
			return true;
		}
	}
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (!GetCreature3D()->IsDestinationValid(&point))
	{
		LHPoint validPoint;
		LH3DCreature::SpiralCheckForValidPoint(&point, &validPoint);
		if (!GetCreature3D()->IsDestinationValid(&validPoint))
		{
			SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
			                        CREATURE_FAILURE_EXPLANATION_ROUTE_INACCESSIBLE, NULL, NULL, 0);
			return true;
		}
		point = validPoint;
		validPoint.y = LH3DIsland::GetAltitude(validPoint);
		GLandscape::ConvertLHPointToMapCoord(validPoint, pos);
	}
	LH3DCreature* creature3d = physical->Creature3d;
	if (!IsFighting() && FightStarted)
	{
		return true;
	}
	mind->AttitudeToPlayer.TicksSinceInteraction = 0;
	bool32_t stopAction = true;
	if (mind->agenda.CommandState.Commanded &&
	    mind->agenda.SubActionAgenda.SubActions[mind->agenda.SubActionAgenda.CurrentSubAction].Action ==
	        CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS)
	{
		stopAction = false;
	}
	else
	{
		creature3d->EndAnyAnimsRapidly();
	}
	if (GetInterfaceStatusLeashOn() == GGame::g_game->MyInterfaceStatus())
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
		options.SampleNumber = LH_SAMPLE_G_ACKNOWLEDGECOMMAND;
		options.AttachedObject = NULL;
		options.Positional = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	creature3d->PlayASoundEffect(SOUND_ACTION_ACKNOWLEDGE, 0, false);
	creature3d->StartConcurrentAction(C_CONCURRENT_NOD);
	if (GUtils::GetDistanceInMetres(&Pos, &coords) < FORCE_ACT_PUT_DOWN_DISTANCE && physical->GetObjectCarried())
	{
		HelpState.TutorialShown[CREATURE_TUTORIAL_DROP] = true;
		ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, CREATURE_PUT_DOWN,
		                            mind->GetBeliefAboutObject(this), NULL, true, stopAction);
		mind->agenda.CommandState.Commanded = true;
		if (mind->agenda.CurrentPlan.IsValid())
		{
			SendCandidateHelpScript(CREATURE_HELP_TYPE_CURRENT_DESIRE, mind->agenda.CurrentPlan.CreatureDesire,
			                        mind->agenda.CurrentPlan.ObjectToActOn->GetPointer(), &mind->agenda.Destination, 0);
		}
		LastCreatureTargetPosSet(pos);
		GoingBackToConfinedArea = true;
		return true;
	}
	if (coords.IsWater())
	{
		LHPoint creaturePoint;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, creaturePoint);
		LHPoint destPoint;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, destPoint);
		if (physical->GetObjectCarried() && mind->desires.IsActivated(CREATURE_DESIRE_TO_PLAY))
		{
			ForceActivityAndForceAction(
				CREATURE_DESIRE_TO_PLAY, mind->GetBeliefAboutObject(this), CREATURE_THROW_IN_THE_SEA,
				mind->GetBeliefAboutObject(physical->GetObjectCarried()), NULL, true, stopAction);
			mind->agenda.SubActionAgenda.SubActions[1].Point = creaturePoint;
			mind->agenda.SubActionAgenda.SubActions[2].Point = destPoint;
			mind->agenda.CommandState.Commanded = true;
		}
		else if (mind->desires.IsActivated(CREATURE_DESIRE_FOR_WATER) && physical->GetDehydration() > 0.0f)
		{
			HelpState.TutorialShown[CREATURE_TUTORIAL_DRINK] = true;
			ForceActivityAndForceAction(CREATURE_DESIRE_FOR_WATER, NULL, CREATURE_DRINK_FROM_THE_SEA,
			                            mind->GetBeliefAboutObject(this), NULL, true, stopAction);
			mind->agenda.SubActionAgenda.SubActions[0].Point = destPoint;
			mind->agenda.CommandState.Commanded = true;
		}
		else
		{
			ForceActivityAndForceAction(CREATURE_DESIRE_FOR_WATER, NULL, CREATURE_LOOK_AT_REFLECTION,
			                            mind->GetBeliefAboutObject(this), NULL, true, stopAction);
			mind->agenda.SubActionAgenda.SubActions[0].Point = destPoint;
			mind->agenda.CommandState.Commanded = true;
		}
#ifdef VERSION_BW1WCI
		if (mind->agenda.CurrentPlan.IsValid() && mind->agenda.CurrentPlan.CreatureDesire != CREATURE_DESIRE_FOR_WATER)
#else
		if (mind->agenda.CurrentPlan.IsValid())
#endif
		{
			SendCandidateHelpScript(CREATURE_HELP_TYPE_CURRENT_DESIRE, mind->agenda.CurrentPlan.CreatureDesire,
			                        mind->agenda.CurrentPlan.ObjectToActOn->GetPointer(), &mind->agenda.Destination, 0);
		}
		LastCreatureTargetPosSet(pos);
		GoingBackToConfinedArea = true;
		return true;
	}
#ifdef VERSION_BW1WCI
	Object* object = coords.FindType(OBJECT_TYPE_ABODE, NULL);
	if (object && object->IsField())
	{
		GInterfaceStatus* leashStatus = GetInterfaceStatusLeashOn();
		if (leashStatus && leashStatus->LeashStatus->LeashType == LEASH_TYPE_GOOD &&
		    mind->learning.NumTimesMagicActionSeen[MAGIC_TYPE_WATER] /
		            NumTimesMagicActionMustBeSeenBeforeItIsLearnt(MAGIC_TYPE_WATER) >
		        FORCE_ACT_WATER_SPELL_LEARNT)
		{
			CreatureBelief* belief = mind->AddBeliefAboutObject(this, object);
			Town*           town = Pos.GetNearestTown(MaxFloat);
			if (town)
			{
				CreatureBelief* townBelief = mind->AddBeliefAboutObject(this, town);
				ForceActivityAndForceAction(CREATURE_DESIRE_COMPASSION, townBelief, CREATURE_WATER_FIELD, belief, NULL,
				                            true, true);
				mind->agenda.CommandState.Commanded = true;
				LastCreatureTargetPosSet(pos);
				return true;
			}
		}
		CreatureBelief* fieldBelief = mind->AddBeliefAboutObject(this, object);
		ForceActivityAndForceAction(CREATURE_DESIRE_HUNGER, NULL, CREATURE_EAT_FROM_FIELD, fieldBelief, NULL, true,
		                            true);
		mind->agenda.CommandState.Commanded = true;
		LastCreatureTargetPosSet(pos);
		return true;
	}
#else
	Object* object = coords.FindType(OBJECT_TYPE_FIELD, NULL);
	if (object)
	{
		LastCreatureTargetPosSet(pos);
		return ForceActOnObject(object);
	}
#endif
	if (GetPlayer() && GetPlayer()->GetCitadel() && physical->GetExhaustion() > FORCE_ACT_MIN_TIREDNESS &&
	    mind->agenda.CurrentPlan.creature_action != CREATURE_SLEEP &&
	    GUtils::GetDistanceInMetres(&HomePos, &coords) < FORCE_ACT_SLEEP_DISTANCE)
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_TIREDNESS, NULL, CREATURE_SLEEP, mind->GetBeliefAboutObject(this),
		                            NULL, true, stopAction);
		mind->agenda.CommandState.Commanded = true;
		LastCreatureTargetPosSet(pos);
		GoingBackToConfinedArea = true;
		return true;
	}
	bool32_t forced = false;
	if (mind->agenda.CommandState.Commanded)
	{
		forced = true;
		HelpState.TutorialShown[CREATURE_TUTORIAL_RUN] = true;
	}
	mind->agenda.Destination = coords;
	ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, CREATURE_MOVE_TO_POS,
	                            mind->GetBeliefAboutObject(this), NULL, true, stopAction);
	mind->agenda.CommandState.Commanded = true;
	mind->agenda.SubActionAgenda.ClearSubActionAgenda();
	GoingBackToConfinedArea = true;
	float reach = GetHeight();
	if (reach > FORCE_ACT_MAX_REACH)
	{
		reach = FORCE_ACT_MAX_REACH;
	}
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
	                                          NEW(520) SubArgumentPointAndFloat(point, reach),
	                                          &Creature::LookWhileGoingTowardsPoint, NULL);
	if (forced)
	{
		creature3d->SetRequiredSpeed(GetInfo()->RunSpeed);
		mind->agenda.SubActionAgenda.AddSubAction(
			CREATURE_SUB_STATE_ACTIONS_WAIT,
			NEW(525) SubArgumentInteger(
				GGameInfo::Info.ConvertRealWorldSecondsToGameTicks((GAME_FLOAT_RAND(525, 3.0f)) + 2.0f)),
			NULL, NULL);
	}
	if (mind->agenda.CurrentPlan.ObjectToActOn &&
	    GUtils::GetDistanceInMetres(mind->agenda.Destination, Pos) > FORCE_ACT_HELP_DISTANCE)
	{
		SendCandidateHelpScript(CREATURE_HELP_TYPE_CURRENT_DESIRE, mind->agenda.CurrentPlan.CreatureDesire,
		                        mind->agenda.CurrentPlan.ObjectToActOn->GetPointer(), &mind->agenda.Destination, 0);
	}
	LastCreatureTargetPosSet(pos);
	return true;
}

#ifdef VERSION_BW1WCI
void Creature::ForceGoToMapCoords(const MapCoords& coords, float speed)
#else
void Creature::ForceGoToMapCoords(const MapCoords& coords)
#endif
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	mind->agenda.Destination = coords;
	GetCreature3D()->EndAnyActions(false, true);
	ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, CREATURE_MOVE_TO_POS,
	                            mind->GetBeliefAboutObject(this), NULL, true, false);
	mind->agenda.CommandState.Commanded = true;
	mind->agenda.SubActionAgenda.ClearSubActionAgenda();
	GoingBackToConfinedArea = true;
	mind->agenda.SubActionAgenda.AddSubAction(
		CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
#ifdef VERSION_BW1WCI
		NEW(546) SubArgumentPointAndFloat(point, max(ConfinementRadius * speed, GetHeight())),
#else
		NEW(546) SubArgumentPointAndFloat(point, max(ConfinementRadius, GetHeight())),
#endif
		&Creature::LookWhileGoingTowardsPoint, NULL);
}

#ifndef VERSION_BW1W100
void CreatureCommandState::AddObjectCommand(Object* object)
{
	if (Commands.count < COMMAND_QUEUE_LIMIT)
	{
		Commands.AddToEnd(NEW(554) CreatureCommand(object));
	}
}

void CreatureCommandState::AddCoordsCommand(const MapCoords& coords)
{
	if (Commands.count < COMMAND_QUEUE_LIMIT)
	{
		Commands.AddToEnd(NEW(564) CreatureCommand(coords));
	}
}
#endif

bool32_t CreatureCommandState::ProcessStoredCommands(Creature* creature)
{
	if (!(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) && Commands.count > 0)
	{
		Commanded = true;
		CreatureCommand* command = Commands.head.Get()->payload;
		if (command->IsObjectCommand)
		{
			creature->ApplyThisToObject(NULL, command->Target, NULL);
		}
		else
		{
			creature->ApplyThisToMapCoord(NULL, command->Coords, NULL);
		}
		Commands.Remove(command);
		delete command;
		return true;
	}
	return false;
}

void Creature::ForceExamineObject(CreatureBelief* belief)
{
	CREATURE_ACTION action =
		belief->GetPointer()->CanBePickedUpByCreature(this) ? CREATURE_HOLD_OBJECT : CREATURE_EXAMINE_BY_LOOKING;
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, action, belief, NULL, true, false);
	mind->agenda.CommandState.Commanded = true;
}
