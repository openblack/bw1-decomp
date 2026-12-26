#include "GameTimeConstants.h"
#include "GlobalGameLists.h"

#include <Lionhead/LH3DLib/development/LH3DMapCoords.h> /* For struct LH3DMapCoords */
#include <Lionhead/LH3DLib/development/LH3DStorm.h>     /* For LH3DStorm::ReallyKillAll */

#include "ColourConstants.h" /* For White */
#include <Lionhead/LH3DLib/development/RPHolder.h>

#include "FootpathFinder.h" /* For GFootpathFinder::GameTurnProcess */
#include "Game.h"           /* For GGame */
#include "GameOSFile.h"     /* For GameOSFile */
#include "MagicFireBall.h"  /* For MagicFireBall */
#include "PuzzleGame.h"     /* For PuzzleGame::AppliedMapPos */
#include "Script.h"         /* For GScript::DeleteAllScriptCreatedGameThings */
#include "Waterfall.h"      /* For GWaterfall::DesignedWaterFallNeedsReset */
#include "Ball.h"
#include "Flock.h"
#include "PileFood.h"
#include "Reward.h"
#include "Spell.h"
#include "Whale.h"
#ifdef VERSION_BW1WCI
#include "Abode.h"          /* For class Abode */
#include "Cannon.h"         /* For class Cannon */
#include "Die.h"            /* For class Die */
#include "Dolphin.h"        /* For class Dolphin */
#include "MobileStatic.h"   /* For class GBaseOnly */
#include "SpotVisualAlex.h" /* For class SpotVisualAlex */
#endif

// BW1W120 00d06ae8 BW1M119 null
static float unused = 0.0f;

void GlobalGameLists::DeleteAll() {}

void GlobalGameLists::CleanUpBeforeReset()
{
	FOREACH_LH_LIST_HEAD(Dance, dance, GGame::g_game->GameLists.dances)
	{
		dance->CleanUpBeforeReset();
	}
}

void GlobalGameLists::Process()
{
	Field* field;
	for (field = NULL; (field = fields.GetNext(field)) != NULL;)
	{
		field->Process();
	}
	FishFarm* farm;
	for (farm = NULL; (farm = FishFarms.GetNext(farm)) != NULL;)
	{
		farm->Process();
	}
	for (Object* object = objects.GetHead(); object;)
	{
		Object* next = objects.FindNext(object);
		object->MoveAlongPath();
		object = next;
	}
	FOREACH_LH_LIST_HEAD(Mist, mist, GGame::g_game->GameLists.mist)
	{
		mist->Process();
	}
	FOREACH_LH_LIST_HEAD(PileFood, food, GGame::g_game->GameLists.FoodPiles)
	{
		food->ProcessPileFood();
	}
#ifdef VERSION_BW1WCI
	FOREACH_LH_LIST_HEAD(Die, die, GGame::g_game->GameLists.dice)
	{
		die->Process();
	}
	FOREACH_LH_LIST_HEAD(Dolphin, dolphin, GGame::g_game->GameLists.dolphins)
	{
		dolphin->Process();
	}
	FOREACH_LH_LIST_HEAD(Cannon, cannon, GGame::g_game->GameLists.cannons)
	{
		cannon->Process();
	}
#endif
	FOREACH_LH_LIST_HEAD(PuzzleGame, game, GGame::g_game->GameLists.puzzle_game)
	{
		game->Process();
	}
	PuzzleGame::AppliedMapPos = LH3DMapCoords();
#ifdef VERSION_BW1WCI
	for (LHLinkedNode<Abode*>* abodeNode = abodes.GetStart(); abodeNode != NULL;)
	{
		LHLinkedNode<Abode*>* nextNode = abodeNode->next.Get();
		if (abodeNode->payload->IsAvailable())
		{
			abodeNode->payload->Process();
		}
		else
		{
			abodes.Remove(abodeNode->payload);
		}
		abodeNode = nextNode;
	}
#endif
	for (LHLinkedNode<GFootpathFinder*>* node = footpath_finder.head.Get(); node != NULL;)
	{
		LHLinkedNode<GFootpathFinder*>* next = node->next.Get();
		node->payload->GameTurnProcess();
		node = next;
	}
	for (TownArtifact* artifact = TownArtifacts.GetHead(); artifact;)
	{
		TownArtifact* next = TownArtifacts.FindNext(artifact);
		artifact->Validate();
		artifact = next;
	}
}

void GlobalGameLists::Dump()
{
	FOREACH_LH_LIST_HEAD(Ball, ball, balls)
	{
		ball->Dump();
	}
	FOREACH_LH_LIST_HEAD(Forest, forest, forests)
	{
		forest->Dump();
	}
	FOREACH_LH_LIST_HEAD(Living, living, LivingList)
	{
		living->Dump();
	}
}

void GlobalGameLists::ClearMap()
{
	GWaterfall::DesignedWaterFallNeedsReset = TRUE;
	ClearMapStage(FALSE);
	LivingList.ToBeDeletedAvailable();
	for (Tree* tree = trees.GetHead(); tree;)
	{
		Tree* next = trees.FindNext(tree);
		if ((tree->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
		{
			tree->ToBeDeleted(false);
		}
		tree = next;
	}
	forests.ToBeDeletedAvailable();
	for (Town* town = TownList.GetHead(); town;)
	{
		Town* next = TownList.FindNext(town);
		town->ToBeDeleted(false);
		town = next;
	}
	for (BuildingSite* site = BuildingSites.GetHead(); site;)
	{
		BuildingSite* next = BuildingSites.FindNext(site);
		site->ToBeDeleted(false);
		site = next;
	}
	footpaths.ToBeDeletedEachLinked();
	MultiMapFixed* fixed;
	while ((fixed = multi_map_fixed.GetHead()) != NULL)
	{
		if ((fixed->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
		{
			fixed->ToBeDeleted(false);
		}
	}
	reactions.ToBeDeletedAvailable();
	FireEffects.ToBeDeletedAvailable();
	for (AnimatedStatic* animated = AnimatedStatics.GetHead(); animated;)
	{
		AnimatedStatic* next = AnimatedStatics.FindNext(animated);
		animated->ToBeDeleted(false);
		animated = next;
	}
	balls.ToBeDeletedAvailable();
	spells.ToBeDeletedAvailable();
	ParticleContainers.ToBeDeletedAvailable();
	dances.ToBeDeletedAvailable();
	arenas.ToBeDeletedAvailable();
	VillagersWithoutTown.ToBeDeletedAvailable();
	fields.ToBeDeletedAvailable();
	FishFarms.ToBeDeletedAvailable();
	FireFlies.ToBeDeletedAvailable();
	puzzle_game.ToBeDeletedAvailable();
	MagicFireBalls.ToBeDeletedAvailable();
	MapShields.ToBeDeletedAvailable();
	SoundTags.DeleteEach();
	mist.ToBeDeletedAvailable();
	StreetLights.ToBeDeletedAvailable();
	StreetLanterns.ToBeDeletedAvailable();
	FoodPiles.ToBeDeletedAvailable();
	InfluenceRingList.ToBeDeletedAvailable();
	WeatherThings.ToBeDeletedAvailable();
	for (TownArtifact* artifact = TownArtifacts.GetHead(); artifact;)
	{
		TownArtifact* next = TownArtifacts.FindNext(artifact);
		if (artifact->IsAvailable())
		{
			artifact->ToBeDeleted(false);
		}
		artifact = next;
	}
	for (Fragment* fragment = fragments.GetHead(); fragment;)
	{
		Fragment* next = fragments.FindNext(fragment);
		if (fragment->IsAvailable())
		{
			fragment->ToBeDeleted(false);
		}
		fragment = next;
	}
	GScript::DeleteAllScriptCreatedGameThings();
	ScriptHighlights.ToBeDeletedAvailable();
	for (GameThingWithPos* thing = ScriptMarkers.GetHead(); thing;)
	{
		GameThingWithPos* next = ScriptMarkers.FindNext(thing);
		thing->ToBeDeleted(false);
		thing = next;
	}
	streams.ToBeDeletedEachLinked();
	waypoints.ToBeDeletedAvailable();
	waterfalls.ToBeDeletedAvailable();
	BigForests.ToBeDeletedAvailable();
	for (Flock* flock = flocks.GetHead(); flock;)
	{
		Flock* next = flocks.FindNext(flock);
		flock->ToBeDeleted(false);
		flock = next;
	}
	for (MobileObject* mobile = MobileObjects.GetHead(); mobile;)
	{
		MobileObject* next = MobileObjects.FindNext(mobile);
		mobile->ToBeDeleted(false);
		mobile = next;
	}
	for (Reward* reward = rewards.GetHead(); reward;)
	{
		Reward* next = rewards.FindNext(reward);
		reward->ToBeDeleted(false);
		reward = next;
	}
	for (Object* object = objects.GetHead(); object;)
	{
		Object* next = objects.FindNext(object);
		object->ToBeDeleted(false);
		object = next;
	}
	for (GClimate* climate = climates.GetHead(); climate;)
	{
		GClimate* next = climates.FindNext(climate);
		climate->ToBeDeleted(false);
		climate = next;
	}
	GGame::g_game->climate = NULL;
	LH3DStorm::ReallyKillAll();
#ifdef VERSION_BW1WCI
	dice.ToBeDeletedAvailable();
	dolphins.ToBeDeletedAvailable();
	for (LHLinkedNode<GBaseOnly*>* baseNode = BaseOnlys.GetStart(); baseNode != NULL; baseNode = baseNode->next.Get())
	{
		if (baseNode->payload->IsAvailable())
		{
			baseNode->payload->ToBeDeleted(false);
		}
	}
	cannons.ToBeDeletedAvailable();
	abodes.RemoveAll();
	SpotVisualAlexes.ToBeDeletedAvailable();
#endif
	footpath_finder.ToBeDeletedAll();
	GGame::g_game->map.Clean();
	ClearMapStage(TRUE);
}

void GlobalGameLists::ClearMapStage(bool32_t finished) {}

bool32_t GlobalGameLists::Save(GameOSFile& file)
{
	file.WriteSafe(StreetLights);
	file.WriteSafe(StreetLanterns);
	file.WriteSafe(rewards);
	file.WriteSafe(balls);
	file.WriteSafe(forests);
	file.WriteSafe(LivingList);
	file.WriteSafe(spells);
	file.WriteSafe(ParticleContainers);
	file.WriteSafe(dances);
	file.WriteSafe(reactions);
	file.WriteSafe(MobileObjects);
	file.WriteSafe(VillagersWithoutTown);
	file.WriteSafe(fields);
	file.WriteSafe(FishFarms);
	file.WriteSafe(FireEffects);
	file.WriteSafe(FireFlies);
	file.WriteSafe(puzzle_game);
	file.WriteSafe(MagicFireBalls);
	file.WriteSafe(MapShields);
	file.WriteSafe(mist);
	file.WriteSafe(FoodPiles);
	file.WriteSafe(flocks);
	file.WriteSafe(InfluenceRingList);
	file.WriteSafe(WeatherThings);
	file.WriteSafe(ScriptHighlights);
	file.WriteSafe(ScriptMarkers);
	file.WriteSafe(streams);
	file.WriteSafe(waypoints);
	file.WriteSafe(footpaths);
	file.WriteSafe(waterfalls);
	file.WriteSafe(arenas);
	file.WriteSafe(TownList);
	file.WriteSafe(BuildingSites);
	file.WriteSafe(multi_map_fixed);
	file.WriteSafe(AnimatedStatics);
	file.WriteSafe(objects);
	file.WriteSafe(trees);
	file.WriteSafe(BigForests);
	file.WriteSafe(climates);
	file.WriteSafe(TownCentres);
	file.WriteSafe(whales);
	file.WriteSafe(TownArtifacts);
	file.WriteSafe(fragments);
	file.WriteSafe(footpath_finder);
#ifdef VERSION_BW1WCI
	file.WriteSafe(dice);
	file.WriteSafe(dolphins);
	file.WriteSafe(BaseOnlys);
	file.WriteSafe(cannons);
	file.WriteSafe(abodes);
	file.WriteSafe(SpotVisualAlexes);
#endif
	return TRUE;
}

bool32_t GlobalGameLists::Load(GameOSFile& file)
{
	file.ReadSafe(StreetLights);
	file.ReadSafe(StreetLanterns);
	file.ReadSafe(rewards);
	file.ReadSafe(balls);
	file.ReadSafe(forests);
	file.ReadSafe(LivingList);
	file.ReadSafe(spells);
	file.ReadSafe(ParticleContainers);
	file.ReadSafe(dances);
	file.ReadSafe(reactions);
	file.ReadSafe(MobileObjects);
	file.ReadSafe(VillagersWithoutTown);
	file.ReadSafe(fields);
	file.ReadSafe(FishFarms);
	file.ReadSafe(FireEffects);
	file.ReadSafe(FireFlies);
	file.ReadSafe(puzzle_game);
	file.ReadSafe(MagicFireBalls);
	file.ReadSafe(MapShields);
	file.ReadSafe(mist);
	file.ReadSafe(FoodPiles);
	file.ReadSafe(flocks);
	file.ReadSafe(InfluenceRingList);
	file.ReadSafe(WeatherThings);
	file.ReadSafe(ScriptHighlights);
	file.ReadSafe(ScriptMarkers);
	file.ReadSafe(streams);
	file.ReadSafe(waypoints);
	file.ReadSafe(footpaths);
	file.ReadSafe(waterfalls);
	file.ReadSafe(arenas);
	file.ReadSafe(TownList);
	file.ReadSafe(BuildingSites);
	file.ReadSafe(multi_map_fixed);
	file.ReadSafe(AnimatedStatics);
	file.ReadSafe(objects);
	file.ReadSafe(trees);
	file.ReadSafe(BigForests);
	file.ReadSafe(climates);
	file.ReadSafe(TownCentres);
	file.ReadSafe(whales);
	file.ReadSafe(TownArtifacts);
	file.ReadSafe(fragments);
	file.ReadSafe(footpath_finder);
#ifdef VERSION_BW1WCI
	file.ReadSafe(dice);
	file.ReadSafe(dolphins);
	file.ReadSafe(BaseOnlys);
	file.ReadSafe(cannons);
	file.ReadSafe(abodes);
	file.ReadSafe(SpotVisualAlexes);
#endif
	return TRUE;
}
