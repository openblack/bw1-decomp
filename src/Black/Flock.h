#ifndef BW1_DECOMP_FLOCK_INCLUDED_H
#define BW1_DECOMP_FLOCK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */

#include <chlasm/GStates.h>     /* For enum ANIMAL_STATES */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "Container.h"          /* For struct Container */
#include "CreatureBeliefType.h" /* For enum CREATURE_BELIEF_TYPE */
#include "GameThing.h"          /* For enum GAME_THING_TYPE */
#include "LHPTR.h"              /* For class LHPTR */
#include "Living.h"             /* For struct Living */
#include "MapCoords.h"          /* For struct MapCoords */
#include "SLLTemplate.h"        /* For class SLL */

// Forward Declares

class Animal;
class Base;
class CitadelHeart;
class Creature;
struct GFlockInfo;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class Living;
class Town;
class Villager;

#define FLOCK_MAGIC 0xaba52

#define FLOCK_DEFAULT_DOMAIN_RADIUS 80
#define FLOCK_DEFAULT_DISTANCE      30

#define FLOCK_SCRIPT_ANIMAL_DOMAIN_RADIUS 2
#define FLOCK_SCRIPT_ANIMAL_DISTANCE      1

enum FLOCK_FORMATION
{
	FLOCK_FORMATION_CHAIN = 2,
	FLOCK_FORMATION_TRIANGLE = 3,
	FLOCK_FORMATION_LANDING = 7,
};

class Flock : public Container
{
public:
	LHPTR<Villager>                  Shepherd;
	LHPTR<Town>                      town;
	LHPTR<CitadelHeart>              citadel_heart;
	SLL<Living, &Living::FlockOrder> Members;
	uint32_t                         TurnsSinceLeaderReturned;
	uint16_t                         DomainRadius;
	uint16_t                         FlockDistance;
	float                            FlyingHeight;
	bool32_t                         FollowShepherd;
	bool32_t                         FeedingDisabled;
	MapCoords                        SavedDomainCentre;
	MapCoords                        LandingPos;
	ANIMAL_STATES                    FormationState;
	ANIMAL_STATES                    DestinationState;
	FLOCK_FORMATION                  Formation;
	GameThing*                       SavedThing;
	uint32_t                         MaxMembers;
	uint32_t                         ID;

	// Override methods

	// BW1W120 0052f860 BW1M119 010e7920
	virtual bool32_t IsFlock() const { return true; }
	// BW1W120 0052f870 BW1M119 010e7950
	virtual Town* GetTown() { return town.Get(); }
	// BW1W120 0052f880 BW1M119 010e7980
	virtual bool32_t IsScriptContainer() const { return true; }
	// BW1W120 0052f890 BW1M119 010e79c0
	virtual const char* GetText() { return "Flock"; }
	// BW1W120 0052f8a0 BW1M119 010e79f0
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_FLOCK; }
	// BW1W120 0052f8b0 BW1M119 010e7a30
	virtual uint32_t GetCreatureBeliefListType() { return 0; }
	// BW1W120 0052f8c0 BW1M119 010e7a70
	virtual bool32_t IsSuitableForCreatureActivity() { return true; }
	// BW1W120 0052f8d0 BW1M119 010e7ac0
	virtual bool32_t IsActivityObjectWhichAngerAppliesTo(Creature* creature) { return true; }
	// BW1W120 0052f8e0 BW1M119 010e7b20
	virtual bool32_t IsActivityObjectWhichCompassionAppliesTo(Creature* creature) { return false; }
	// BW1W120 0052f8f0 BW1M119 010e7b80
	virtual bool32_t IsActivityObjectWhichPlayfulnessAppliesTo(Creature* creature) { return true; }
	// BW1W120 0052f900 BW1M119 010e7be0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_FLOCK; }
	// BW1W120 0052f910 BW1M119 010e7c10
	virtual char* GetDebugText() { return "Flock:"; }
	// BW1W120 0052ffb0 BW1M119 010e9bf0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00530930 BW1M119 010e7cf0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005305a0 BW1M119 010e8590
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00530490 BW1M119 010e8ff0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	Flock() : SavedThing(NULL) { SetToZero(); }
	// BW1W120 0052f780 BW1M119 010eb000
	Flock(const MapCoords& coords, const GFlockInfo* info, GPlayer* player, uint32_t magic);
	// BW1W120 0052f950 BW1M119 010ead80
	Flock(Living* living);

	// Non-virtual methods

	// BW1W120 00530140 BW1M119 010e9710
	void DeleteAllLivingInFlock();
	// BW1W120 00530ca0 BW1M119 010e7cb0
	void ResetForIteration();
	// BW1W120 00530cb0 BW1M119 010e7c50
	Living* IterateToNext();

	// BW1W120 005302e0 BW1M119 010e9370
	void SetToZero();
	// BW1W120 0052fa50 BW1M119 010ea8a0
	bool32_t AddLivingToFlock(Living* living);
	// BW1W120 0052fb50 BW1M119 010ea6c0
	bool32_t RemoveLivingFromFlock(Living* living, bool32_t delete_if_empty);
	// BW1W120 0052fc20 BW1M119 010ea580
	void SetDomainCentrePos(const MapCoords& pos);
	// BW1W120 00530510 BW1M119 010e8d70
	Living* FindLiving(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t), SCRIPT_OBJECT_TYPE type,
	                   uint32_t subtype);
	// BW1W120 005304a0 BW1M119 010e8ea0
	Animal* FindAnimal(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t), SCRIPT_OBJECT_TYPE type,
	                   uint32_t subtype);
	// BW1W120 0052fe10 BW1M119 010ea170
	Flock* SeperateLivingIntoNewFlock(Living* living, bool32_t delete_if_empty);
	// BW1W120 0052fe60 BW1M119 010e9c60
	void DeleteDependancys();
	// BW1W120 00530570 BW1M119 0106ac10
	MapCoords* GetFlockPos();
	// BW1W120 005302a0 BW1M119 010e93d0
	static Flock* MergeSmallerFlockIntoLarger(Flock* first, Flock* second);

	// BW1W120 inlined BW1M119 01029620
	SLL<Living, &Living::FlockOrder>* GetFlockMembers() { return &Members; }
	// BW1W120 inlined BW1M119 inlined
	void MoveToNextMember() { GetFlockMembers()->MoveForward(); }
	// BW1W120 0052fc70 BW1M119 010ea2e0
	bool32_t ForceLeaderInFlock(Living* living);
	// BW1W120 00530180 BW1M119 010e95d0
	Living* FindRandomFlockMember(Living* exclude);
	// BW1W120 00530210 BW1M119 010e94a0
	void MergeWithOtherFlock(Flock* flock);
	// BW1W120 00530300 BW1M119 null
	void fn_00530300();
	// BW1W120 00530310 BW1M119 010e9030
	uint32_t SaveObject(LHOSFile& file, const MapCoords& coords);
	// BW1W120 00530470 BW1M119 null
	bool32_t IsSmallerThan(Flock* flock);
	// BW1W120 005300d0 BW1M119 010e97e0
	bool32_t AllMembersWithinFlockDistance();
	// BW1W120 0052ffd0 BW1M119 010e99e0
	static Flock* FindClosestFlock(const MapCoords& coords, float max_distance);
	// BW1W120 00530050 BW1M119 0100fde0
	Living* FindClosestFlockMember(const MapCoords& coords, float max_distance, Living* exclude);
	// BW1W120 inlined BW1M119 010ea670
	Living* GetLeader() { return Members.GetLast(); }
	// BW1W120 inlined BW1M119 010ea260
	uint16_t GetFlockDistance() { return FlockDistance; }
	// BW1W120 inlined BW1M119 010ea2a0
	uint16_t GetDomainRadius() { return DomainRadius; }
	// BW1W120 inlined BW1M119 01181af0
	uint32_t GetCount();
	// BW1W120 inlined BW1M119 014e4fd0
	bool32_t IsFlockMember(Living* living);
	// BW1W120 inlined BW1M119 0117ddf0
	MapCoords* GetFlockDestPos();
	// BW1W120 inlined BW1M119 010e9240
	MapCoords* GetDomainCentrePos() { return &Pos; }
};

#endif /* BW1_DECOMP_FLOCK_INCLUDED_H */
