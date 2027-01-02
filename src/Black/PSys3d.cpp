
#include "PSysFileData.h"
#include "Game.h"            /* For GGame */
#include "GameInfo.h"        /* For GGameInfo */
#include "Interface.h"       /* For GInterface */
#include "InterfaceStatus.h" /* For GInterfaceStatus */
#include "JPSysInterface.h"
#include "ParticleCreator.h"
#include "PSysAtomCore.h"
#include "PSysUtilityPSys.h"
#include "Rand.h" /* For struct GRand */
#include "SpellEventInfo.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 5)
#endif

PSysUtilityPSys* PSysUtilityPSys::Instance;

LH3DSprite* ParticleCreator::CreateSprite()
{
	return NULL;
}

LH3DObject* ParticleCreator::CreateLH3DObject()
{
	return NULL;
}

GJBitmap* ParticleCreator::GetBitmap()
{
	return NULL;
}

long SpellTargets::GetNumObjects()
{
	return Objects.GetSize();
}

unsigned long PSysFileData::GetMaxGroups()
{
	return ARRAY_SIZE(Groups);
}

void PSysFileData::SetMaxGroups(unsigned long max_groups) {}

uint32_t PSysManager::GetSaveType()
{
	return GAME_THING_TYPE_PSYS_MANAGER;
}

GPlayer* PSysManager::GetPlayer()
{
	return Player;
}

char* PSysManager::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

void PSysUtilityPSys::InitialiseOneTimeOnly() {}

void PSysUtilityPSys::CloseOneTimeOnly() {}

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

GJDoubleLinkList<PSysFileData> PSysFileData::List;

PSysFileData::PSysFileData() : PersistentOwner(NULL)
{
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		Groups[group].TransformHierarchy = 0;
		Groups[group].InitiallyCreated = false;
	}
	Previous = NULL;
	Next = List.First;
	if (List.First != NULL)
	{
		List.First->Previous = this;
	}
	List.First = this;
	List.Count++;
	ParticleType = PARTICLE_TYPE_NONE;
	DeleteOnCloseDown = true;
	MaxSpellAge = -1.0f;
}

void PSysFileData::PreLoadData()
{
	for (LHLinkedNode<ParticleCreator*>* node = ParticleCreators.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->PreLoadData();
	}
}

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

void SpellTargets::AddTarget(const LHPoint& point)
{
	Points.PushBack(point);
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

void PSysManager::GetCurrentGesturePosn(LHPoint* pos)
{
	*pos = ProcessInfo.GesturePosition;
}

float PSysManager::GetCurrentGestureAngularVel()
{
	return ProcessInfo.GestureAngularVelocity;
}
