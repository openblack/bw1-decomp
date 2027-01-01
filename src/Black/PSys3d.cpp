#include "PSysFileData.h"

#include "ParticleConstants.h" /* For ParticleZeroPoint */

#include "ControlHand.h"       /* For CHand */
#include "Game.h"              /* For GGame */
#include "GameInfo.h"          /* For GGameInfo */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "HalfLifeConstants.h" /* For OneOverLogHalf */
#include "Interface.h"         /* For GInterface */
#include "JPSysInterface.h"    /* For GJPSysInterface */
#include "Landscape.h"         /* For GLandscape */
#include "MagicInfo.h"         /* For GMagicInfo */
#include "PSysAtomCore.h"      /* For AtomCore, AtomCollection */
#include "PSysEvents.h"        /* For TEventCondition */
#include "PSysGlobal.h"        /* For PSysGlobal */
#include "PSysUtilityPSys.h"   /* For PSysUtilityPSys */
#include "ParticleCreator.h"   /* For ParticleCreator */
#include "Rand.h"              /* For GRand */
#include "Spell.h"             /* For Spell */
#include "SpellEventInfo.h"    /* For SpellEventInfo */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 5)
#endif

PSysUtilityPSys* PSysUtilityPSys::Instance;

// BW1W120 00c0215c BW1M119 01987fe8
uint8_t DrawingAlpha = 0xff;
// BW1W120 00c0215d BW1M119 01987fe9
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

void PSysUtilityPSys::ResetPickupPSys()
{
	delete PickupPSys;
	PickupPSys = NULL;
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

PSysInterface* PSysUtilityPSys::GetOrCreateSpellPointPSys()
{
	if (SpellPointPSys == NULL)
	{
		SpellPointPSys = PSysInterface::Create(NULL, PARTICLE_TYPE_MANA_PATH, LHPoint(0.0f, 0.0f, 0.0f),
		                                       LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	}
	return SpellPointPSys;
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

void PSysFileData::PreLoadData()
{
	for (LHLinkedNode<ParticleCreator*>* node = ParticleCreators.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->PreLoadData();
	}
}

float PSysManager::TimeStep = 0.0f;
float PSysManager::OneOverTimeStep = 0.0f;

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

uint32_t PSysManager::GetSaveType()
{
	return GAME_THING_TYPE_PSYS_MANAGER;
}

char* PSysManager::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

PSysManager::~PSysManager()
{
	Collections.DeleteAll();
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

float PSysManager::GetCurrentHeading()
{
	return atan2f(ProcessInfo.CameraForwardUnitVector.Z(), ProcessInfo.CameraForwardUnitVector.X());
}

void PSysManager::GetCurrentHeading(LHPoint* heading)
{
	*heading = ProcessInfo.CameraForwardUnitVector;
	heading->y = 0.0f;
}

uint32_t GJPSysInterface::Process(const PSysProcessInfo& info)
{
	return Process(info, GameInfo.MillisecondsPerGameTurn);
}

uint32_t GJPSysInterface::Process(const PSysProcessInfo& info, unsigned long milliseconds)
{
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (manager->IsInState(closeDown) && manager->FileData->DeleteOnCloseDown)
		return 5;
	return manager->DoOneUpdate(info, milliseconds);
}

void GJPSysInterface::Draw(bool draw_flag)
{
	Draw(GGame::g_game->TurnFraction, draw_flag);
}
