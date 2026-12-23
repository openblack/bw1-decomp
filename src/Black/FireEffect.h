#ifndef BW1_DECOMP_FIRE_EFFECT_INCLUDED_H
#define BW1_DECOMP_FIRE_EFFECT_INCLUDED_H

#include <assert.h>                             /* For static_assert */
#include <stdint.h>                             /* For uint32_t, uint8_t */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>   /* For struct LHListNode */

#include "GameThing.h" /* For struct GameThing */

// Forward Declares

class Villager;
class Base;
class EffectValues;
class FireGraphic;
class GPlayer;
class GameOSFile;
struct LHPoint;
struct MapCoords;
class Object;
class Reaction;

class FireEffect : public GameThing
{
public:
#ifdef VERSION_BW1WCI
	// BW1WCI 0074f450 BW1MCI119 01165c50
	static void RemoveFiresInRadius(LHPoint pos, float radius);
#endif
	// BW1W120 00730760 BW1M119 01091670
	static void ProcessList();
	// BW1W120 00730670 BW1M119 01155470
	static void ApplyEffectToFireEffectIfNecessary(Object* object, EffectValues& values);
	// BW1W120 0072ef60 BW1M119 01157d90
	static void SetOnFire(Object* object, float temperature);
	// BW1W120 00730860 BW1M119 0101c060
	static void CheckToSeeIfObjectIsNearOnFireObject(Object* object);
	// BW1W120 0072ef10 BW1M119 01157ea0
	static void SetTemperature(Object* object, float temperature, GameThing* source);
	// BW1W120 0072eec0 BW1M119 01157f80
	static float ConvertTemperatureToDamage(Object* object, float temperature);
	// BW1W120 0072ecf0 BW1M119 011582b0
	static FireEffect* Create(Object* object, GPlayer* player, GameThing* source);
	// BW1W120 007308f0 BW1M119 01154bb0
	static void CopyFromObjectToObject(Object* from, Object* to);
	// BW1W120 00730960 BW1M119 01154a80
	static void MoveFromObjectToObject(Object* from, Object* to);
	// BW1W120 00730160 BW1M119 01156200
	static float ConvertToTemperature(EffectValues& values);
	// BW1W120 0072f960 BW1M119 01157010
	static float ConvertTempDiffToHeatValue(float difference);
	// BW1W120 00730850 BW1M119 01155130
	static void DebugDraw();

	float                   Temperature;
	float                   PreviousTemperature;
	Object*                 BurningObject;
	GPlayer*                Player;
	GameThing*              Source;
	Reaction*               FireReaction;
	FireGraphic*            Graphic;
	uint8_t                 ProcessSlot;
	float                   Charing;
	uint8_t                 Ignited : 1;
	uint8_t                 Exploding : 1;
	uint8_t                 Steaming : 1;
	uint8_t                 Smoking : 1;
	uint8_t                 Deleted : 1;
	uint8_t                 BurnSoundPlaying : 1;
	LHListNode<FireEffect>  next;
	FireEffect*             NextCaused;
	FireEffect*             FirstCaused;
	LHLinkedList<Villager*> Firemen;

	// Override methods

	// BW1W120 0072ebd0 BW1M119 011587b0
	virtual ~FireEffect();
	// BW1W120 0072ebe0 BW1M119 01158400
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0072ee70 BW1M119 01158090
	virtual bool32_t Get3DSoundPos(LHPoint* pos);
	// BW1W120 0072eab0 BW1M119 01154cd0
	virtual GPlayer* GetPlayer();
	// BW1W120 0072ead0 BW1M119 01158bc0
	virtual char* GetDebugText();
	// BW1W120 00730df0 BW1M119 01153cc0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00730b00 BW1M119 01154180
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0072eac0 BW1M119 01158b80
	virtual uint32_t GetSaveType();
	// BW1W120 007310d0 BW1M119 01153c70
	virtual void ResolveLoad();

	// Constructors

	// BW1W120 0072ea80 BW1M119 011589f0
	FireEffect();
	// BW1W120 0072eb00 BW1M119 01158840
	FireEffect(Object* object, GPlayer* player, GameThing* source);

	// Non-virtual methods

	// BW1W120 0072eba0 BW1M119 inlined
	void Init();
	// BW1W120 00730330 BW1M119 01155e20
	void Draw();
	// BW1W120 00730a60 BW1M119 011547b0
	void StartedMoving(bool32_t in_magic_hand);
	// BW1W120 00730360 BW1M119 01155d80
	bool32_t IsOnFire();
	// BW1W120 0072eeb0 BW1M119 01158050
	float GetObjectTemperature();
	// BW1W120 00730ab0 BW1M119 01154740
	void SetOutMagicHand();
	// BW1W120 00730ad0 BW1M119 01154630
	FireGraphic* CreateSprites();
	// BW1W120 00732ae0 BW1M119 011512b0
	FireEffect* GetFirstCaused();
	// BW1W120 00732ad0 BW1M119 011512f0
	FireEffect* GetNextCaused();
	// BW1W120 00732ab0 BW1M119 inlined
	void SetNextCaused(FireEffect* fire);
	// BW1W120 00732ac0 BW1M119 inlined
	void SetFirstCaused(FireEffect* fire);
	// BW1W120 00730480 BW1M119 011558d0
	uint32_t GetFireEffectSpecularColor();
	// BW1W120 00730570 BW1M119 01155820
	uint32_t GetFireEffectCharingColor();
	// BW1W120 007309e0 BW1M119 011548b0
	void RemoveFireman(Villager* villager);
	// BW1W120 007309a0 BW1M119 011549b0
	void AddFireman(Villager* villager);
	// BW1W120 007305f0 BW1M119 011557e0
	Object* GetObjectA();
	// BW1W120 007303e0 BW1M119 01155a90
	float GetFireFraction();
	// BW1W120 00730380 BW1M119 01155cb0
	bool32_t IsAboveReactionTemperature();
	// BW1W120 00730070 BW1M119 01156250
	FireEffect* GetNearestFireTo(const MapCoords& pos);
	// BW1W120 00730020 BW1M119 011563d0
	float GetSafeFireRadius();
	// BW1W120 00730000 BW1M119 011564d0
	float GetMaxFireRadius();
	// BW1W120 0072ff10 BW1M119 01156660
	float GetFireRadius();
	// BW1W120 0072fea0 BW1M119 01156780
	bool32_t IsInSameFireGroupAs(FireEffect* fire);
	// BW1W120 0072fdd0 BW1M119 01156810
	bool32_t RemoveFromFireGroup();
	// BW1W120 0072fbe0 BW1M119 01156ae0
	void AddToMyFireGroup(FireEffect* fire);
	// BW1W120 0072fd20 BW1M119 01156950
	void ChangeHeadTo(FireEffect* head);
	// BW1W120 0072f930 BW1M119 01157070
	void CleanUpPointersToMe();
	// BW1W120 00730630 BW1M119 01155630
	void AddHeat(float heat, float max_change);
	// BW1W120 0072f980 BW1M119 01156ca0
	void ApplyHeatToCloseObject(Object* object);
	// BW1W120 0072fef0 BW1M119 01156710
	void GetFireCentre(MapCoords* centre);
	// BW1W120 0072ff70 BW1M119 01156560
	float GetFireHeight();
	// BW1W120 0072efb0 BW1M119 011571b0
	void Process();
	// BW1W120 0072f910 BW1M119 01157110
	void RemoveAllFiremen();
	// BW1W120 0072ede0 BW1M119 01158130
	void PlayBurnSound();
	// BW1W120 0072edc0 BW1M119 01158220
	void StopBurnSound();
	// BW1W120 007303b0 BW1M119 01155be0
	bool32_t IsLessThanReactionTemperature();
	// BW1W120 00730600 BW1M119 01155710
	float GetObjectsTotalHeat();
	// BW1W120 00730a40 BW1M119 01154860
	bool32_t IsHeadOfGroup();
	// BW1W120 00730290 BW1M119 01155f80
	float GetTotalGroupRadius();
	// BW1W120 007302e0 BW1M119 01155ec0
	float GetHighestPriorityValueOfBurningObjects();
	// BW1W120 00730230 BW1M119 01156050
	float GetObjectFireDefence();
	// BW1W120 007301b0 BW1M119 011560c0
	float GetObjectCombustionCeiling();
	// BW1W120 00730170 BW1M119 01156160
	float GetObjectExplosiveTemperature();
	// BW1W120 00730180 BW1M119 inlined
	float GetObjectCombustionTemperature();
	// BW1W120 007301c0 BW1M119 inlined
	float GetObjectMapTemperature();
	// BW1W120 007301d0 BW1M119 inlined
	float GetObjectHeatCapacity();
	// BW1W120 00730200 BW1M119 inlined
	float GetObjectSurfaceArea();
	// BW1W120 00730270 BW1M119 inlined
	float GetObjectRadius();
	// BW1W120 00730250 BW1M119 inlined
	static float GetHeatValueScale();
	// BW1W120 00730240 BW1M119 inlined
	static float GetTemperatureChangeRate();
};

#endif /* BW1_DECOMP_FIRE_EFFECT_INCLUDED_H */
