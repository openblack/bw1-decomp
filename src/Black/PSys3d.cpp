#include "PSysFileData.h"

#include "ParticleConstants.h" /* For ParticleZeroPoint */

#include "Camera.h"            /* For GCamera */
#include "ControlHand.h"       /* For CHand */
#include "GJUtils.h"           /* For GJUtils */
#include "Game.h"              /* For GGame */
#include "GameInfo.h"          /* For GGameInfo */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "HalfLifeConstants.h" /* For OneOverLogHalf */
#include "Interface.h"         /* For GInterface */
#include "InterfaceStatus.h"   /* For GInterfaceStatus */
#include "JPSysInterface.h"    /* For GJPSysInterface */
#include "Landscape.h"         /* For GLandscape */
#include "MagicInfo.h"         /* For GMagicInfo */
#include "PSysAtomCore.h"      /* For AtomCore, AtomCollection */
#include "PSysBaseModifiers.h" /* For AtomCollectionModifier */
#include "PSysEvents.h"        /* For TEventCondition */
#include "PSysGlobal.h"        /* For PSysGlobal */
#include "PSysUtilityPSys.h"   /* For PSysUtilityPSys */
#include "ParticleCreator.h"   /* For ParticleCreator */
#include "Player.h"            /* For GPlayer */
#include "Rand.h"              /* For GRand */
#include "Spell.h"             /* For Spell */
#include "SpellEventInfo.h"    /* For SpellEventInfo */
#include "SpellSeed.h"         /* For SpellSeed */

#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 5)
#endif

// BW1W120 00935388 BW1M119 null
static const float PickupPSysLifetime = 60.0f;

PSysUtilityPSys* PSysUtilityPSys::Instance;

// BW1W120 00c0213c BW1M119 null
static float GestureDistances[] = {0.0f, 50.0f, 500.0f, 1500.0f};
// BW1W120 00c0214c BW1M119 null
static float GestureScales[] = {0.2f, 1.0f, 1.0f, 1.5f};

// BW1W120 00c0215c BW1M119 null
uint8_t DrawingAlpha = 0xff;
// BW1W120 00c0215d BW1M119 null
bool DrawingUseZSorter = true;

bool TEventCondition::TestConditionOnAtom(AtomCore* core)
{
	if (ConditionAlwaysTrueForCollection())
	{
		return ConditionTrueForAtom(core) != InvertResponse;
	}
	else
	{
		AtomCollection* collection = core->Collection;
		return ConditionTrueForCollection(collection) != InvertResponse;
	}
}

SpellTargets::SpellTargets() : CurrentTarget(0)
{
	Points.Clear();
	Objects.Clear();
}

SpellTargets::~SpellTargets()
{
	Points.Clear();
	Objects.Clear();
}

void SpellTargets::AddTarget(GameThing* target)
{
	Objects.PushBack(target);
}

void SpellTargets::AddTarget(const LHPoint& point)
{
	Points.PushBack(point);
}

void SpellTargets::Update()
{
	for (long i = 0; i < Objects.GetSize();)
	{
		if (!Objects[i].IsValid())
		{
			Objects.RemoveAt(i);
			continue;
		}
		i++;
	}
}

void SpellTargets::GetNext(LHPoint* point)
{
	if (Points.GetSize() + Objects.GetSize() == 0)
	{
		*point = ParticleZeroPoint;
		return;
	}
	CurrentTarget++;
	CurrentTarget %= Points.GetSize() + Objects.GetSize();
	if (CurrentTarget < Points.GetSize())
	{
		*point = Points[CurrentTarget];
	}
	else
	{
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(Objects[CurrentTarget - Points.GetSize()].Get());
		if (object != NULL)
		{
			GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, *point);
		}
	}
}

void SpellTargets::TakeTarget(LHPoint* point)
{
	if (Points.GetSize() + Objects.GetSize() == 0)
	{
		*point = ParticleZeroPoint;
	}
	else if (Points.GetSize() > 0)
	{
		Points.Pop(point);
	}
	else if (Objects.GetSize() > 0)
	{
		GTPointer<GameThing> target;
		Objects.Pop(&target);
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(target.Get());
		if (object != NULL)
		{
			GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, *point);
		}
	}
}

void SpellTargets::TakeTargetPoint(LHPoint* point)
{
	if (Points.GetSize() == 0)
	{
		*point = ParticleZeroPoint;
	}
	else if (Points.GetSize() > 0)
	{
		Points.Pop(point);
	}
}

GameThingWithPos* SpellTargets::TakeTargetObject()
{
	return dynamic_cast<GameThingWithPos*>(TakeTargetGameThing());
}

GameThing* SpellTargets::TakeTargetGameThing()
{
	if (Objects.GetSize() == 0)
	{
		return NULL;
	}
	GTPointer<GameThing> target;
	Objects.Pop(&target);
	return target.Get();
}

GameThingWithPos* SpellTargets::GetTargetObject()
{
	return dynamic_cast<GameThingWithPos*>(GetTargetGameThing());
}

GameThing* SpellTargets::GetTargetGameThing()
{
	if (Objects.GetSize() == 0)
	{
		return NULL;
	}
	return Objects[0].Get();
}

long SpellTargets::GetSize()
{
	return Objects.GetSize() + Points.GetSize();
}

long SpellTargets::GetNumObjects()
{
	return Objects.GetSize();
}

long SpellTargets::GetNumPoints()
{
	return Points.GetSize();
}

PSysUtilityPSys::~PSysUtilityPSys()
{
	Reset();
	while (PSysFileData::List.Head() != NULL)
	{
		delete PSysFileData::List.Head();
	}
}

PSysInterface* PSysUtilityPSys::GetOrCreateLocalGesturePSys()
{
	if (LocalGesturePSys == NULL)
	{
		LocalGesturePSys = PSysInterface::Create(NULL, PARTICLE_TYPE_GESTURE_LOCAL, LHPoint(0.0f, 0.0f, 0.0f),
		                                         LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
		if (LocalGesturePSys != NULL)
		{
			LocalGesturePSys->SetPlayer(GGame::g_game->MyPlayer());
		}
	}
	return LocalGesturePSys;
}

void PSysUtilityPSys::ResetLocalGesturePSys()
{
	delete LocalGesturePSys;
	LocalGesturePSys = NULL;
	LocalGestureActive = false;
}

PSysInterface* PSysUtilityPSys::GetOrCreateSpellSelectionPSys()
{
	if (SpellSelectionPSys == NULL)
	{
		SpellSelectionPSys = PSysInterface::Create(NULL, PARTICLE_TYPE_SPELL_SELECTION, LHPoint(0.0f, 0.0f, 0.0f),
		                                           LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	}
	return SpellSelectionPSys;
}

void PSysUtilityPSys::ResetSpellSelectionPSys()
{
	delete SpellSelectionPSys;
	SpellSelectionPSys = NULL;
	SpellSelectionActive = false;
}

PSysInterface* PSysUtilityPSys::GetOrCreateGesturePSys()
{
	if (GesturePSys == NULL)
	{
		GesturePSys = PSysInterface::Create(NULL, PARTICLE_TYPE_GESTURE, LHPoint(0.0f, 0.0f, 0.0f),
		                                    LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
		if (GesturePSys != NULL)
		{
			GesturePSys->SetPlayer(GGame::g_game->MyPlayer());
		}
	}
	return GesturePSys;
}

void PSysUtilityPSys::ResetGesturePSys()
{
	delete GesturePSys;
	GesturePSys = NULL;
}

void PSysUtilityPSys::ResetPutdownPSys()
{
	delete PutdownPSys;
	PutdownPSys = NULL;
}

void PSysUtilityPSys::DrawPutdownPSys()
{
	if (PutdownPSys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		info.GesturePosition = PutdownPosition;
		if (PutdownPSys->manager->GetAge() > PutdownLifetime ||
		    PutdownPSys->Process(info, max(1, LH3DTech::GetGameTimeInc())) == PSysInterface::PROCESS_FINISHED)
		{
			ResetPutdownPSys();
		}
		else
		{
			PutdownPSys->Draw(1.0f, true);
		}
	}
}

GJPSysInterface* PSysUtilityPSys::CreatePutdownPSys(RESOURCE_TYPE type, bool poisoned, float scale)
{
	ResetPutdownPSys();
	PARTICLE_TYPE particleType;
	if (type == RESOURCE_TYPE_FOOD)
	{
		particleType = poisoned ? PARTICLE_TYPE_FOOD_PUTDOWN_POISONED : PARTICLE_TYPE_FOOD_PUTDOWN;
	}
	else
	{
		particleType = PARTICLE_TYPE_WOOD_PUTDOWN;
	}
	PutdownPSys = GJPSysInterface::Create(NULL, particleType, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f),
	                                      1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	PutdownLifetime = scale;
	PutdownPosition = GGame::g_game->MyInterface()->GetRenderHand()->position;
	return PutdownPSys;
}

void PSysUtilityPSys::ResetPickupPSys()
{
	delete PickupPSys;
	PickupPSys = NULL;
}

void PSysUtilityPSys::DrawPickupPSys()
{
	if (PickupPSys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		info.GesturePosition = GGame::g_game->MyInterface()->GetRenderHand()->position;
		if (PickupPSys->manager->GetAge() > PickupPSysLifetime ||
		    PickupPSys->Process(info, max(1, LH3DTech::GetGameTimeInc())) == PSysInterface::PROCESS_FINISHED)
		{
			ResetPickupPSys();
		}
		else
		{
			PickupPSys->Draw(1.0f, true);
		}
	}
}

void PSysUtilityPSys::CreatePickupPSys(PSysGlobal::PICKUP_TYPE type)
{
	ResetPickupPSys();
	PARTICLE_TYPE particleType = PARTICLE_TYPE_FOOD_PICKUP;
	switch (type)
	{
	case PSysGlobal::PICKUP_TYPE_FOOD:
		particleType = PARTICLE_TYPE_FOOD_PICKUP;
		break;
	case PSysGlobal::PICKUP_TYPE_POISONED_FOOD:
		particleType = PARTICLE_TYPE_FOOD_PICKUP_POISONED;
		break;
	case PSysGlobal::PICKUP_TYPE_WOOD:
		particleType = PARTICLE_TYPE_WOOD_PICKUP;
		break;
	case PSysGlobal::PICKUP_TYPE_FOOD_FISH:
		particleType = PARTICLE_TYPE_FOOD_PICKUP_FISH;
		break;
	}
	PickupPSys = GJPSysInterface::Create(NULL, particleType, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f), 1.0f,
	                                     PSysInterface::NET_GAME_TYPE_LOCAL);
}

void PSysUtilityPSys::ResetFirePSys()
{
	delete FirePSys;
	FirePSys = NULL;
}

void PSysUtilityPSys::DrawFirePSys()
{
	if (FirePSys != NULL)
	{
		FirePSys->Draw(true);
	}
}

PSysInterface* PSysUtilityPSys::GetOrCreateFirePSys()
{
	if (FirePSys == NULL)
	{
		FirePSys = PSysInterface::Create(NULL, PARTICLE_TYPE_ON_FIRE, LHPoint(0.0f, 0.0f, 0.0f),
		                                 LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_GAME);
	}
	return FirePSys;
}

void PSysUtilityPSys::ProcessFirePSys(unsigned long milliseconds)
{
	PSysInterface* psys = GetOrCreateFirePSys();
	if (psys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		if (psys->Process(info, milliseconds) == PSysInterface::PROCESS_FINISHED)
		{
			ResetFirePSys();
		}
	}
}

void PSysUtilityPSys::ProcessExplodeObjectPSys()
{
	PSysInterface* psys = GetOrCreateExplodeObjectPSys();
	if (psys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		if (psys->Process(info) == PSysInterface::PROCESS_FINISHED)
		{
			ResetExplodeObjectPSys();
		}
	}
}

void PSysUtilityPSys::DrawExplodeObjectPSys()
{
	if (ExplodeObjectPSys != NULL)
	{
		ExplodeObjectPSys->Draw(true);
	}
}

void PSysUtilityPSys::ResetExplodeObjectPSys()
{
	delete ExplodeObjectPSys;
	ExplodeObjectPSys = NULL;
}

PSysInterface* PSysUtilityPSys::GetOrCreateExplodeObjectPSys()
{
	if (ExplodeObjectPSys == NULL)
	{
		ExplodeObjectPSys = PSysInterface::Create(NULL, PARTICLE_TYPE_EXPLODE_OBJECT, LHPoint(0.0f, 0.0f, 0.0f),
		                                          LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	}
	return ExplodeObjectPSys;
}

void PSysUtilityPSys::ResetLightningStrikePSys()
{
	delete LightningStrikePSys;
	LightningStrikePSys = NULL;
}

PSysInterface* PSysUtilityPSys::GetOrCreateLightningStrikePSys()
{
	if (LightningStrikePSys == NULL)
	{
		LightningStrikePSys = PSysInterface::Create(NULL, PARTICLE_TYPE_LIGHTNING_STRIKE, LHPoint(0.0f, 0.0f, 0.0f),
		                                            LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_GAME);
	}
	return LightningStrikePSys;
}

void PSysUtilityPSys::ProcessLightningStrikePSys()
{
	PSysInterface* psys = GetOrCreateLightningStrikePSys();
	if (psys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		if (psys->Process(info, GGameInfo::Info.MillisecondsPerGameTurn) == PSysInterface::PROCESS_FINISHED)
		{
			ResetLightningStrikePSys();
		}
	}
}

void PSysUtilityPSys::DrawLightningStrikePSys()
{
	if (LightningStrikePSys != NULL)
	{
		LightningStrikePSys->Draw(true);
	}
}

void PSysUtilityPSys::ResetSpellPointPSys()
{
	delete SpellPointPSys;
	SpellPointPSys = NULL;
}

PSysInterface* PSysUtilityPSys::GetOrCreateSpellPointPSys()
{
	if (SpellPointPSys == NULL)
	{
		SpellPointPSys = PSysInterface::Create(NULL, PARTICLE_TYPE_MANA_PATH, LHPoint(0.0f, 0.0f, 0.0f),
		                                       LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	}
	return SpellPointPSys;
}

void PSysUtilityPSys::ProcessSpellPointPSys()
{
	PSysInterface* psys = GetOrCreateSpellPointPSys();
	if (psys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		if (psys->Process(info, GGameInfo::Info.MillisecondsPerGameTurn) == PSysInterface::PROCESS_FINISHED)
		{
			ResetSpellPointPSys();
		}
	}
}

void PSysUtilityPSys::DrawSpellPointPSys()
{
	if (SpellPointPSys != NULL)
	{
		SpellPointPSys->Draw(true);
	}
}

void PSysUtilityPSys::ResetBeliefSpritePSys()
{
	delete BeliefSpritePSys;
	BeliefSpritePSys = NULL;
}

PSysInterface* PSysUtilityPSys::GetOrCreateBeliefSpritePSys()
{
	if (BeliefSpritePSys == NULL)
	{
		BeliefSpritePSys = PSysInterface::Create(NULL, PARTICLE_TYPE_BELIEF_SPRITE, LHPoint(0.0f, 0.0f, 0.0f),
		                                         LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
		BeliefSpritePSys->SetPlayer(GGame::g_game->MyPlayer());
	}
	return BeliefSpritePSys;
}

void PSysUtilityPSys::ProcessBeliefSpritePSys()
{
	PSysInterface* psys = GetOrCreateBeliefSpritePSys();
	if (psys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		if (psys->Process(info, GGameInfo::Info.MillisecondsPerGameTurn) == PSysInterface::PROCESS_FINISHED)
		{
			ResetBeliefSpritePSys();
		}
	}
}

void PSysUtilityPSys::DrawBeliefSpritePSys()
{
	if (BeliefSpritePSys != NULL)
	{
		BeliefSpritePSys->Draw(true);
	}
}

void PSysUtilityPSys::DrawGesturePSys()
{
	GInterface* playerInterface = GGame::g_game->MyInterface();
	CHand*      hand = playerInterface->hand.Get();
	if (hand == NULL)
	{
		return;
	}
	if (GesturePSys != NULL)
	{
		GesturePSys->Draw(true);
	}
	long           milliseconds = LH3DTech::GetGameTimeInc();
	PSysInterface* gesture = GetOrCreateLocalGesturePSys();
	if (gesture != NULL)
	{
		if (milliseconds > 0)
		{
			bool       wasActive = LocalGestureActive;
			SpellSeed* seed;
			Object*    held;
			LocalGestureActive =
				playerInterface->flags.RSystemInProgress == true || playerInterface->IsPowerUpSystem() ||
				playerInterface->IsContRecSystem() || playerInterface->IsSpellSelectionSystem() == true ||
				((held = playerInterface->status->GetFirstObjectInCurrentHand()) != NULL &&
			     (seed = held->IsSpellSeed()) != NULL && seed->GetCastGesture() == GESTURE_TYPE_CIRCLE);
			if (LocalGestureActive != wasActive)
			{
				if (LocalGestureActive)
				{
					playerInterface->StartImmersion(IMMERSION_EFFECT_TYPE_GESTURE_TRAIL);
				}
				else
				{
					playerInterface->StopImmersion(IMMERSION_EFFECT_TYPE_GESTURE_TRAIL);
				}
			}
			PSysProcessInfo info;
			info.Strength = 1.0f;
			info.GesturePosition = hand->position;
			info.Active = LocalGestureActive;
			float scale = 1.0f;
			if (LocalGestureActive)
			{
				scale = LinterpTable(GestureDistances, GestureScales, ARRAY_SIZE(GestureDistances),
				                     GGame::g_game->GetCamera()->GetDistance(hand->position));
			}
			gesture->SetMagnitude(hand->GetDistanceScale() * scale);
			gesture->Process(info, milliseconds);
		}
		gesture->Draw(1.0f, true);
	}
	PSysInterface* selection = GetOrCreateSpellSelectionPSys();
	if (selection != NULL)
	{
		if (milliseconds > 0)
		{
			bool wasActive = SpellSelectionActive;
			SpellSelectionActive =
				playerInterface->IsSpellSelectionSystem() || playerInterface->IsLeashSelectionSystem();
			if (SpellSelectionActive != wasActive)
			{
				if (SpellSelectionActive)
				{
					playerInterface->StartImmersion(IMMERSION_EFFECT_TYPE_SPELL_CRACKLE);
				}
				else
				{
					playerInterface->StopImmersion(IMMERSION_EFFECT_TYPE_SPELL_CRACKLE);
				}
			}
			PSysProcessInfo info;
			info.GesturePosition = hand->position;
			info.Strength = hand->GetDistanceScale();
			info.Active = SpellSelectionActive;
			selection->Process(info, milliseconds);
		}
		selection->Draw(1.0f, true);
	}
}

void PSysUtilityPSys::ProcessGesturePSys()
{
	PSysInterface* psys = GetOrCreateGesturePSys();
	if (psys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		if (psys->Process(info, GGameInfo::Info.MillisecondsPerGameTurn) == PSysInterface::PROCESS_FINISHED)
		{
			ResetGesturePSys();
		}
	}
}

void PSysUtilityPSys::GameLoop()
{
	ProcessExplodeObjectPSys();
	if (PSysGlobal::ProcessFire)
	{
		ProcessFirePSys(GGameInfo::Info.MillisecondsPerGameTurn);
	}
	if (PSysGlobal::ProcessManaPath)
	{
		ProcessSpellPointPSys();
	}
	if (PSysGlobal::ProcessManaPath)
	{
		ProcessBeliefSpritePSys();
	}
	if (PSysGlobal::ProcessGesture)
	{
		ProcessGesturePSys();
	}
	ProcessLightningStrikePSys();
}

void PSysUtilityPSys::DrawLoop()
{
	DrawFirePSys();
	DrawPickupPSys();
	DrawPutdownPSys();
	DrawExplodeObjectPSys();
	DrawSpellPointPSys();
	DrawBeliefSpritePSys();
	DrawLightningStrikePSys();
	DrawGesturePSys();
}

void PSysUtilityPSys::Reset()
{
	ResetFirePSys();
	ResetPickupPSys();
	ResetPutdownPSys();
	ResetLocalGesturePSys();
	ResetGesturePSys();
	ResetLightningStrikePSys();
	ResetSpellPointPSys();
	ResetBeliefSpritePSys();
	ResetSpellSelectionPSys();
	ResetExplodeObjectPSys();
}

void PSysUtilityPSys::InitialiseOneTimeOnly() {}

void PSysUtilityPSys::CloseOneTimeOnly() {}

GJDoubleLinkList<PSysFileData> PSysFileData::List;

PSysFileData::PSysFileData() : PersistentOwner(NULL), Previous(NULL), Next(NULL)
{
	List.InsertIntoList(this);
	ParticleType = PARTICLE_TYPE_NONE;
	DeleteOnCloseDown = true;
	MaxSpellAge = -1.0f;
}

PSysFileData::~PSysFileData()
{
	Clear();
	List.RemoveFromList(this);
}

unsigned long PSysFileData::GetMaxGroups()
{
	return ARRAY_SIZE(Groups);
}

void PSysFileData::SetMaxGroups(unsigned long max_groups) {}

bool PSysFileData::GetInitiallyCreated(unsigned long group)
{
	return Groups[group].InitiallyCreated;
}

void PSysFileData::SetInitiallyCreated(unsigned long group, bool initially_created)
{
	Groups[group].InitiallyCreated = initially_created;
}

bool PSysFileData::GetTransformHierarchy(unsigned long group)
{
	return Groups[group].TransformHierarchy == PSYS_FILE_DATA_TRANSFORM_HIERARCHY;
}

void PSysFileData::SetTransformHierarchy(unsigned long group, bool transform_hierarchy)
{
	Groups[group].TransformHierarchy = transform_hierarchy == true ? PSYS_FILE_DATA_TRANSFORM_HIERARCHY : 0;
}

void PSysFileData::RemoveAllModifiers(long group)
{
	RemoveModifiersOfType(group, -1);
}

void PSysFileData::OnLoaded()
{
	for (LHLinkedNode<Persistent*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
	{
		if (AtomCollectionModifier* modifier = dynamic_cast<AtomCollectionModifier*>(node->payload))
		{
			AddModifier(modifier->Group, modifier);
		}
		else if (FloatProvider* provider = dynamic_cast<FloatProvider*>(node->payload))
		{
			FloatProviders.Add(provider);
		}
		else if (ParticleCreator* creator = dynamic_cast<ParticleCreator*>(node->payload))
		{
			ParticleCreators.Add(creator);
		}
		else if (TEventCondition* condition = dynamic_cast<TEventCondition*>(node->payload))
		{
			EventConditions.Add(condition);
		}
	}
}

void PSysFileData::PreLoadData()
{
	for (LHLinkedNode<ParticleCreator*>* node = ParticleCreators.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->PreLoadData();
	}
}

void PSysFileData::SetGroupTransformHierarchy(long group, long transform_hierarchy)
{
	Groups[group].TransformHierarchy = transform_hierarchy;
}

void PSysFileData::SetAllTransformHierarchies(long transform_hierarchy)
{
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		SetGroupTransformHierarchy(group, transform_hierarchy);
	}
}

void PSysFileData::AddModifier(long group, const AtomCollectionModifier* modifier)
{
	if (group != -1)
	{
		Groups[group].Modifiers.Add(modifier);
	}
}

void PSysFileData::RemoveModifiersOfType(long group, long flags)
{
	LHLinkedNode<const AtomCollectionModifier*>* node = Groups[group].Modifiers.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<const AtomCollectionModifier*>* next = node->next.Get();
		const AtomCollectionModifier*                modifier = node->payload;
		if (modifier->Flags & flags)
		{
			Groups[group].Modifiers.Remove(modifier);
		}
		node = next;
	}
}

void PSysFileData::Clear()
{
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		RemoveAllModifiers(group);
	}
	while (ParticleCreators.GetStart() != NULL)
	{
		ParticleCreators.Remove(ParticleCreators.GetStart()->payload);
	}
	while (FloatProviders.GetStart() != NULL)
	{
		FloatProviders.Remove(FloatProviders.GetStart()->payload);
	}
	while (EventConditions.GetStart() != NULL)
	{
		EventConditions.Remove(EventConditions.GetStart()->payload);
	}
}

float PSysManager::TimeStep = 0.0f;
float PSysManager::OneOverTimeStep = 0.0f;
long  PSysManager::NumManagers = 0;
long  PSysManager::NumUpdates = 0;

// BW1W120 00672990 BW1M119 013e5c40
static float NoFunction(float range)
{
	return 0.0f;
}

// BW1W120 006729a0 BW1M119 013e5c10
static long NoFunction(long range)
{
	return 0;
}

float (*PSysManager::FloatRandFunction)(float range);
long (*PSysManager::RandFunction)(long range);

float PSysManager::PSysFloatRand(float range)
{
	return FloatRandFunction(range);
}

float PSysManager::PSysFloatRand(float min, float max)
{
	return FloatRandFunction(max - min) + min;
}

long PSysManager::PSysRand(long range)
{
	return RandFunction(range);
}

void PSysManager::PSysRandR3(LHPoint* point)
{
	do
	{
		point->x = FloatRandFunction(2.0f) - 1.0f;
		point->y = FloatRandFunction(2.0f) - 1.0f;
		point->z = FloatRandFunction(2.0f) - 1.0f;
	} while (point->GetNormeSq() > 1.0f);
}

void PSysManager::OnClearMap() {}

class RandInit
{
public:
	// BW1W120 inlined BW1M119 null
	RandInit()
	{
		PSysManager::FloatRandFunction = NoFunction;
		PSysManager::RandFunction = NoFunction;
		Scale = 1.0f / GDATA_FLOAT_RAND_RANGE;
	}

	float Scale;
};

// BW1W120 00d4e0b8 BW1M119 0164e188
static RandInit rand_init;

float PSysManager::FloatRand(float range)
{
	return GAME_RAND(1019, GDATA_FLOAT_RAND_RANGE) * rand_init.Scale * range;
}

long PSysManager::Rand(long range)
{
	return GAME_RAND(1024, range);
}

float PSysManager::LocalFloatRand(float range)
{
	return GRand::LocalRand(GDATA_FLOAT_RAND_RANGE) * rand_init.Scale * range;
}

long PSysManager::LocalRand(long range)
{
	return GRand::LocalRand(range);
}

void PSysManager::Init()
{
	NumManagers++;
	Origin = LHPoint(0.0f, 0.0f, 0.0f);
	InitialVelocity = LHPoint(0.0f, 0.0f, 0.0f);
	Alpha = 0xff;
	InitialSpeed = 0.0f;
	OwnerSpell = NULL;
	NumAtoms = 0;
	Age = 0.0f;
	State = 0;
	LastGesturePosition = LHPoint(0.0f, 0.0f, 0.0f);
	UseGameRand = true;
	FirstUpdate = true;
	CloseDownAge = 0.0f;
}

PSysManager::PSysManager() : Player(NULL), FileData(NULL)
{
	Init();
}

uint32_t PSysManager::GetSaveType()
{
	return GAME_THING_TYPE_PSYS_MANAGER;
}

char* PSysManager::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

PSysManager::PSysManager(const PSysFileData& file_data) : Player(NULL), FileData(const_cast<PSysFileData*>(&file_data))
{
	Init();
}

PSysManager::~PSysManager()
{
	DeInit();
	NumManagers--;
}

void PSysManager::DeInit()
{
	DeleteAllCollections();
}

void PSysManager::DeleteAllCollections()
{
	while (Collections.GetStart() != NULL)
	{
		LHLinkedNode<AtomCollection*>* node = Collections.GetStart();
		delete node->payload;
		Collections.Remove(node->payload);
	}
}

const LHPoint* PSysManager::GetOrigin() const
{
	return &Origin;
}

void PSysManager::SetOrigin(const LHPoint& origin)
{
	Origin = origin;
}

void PSysManager::SetOriginAndMoveAllAtoms(const LHPoint& origin)
{
	if (!(origin == Origin))
	{
		LHPoint offset = origin - Origin;
		for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
		{
			node->payload->RecursiveMoveAllGlobalAtomsBy(offset);
		}
		Origin = origin;
	}
}

void PSysManager::SetInitialVelocity(const LHPoint& velocity)
{
	InitialDirection = velocity;
	InitialVelocity = velocity;
	InitialSpeed = velocity.GetNorme();
	if (InitialSpeed > 0.0001f)
	{
		InitialDirection *= 1.0f / InitialSpeed;
	}
	else
	{
		InitialSpeed = 0.0f;
		InitialDirection = LHPoint(1.0f, 0.0f, 0.0f);
	}
}

void PSysManager::AddModifierToGroup(long group, const AtomCollectionModifier* modifier)
{
	if (group != -1)
	{
		for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
		{
			node->payload->AddModifierToGroup(group, modifier);
		}
	}
}

void PSysManager::RemoveModifiersOfTypeFromGroup(long group, long flags)
{
	for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->RemoveModifiersOfTypeFromGroup(group, flags);
	}
}

void PSysManager::SetState(const unsigned long& state)
{
	if (state == PSYS_MANAGER_STATE_CLOSE_DOWN && !IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		CloseDownAge = GetAge();
		if (OwnerSpell != NULL && !static_cast<Spell*>(OwnerSpell)->ClosedDown)
		{
			static_cast<Spell*>(OwnerSpell)->CloseDown();
		}
	}
	State |= state;
}

bool PSysManager::IsInState(const unsigned long& state) const
{
	return (State & state) != 0;
}

void PSysManager::Start()
{
	Age = 0.0f;
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		if (FileData->Groups[group].InitiallyCreated)
		{
			CreateCollection(group, NULL);
		}
	}
	SpellEventInfo info(SPELL_EVENT_TYPE_START, Origin);
	SpellEvent(info);
}

AtomCollection* PSysManager::CreateCollection(long group, AtomCore* parent_atom)
{
	if (group == -1)
	{
		return NULL;
	}
	AtomCollection* collection = AtomCollection::Create(parent_atom, this, group);
	if (parent_atom == NULL)
	{
		Collections.Add(collection);
	}
	return collection;
}

AtomCollection* PSysManager::FindBaseCollection(long group)
{
	LHLinkedNode<AtomCollection*>* node;
	for (node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Group == group)
		{
			break;
		}
	}
	return node != NULL ? node->payload : NULL;
}

AtomCore* PSysManager::CreateAtomInBaseGroup(long group, long next_group)
{
	AtomCollection* collection = FindBaseCollection(group);
	if (collection == NULL)
	{
		return NULL;
	}
	AtomCore* core = AtomCore::Create();
	collection->InitNewAtom(core, next_group);
	return core;
}

AtomCore* PSysManager::CreateAtomInBaseGroup(long group, const GJArray<long>& next_groups)
{
	AtomCollection* collection = FindBaseCollection(group);
	if (collection == NULL)
	{
		return NULL;
	}
	AtomCore* core = AtomCore::Create();
	collection->InitNewAtom(core, next_groups);
	return core;
}

long PSysManager::CountModifiersOfType(long flags)
{
	long count = 0;
	for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		count += node->payload->CountModifiersOfType(flags);
	}
	return count;
}

bool PSysManager::IsThereAModifierOfType(long flags)
{
	for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsThereAModifierOfType(flags))
		{
			return true;
		}
	}
	return false;
}

bool PSysManager::IsFinished()
{
	if ((NumAtoms == 0 &&
	     ((IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN) && !IsThereAModifierOfType(PSYS_MODIFIER_FLAGS_CREATES_ATOMS)) ||
	      !IsThereAModifierOfType(PSYS_MODIFIER_FLAGS_ATOM_CREATE_RULE | PSYS_MODIFIER_FLAGS_CREATES_ATOMS))) ||
	    (FileData->MaxSpellAge > 0.0f && GetAge() > FileData->GetMaxSpellAge()))
	{
		return true;
	}
	return false;
}

uint32_t PSysManager::DoOneUpdate(const PSysProcessInfo& info, unsigned long milliseconds)
{
	if (FirstUpdate)
	{
		UpdateOnce(info, milliseconds);
		FirstUpdate = false;
	}
	return UpdateOnce(info, milliseconds);
}

uint32_t PSysManager::UpdateOnce(const PSysProcessInfo& info, unsigned long milliseconds)
{
	if (!UseGameRand)
	{
		FloatRandFunction = LocalFloatRand;
		RandFunction = LocalRand;
	}
	else
	{
		FloatRandFunction = FloatRand;
		RandFunction = Rand;
	}
	NumUpdates++;
	ProcessInfo = info;
	ProcessInfo.CameraForwardUnitVector.y = 0.0f;
	if (ProcessInfo.CameraForwardUnitVector.GetNormeSq() < 0.0001f)
	{
		ProcessInfo.CameraForwardUnitVector.x = 1.0f;
	}
	if (info.Active)
	{
		State |= PSYS_MANAGER_STATE_ENABLED;
	}
	else
	{
		State &= ~PSYS_MANAGER_STATE_ENABLED;
	}
	Targets.Update();
	TimeStep = milliseconds * 0.001f;
	OneOverTimeStep = 1.0f / TimeStep;
	for (LHLinkedNode<FloatProvider*>* provider = FileData->FloatProviders.GetStart(); provider != NULL;
	     provider = provider->next.Get())
	{
		provider->payload->UpdateParams(this);
	}
	LHLinkedNode<AtomCollection*>* node;
	for (node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->ApplyModifiers();
	}
	for (node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->CalculateDrawPos(NULL);
	}
	LastGesturePosition = ProcessInfo.GesturePosition;
	Age += TimeStep;
	uint32_t result = IsFinished() ? PSysInterface::PROCESS_FINISHED : PSysInterface::PROCESS_CONTINUE;
	FloatRandFunction = NoFunction;
	RandFunction = NoFunction;
	return result;
}

bool32_t PSysManager::SpellEvent(const SpellEventInfo& info) const
{
	if (OwnerSpell != NULL && PSysGlobal::ApplyLightningEffect)
	{
		return static_cast<Spell*>(OwnerSpell)->SpellEvent(info);
	}
	return PSysGlobal::SpellEventMode != 1;
}

bool PSysManager::GetNetUnsafeCanTakeCamera()
{
	return NetUnsafeIsMyInterfaceCasting();
}

long PSysManager::GetPowerUpLevel()
{
	if (OwnerSpell != NULL)
	{
		return static_cast<Spell*>(OwnerSpell)->GetMagicInfo()->PowerUpType;
	}
	return -1;
}

Spell* PSysManager::GetOwnerSpell()
{
	return static_cast<Spell*>(OwnerSpell);
}

bool PSysManager::NetUnsafeIsMyInterfaceCasting()
{
	return OwnerSpell != NULL ? static_cast<Spell*>(OwnerSpell)->NetUnsafeIsMyInterfaceCasting() == true : true;
}

bool PSysManager::IsCreatureCasting()
{
	if (OwnerSpell == NULL)
	{
		return false;
	}
	return static_cast<Spell*>(OwnerSpell)->IsCreatureCasting() == true;
}

bool PSysManager::IsHumanPlayerCasting()
{
	return OwnerSpell != NULL ? static_cast<Spell*>(OwnerSpell)->IsHumanPlayerCasting() == true : false;
}

bool PSysManager::IsScriptCasting()
{
	return OwnerSpell != NULL ? static_cast<Spell*>(OwnerSpell)->IsScriptCasting() == true : false;
}

GPlayer* PSysManager::GetPlayer()
{
	return Player;
}

LHPoint PSysManager::GetNetUnsafePos()
{
	return GGame::g_game->MyInterface()->GetRenderHand()->position;
}

void PSysManager::GetCurrentGesturePosn(LHPoint* pos)
{
	*pos = ProcessInfo.GesturePosition;
}

float PSysManager::GetCurrentGestureAngularVel()
{
	return ProcessInfo.GestureAngularVelocity;
}

void PSysManager::GetCurrentHandVelocity(LHPoint* velocity)
{
	*velocity = ProcessInfo.HandVelocity;
}

float PSysManager::GetCurrentHeading()
{
	return atan2f(ProcessInfo.CameraForwardUnitVector.z, ProcessInfo.CameraForwardUnitVector.x);
}

void PSysManager::GetCurrentHeading(LHPoint* heading)
{
	*heading = ProcessInfo.CameraForwardUnitVector;
	heading->y = 0.0f;
}

uint32_t GJPSysInterface::Process(const PSysProcessInfo& info)
{
	return Process(info, GGameInfo::Info.MillisecondsPerGameTurn);
}

uint32_t GJPSysInterface::Process(const PSysProcessInfo& info, unsigned long milliseconds)
{
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (manager->IsInState(closeDown) && manager->FileData->DeleteOnCloseDown)
		return PROCESS_FINISHED;
	return manager->DoOneUpdate(info, milliseconds);
}

void GJPSysInterface::Draw(bool draw_flag)
{
	Draw(GGame::g_game->TurnFraction, draw_flag);
}
