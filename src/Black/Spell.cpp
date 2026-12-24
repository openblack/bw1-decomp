#include "GameTimeConstants.h"
#include "TimerConstants.h"
#include "Spell.h"

#include "ColourConstants.h"   /* For White */
#include "HalfLifeConstants.h" /* For OneOverLogHalf */

#include "Creature.h"                /* For Creature */
#include "CreatureMimic.h"           /* For CreatureMimicState */
#include "Debug.h"                   /* For GDebug */
#include "DefensiveShield.h"         /* For DefensiveShield */
#include "EffectValues.h"            /* For EffectValues */
#include "Game.h"                    /* For GGame */
#include "GameInfo.h"                /* For GGameInfo */
#include "GameOSFile.h"              /* For GameOSFile */
#include "GameStats.h"               /* For GameStats */
#include "GestureSystemPacketData.h" /* For GestureSystemPacketData */
#include "Global.h"                  /* For GGlobal */
#include "HandStateGrain.h"          /* For HandStateGrain */
#include "Interface.h"
#include "MagicFireBall.h"    /* For MagicFireBall */
#include "MapShield.h"        /* For MapShield */
#include "Object.h"           /* For Object */
#include "SpellSeedGraphic.h" /* For SpellSeedGraphic */
#include "LandBalance.h"      /* For GLandBalance */
#include "Landscape.h"        /* For GLandscape */
#include "InterfaceStatus.h"  /* For GInterfaceStatus */
#include "MagicEffectInfo.h"  /* For GMagicEffectInfo */
#include "MagicInfo.h"        /* For GMagicInfo */
#include "Player.h"           /* For GPlayer */
#include "PSysInterface.h"    /* For PSysInterface */
#include "Reaction.h"         /* For Reaction */
#include "ReactionInfo.h"     /* For ReactionInfo */
#include "SpellIcon.h"        /* For SpellIcon */
#include "SpellSeed.h"        /* For SpellSeed */
#include "SpellEventInfo.h"   /* For SpellEventInfo */
#include "SpellSeedInfo.h"    /* For GSpellSeedInfo */
#include "SpellShield.h"      /* For SpellShield */
#include "SpellWithObjects.h" /* For SpellWithObjects */
#include "Utils.h"            /* For GUtils */
#include "WorshipSite.h"      /* For WorshipSite */

// BW1W120 009805a0 BW1M119 01699d34
const float SpellPointThreshold = 100.0f;
// BW1W120 009805a4 BW1M119 01699d34
const float HandSpellPointThreshold = 100.0f;
// BW1W120 009805a8 BW1M119 01699d40
const float ChantSafetySeconds = 5.0f;

// BW1W120 00d9d37c BW1M119 null
static uint32_t UnusedStatic[2] = {0};

uint8_t  Spell::MiniMapActivity[SPELL_MINI_MAP_SIZE][SPELL_MINI_MAP_SIZE];
uint32_t Spell::MiniMapActivityDecay = SPELL_MINI_MAP_DECAY_STEP;

SpellCastData::SpellCastData(GestureSystemPacketData* data, long target)
{
	float size = data->Size;
	Radius = size;
	Target = target;
#ifdef VERSION_BW1WCI
	CreatesReaction = true;
#endif
}

Spell::Spell()
{
	SetToZero();
}

uint32_t Spell::GetSaveType()
{
	return GAME_THING_TYPE_SPELL;
}

char* Spell::GetDebugText()
{
	return "Spell:";
}

Spell::Spell(MAGIC_TYPE type, GameThing* caster)
{
	SetToZero();
	if (caster != NULL)
	{
		creator = caster;
		GPlayer* player = caster->GetPlayer();
#ifdef VERSION_BW1WCI
		if (player == NULL)
		{
			Creature* creature = caster->CastCreature();
			if (creature != NULL && creature->ConfinedToObject && creature->ConfinementObject != NULL)
			{
				player = creature->ConfinementObject->GetPlayer();
			}
		}
#endif
		Player = player != NULL ? player : GGame::g_game->GetNeutralPlayer();
		magic_type = type;
		GGame::g_game->GameLists.spells.AddToFirst(this);
		CreatureCasting = creator->IsCreature();
		GPlayer* playerCaster;
		HumanPlayerCasting =
			(dynamic_cast<SpellIcon*>(caster) != NULL && caster->GetPlayer()->type == PLAYER_TYPE_HUMAN) ||
			((playerCaster = dynamic_cast<GPlayer*>(caster)) != NULL && playerCaster->type == PLAYER_TYPE_HUMAN);
		MyInterfaceCasting = false;
	}
}

void Spell::SetToZero()
{
	MovementDirection.Set(1.0f, 0.0f, 0.0f);
	InitialChants = 0.0f;
	Life = 0.0f;
	ClosedDown = false;
	MyInterfaceCasting = false;
	CreatureCasting = false;
	HumanPlayerCasting = false;
	SeedGraphic = NULL;
	ParticleSystem = NULL;
	SpellMagnitude = 1.0f;
	StrengthMult = 1.0f;
	Age = 0.0f;
	TimeRemaining = -1.0f;
	Free = false;
#ifdef VERSION_BW1WCI
	CreatesReaction = true;
#else
	field_0x5d = 0;
#endif
	SpellSeedLink = NULL;
	HandSpellPointAmount = 0.0f;
	SpellPointAmount = 0.0f;
	magic_type = MAGIC_TYPE_NONE;
	InitialCastPos.Clear();
	SpellCastPos.Clear();
	Velocity.SetNull();
}

void Spell::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.spells.Remove(this);
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	if (SpellReaction.Get() != NULL)
	{
		Reaction::RemoveAllReactionsInitiatedByObject(this);
	}
	if (SpellSeedLink.Get() != NULL)
	{
		SpellSeedLink->ToBeDeleted(false);
	}
	ClearSpellSeedLink();
	CloseDown();
	DeleteSpellSeedGraphic();
	GameThingWithPos::ToBeDeleted(delete_now);
}

bool32_t Spell::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                            const PSysProcessInfo& process_info)
{
	LHPoint point;

	CreatureNoticesPlayerCastingSpell(pos);
	InitialCastPos = pos;
	if (GetPlayer() != NULL)
	{
		GetPlayer()->GetStats()->IncrementCorrectSpell(GetType());
	}
#ifdef VERSION_BW1WCI
	CreatesReaction = cast_data->CreatesReaction;
#endif
	SetInitialChants(cast_data->Life);
	SetMaxObjectsToCreate(cast_data->Target);
	TimeRemaining = cast_data->Duration;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, point);
	Pos = pos;
	SpellCastPos = pos;
	ProcessInfo = process_info;
	Velocity = ProcessInfo.HandVelocity;
	SpellMagnitude = cast_data != NULL ? cast_data->Radius : SPELL_DEFAULT_MAGNITUDE;
	ParticleSystem = PSysInterface::Create(this, GetParticleType(), point, Velocity, SpellMagnitude,
	                                       PSysInterface::NET_GAME_TYPE_GAME);

	uint32_t          turn = GGame::g_game->GetGameTurn();
	MAGIC_TYPE        type = GetType();
	GPlayerLastSpell& lastSpell = GetPlayer()->LastSpell;
	lastSpell.Type = type;
	lastSpell.Pos = SpellCastPos;
	lastSpell.GameTurn = turn;

	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetPlayer(GetPlayer());
	}
	else if (GetMagicInfo()->ParticleType == PARTICLE_TYPE_NONE)
	{
		SpellEvent(SpellEventInfo(SPELL_EVENT_TYPE_NO_PARTICLE_SYSTEM, point));
	}
	else
	{
		return false;
	}

	if (
#ifdef VERSION_BW1WCI
		CreatesReaction &&
#endif
		GetMagicEffectInfo()->CreatesReactionOnCast && SpellReaction.Get() == NULL &&
		GetMagicEffectInfo()->ReactionType != REACTION_NONE)
	{
		SpellReaction = Reaction::CreateReaction(this, GetMagicEffectInfo()->ReactionType, GetPlayer(), true);
	}
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		CreateSpellSeedGraphic();
	}
	return true;
}

bool32_t Spell::InitWithObject(GameThing* creator, Object* object, SpellCastData* cast_data,
                               const PSysProcessInfo& process_info)
{
	bool32_t result = InitWithPos(creator, object->Pos, cast_data, process_info);
	if (result == true && ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(object);
	}
	return result;
}

PARTICLE_TYPE Spell::GetParticleType()
{
	return GetMagicInfo()->ParticleType;
}

void Spell::AddTarget(Object* target)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(target);
	}
}

void Spell::CoreCloseDown()
{
	if (!ClosedDown && MyInterfaceCasting)
	{
		HandStateGrain::EndTimedPour();
	}
	ClosedDown = true;
	CloseParticleSystem();
}

void Spell::CloseParticleSystem()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->CloseDown();
	}
}

void Spell::DeleteParticleSystem()
{
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
}

GMagicInfo* Spell::GetMagicInfo() const
{
	return GMagicInfo::Infos[magic_type];
}

bool32_t Spell::NetUnsafeIsMyInterfaceCasting()
{
	return MyInterfaceCasting;
}

void Spell::SetInterfaceCasting(GInterfaceStatus* status)
{
	InterfaceStatus = status;
	MyInterfaceCasting = status->GetInterface() == GGame::g_game->MyInterface();
}

bool32_t Spell::IsCreatureCasting()
{
	return CreatureCasting;
}

bool32_t Spell::IsHumanPlayerCasting()
{
	return HumanPlayerCasting;
}

WorshipSite* Spell::GetWorshipSite()
{
	if (creator.Get() != NULL)
	{
		SpellIcon* icon = creator->CastSpellIcon();
		if (icon != NULL)
		{
			return icon->GetWorshipSite();
		}
	}
	return NULL;
}

bool32_t Spell::IsScriptCasting()
{
	bool scriptCasting = creator.Get() == GGame::g_game->GetNeutralPlayer();
	return scriptCasting;
}

IMPRESSIVE_TYPE Spell::GetImpressiveType()
{
	return GetMagicInfo()->ImpressiveType;
}

float Spell::GetSpellMagnitude()
{
	return SpellMagnitude;
}

float Spell::GetAngularVelocity()
{
	return ProcessInfo.GestureAngularVelocity;
}

void Spell::SetSpellMagnitude(float magnitude)
{
	SpellMagnitude = magnitude;
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetMagnitude(magnitude);
	}
}

void Spell::ProcessSpells()
{
	ProcessMiniMap();
	MapShield::ProcessShields();
	SpellSeedGraphic::ProcessSpellSeedGraphics();
	GPlayer::ProcessSpellIcons();
	ProcessMaintainRequests();
	for (Spell* spell = GGame::g_game->GameLists.spells.Get(); spell != NULL;)
	{
		Spell* next = spell->next;
		if (spell->IsAvailable() == true && (spell->ProcessSpellSeed() == PSysInterface::PROCESS_FINISHED ||
		                                     spell->Process() == PSysInterface::PROCESS_FINISHED))
		{
			spell->ToBeDeleted(false);
		}
		spell = next;
	}
	GGlobal::Global.debug.SetMessage(SPELL_DEBUG_CATEGORY, "Number Spells =%d\n",
	                                 GGame::g_game->GameLists.spells.count);
}

void Spell::ProcessMaintainRequests()
{
	for (Spell* spell = GGame::g_game->GameLists.spells.Get(); spell != NULL;)
	{
		Spell* next = spell->next;
		if (spell->IsAvailable() == true && spell->ProcessMaintainRequest() == PSysInterface::PROCESS_FINISHED)
		{
			spell->ToBeDeleted(false);
		}
		spell = next;
	}
}

void Spell::DebugDraw() {}

void Spell::DrawSpells()
{
	GPlayer::DrawSpellIcons();
	SpellIcon::UpdateChargingData();
	MapShield::DrawShields();
	MagicFireBall::DrawCollisions();
	for (Spell* spell = GGame::g_game->GameLists.spells.Get(); spell != NULL; spell = spell->next)
	{
		spell->Draw();
	}
}

void Spell::Draw()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->Draw(true);
	}
	DrawSpellSeed();
}

bool32_t Spell::IsCastRuleOKAtPos()
{
	if (creator.Get() == NULL)
	{
		return false;
	}
	if (IsHumanPlayerCasting())
	{
		return GetMagicInfo()->IsCastRuleOKAtPos(GetInterfaceStatus()->GetPos(), GetCreator()->GetPlayer());
	}
	return true;
}

bool32_t Spell::ProcessMaintainRequest()
{
	Age += GGameInfo::Info.MillisecondsPerGameTurn * SPELL_SECONDS_PER_MILLISECOND;
	if (TimeRemaining >= 0.0f && Age > TimeRemaining)
	{
		CloseDown();
	}

	float strength = 0.0f;
	if (creator.Get() != NULL && creator->IsFunctional())
	{
		ProcessInfo.Active = true;
		creator->UpdateSpellInfo(this, &ProcessInfo);
		if (IsCastFromHand())
		{
			GLandscape::ConvertLandscapePointToMapCoord(ProcessInfo.GesturePosition, SpellCastPos);
			if (!IsCastRuleOKAtPos())
			{
#ifdef VERSION_BW1W100
				if (SpellSeedLink.Get() != NULL && SpellSeedLink->StoreChantsAndAgeFromSpell() != true)
				{
					CloseDown();
				}
#else
				GInterfaceStatus* status = GetInterfaceStatus();
				if (status != NULL && status == GGame::g_game->MyInterfaceStatus())
				{
					status->GetInterface()->InterfaceActionForceToNormal();
				}
#endif
			}
		}
		if (!ClosedDown)
		{
			strength = GetSpellStrength();
			PayForOneGameTurn();
			MiniMapActivitySet(Pos, SPELL_MINI_MAP_ACTIVITY_MAX);
		}
		else
		{
			ProcessInfo.Active = false;
		}
		ProcessInfo.Strength = strength;
	}
	else
	{
		CloseDown();
		creator = NULL;
	}
	return true;
}

float Spell::CoreProcess()
{
	if (!ClosedDown)
	{
		TryReclaimAnyShortfall();
		if (ProcessInfo.Strength <= 0.0f)
		{
			CloseDown();
			SpellIcon* icon = dynamic_cast<SpellIcon*>(GetCreator());
			if (icon != NULL)
			{
				GetMagicInfo();
			}
		}
	}
	if (ParticleSystem != NULL && ParticleSystem->Process(ProcessInfo) == PSysInterface::PROCESS_FINISHED)
	{
		if (SpellReaction.Get() != NULL)
		{
			Reaction::RemoveAllReactionsInitiatedByObject(this);
		}
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	return ProcessInfo.Strength;
}

uint32_t Spell::Process()
{
	CoreProcess();
	if (ParticleSystem != NULL)
	{
		return PSysInterface::PROCESS_CONTINUE;
	}
	return PSysInterface::PROCESS_FINISHED;
}

GMagicEffectInfo* Spell::GetMagicEffectInfo() const
{
	return &GMagicEffectInfo::Infos[magic_type];
}

float Spell::GetSpellStrength()
{
	if (creator.Get() == NULL)
	{
		return 0.0f;
	}
	float ratio;
	if (GetChantSafetyLevel() > 0.0f)
	{
		ratio = Life;
		ratio /= GetChantSafetyLevel();
	}
	else
	{
		ratio = Life > 0.0f ? 1.0f : 0.0f;
	}
	ratio = min(1.0f, ratio);
	ratio = max(ratio, 0.0f);
	float strength = GetTribalPower() * ratio;
	if (SpellSeedLink.Get() != NULL)
	{
		strength *= SpellSeedLink->PSysPower;
	}
	return strength * StrengthMult;
}

float Spell::CalculateCostToMaintain()
{
	return GetMagicEffectInfo()->CostToMaintain;
}

void Spell::SetFree(bool free)
{
	Free = free;
}

float Spell::PayForOneGameTurn()
{
	float strength = 1.0f;
	float cost = CalculateCostToMaintain();
	if (cost != 0.0f)
	{
		CreateSpellPoint(cost, true);
		strength = PayFor(cost, false);
	}
	return strength;
}

float Spell::GetChantSafetyLevel()
{
	GMagicEffectInfo* info = GetMagicEffectInfo();
	if (GetMagicInfo()->IsMaintainedSpell())
	{
		return InitialChants;
	}
	float cost = CalculateCostToMaintain();
	float level = cost * (GGameInfo::Info.NumGameTicksPerSecond() * ChantSafetySeconds);
	level = min(level, InitialChants);
	return max(level, info->CostPerEvent);
}

float Spell::TryReclaimAnyShortfall()
{
	float shortfall = GetChantSafetyLevel() - Life;
	if (shortfall > 0.0f && GetMagicInfo()->CanReclaimShortfall)
	{
		float gained = creator->MaintainSpell(this, shortfall);
		IncreaseLife(gained);
		return gained;
	}
	return 0.0f;
}

bool Spell::IsCostDividedByTribalPower()
{
	return GetMagicEffectInfo()->CostDividedByTribalPower == true;
}

float Spell::PayFor(float cost, bool reclaim_all)
{
	if (creator.Get() == NULL)
	{
		return 0.0f;
	}
	if (Free)
	{
		return 1.0f;
	}
	if (IsCostDividedByTribalPower())
	{
		float tribalPower = GetTribalPower();
		if (tribalPower <= 1.0f)
		{
			tribalPower = 1.0f;
		}
		cost /= tribalPower;
	}
	ReduceLife(cost);
	float shortfall = GetChantSafetyLevel() - Life;
	if (shortfall > 0.0f && GetMagicInfo()->CanReclaimShortfall)
	{
		float gained = creator->MaintainSpell(this, reclaim_all ? shortfall : min(shortfall, cost));
		IncreaseLife(gained);
	}
	return GetSpellStrength();
}

float Spell::PayForOneEvent()
{
	if (creator.Get() != NULL)
	{
		float cost = GetMagicEffectInfo()->CostPerEvent;
		PayFor(cost, false);
		CreateSpellPoint(cost, false);
		return GetSpellStrength();
	}
	return 0.0f;
}

void Spell::InitialiseDefaultEffect(EffectValues* values)
{
	values->Setup(GetMagicEffectInfo(), GetCreator(), creator.Get() != NULL ? creator->GetPlayer() : GetPlayer());
}

bool32_t Spell::InitialiseDefaultEffectAndPayForIt(EffectValues* values)
{
	InitialiseDefaultEffect(values);
	float strength = PayForOneEvent();
	if (strength > 0.0f)
	{
		values->ModifyWithMultiplier(strength);
		return true;
	}
	return false;
}

bool32_t Spell::ApplyEffectToSpell(EffectValues* values, Spell* spell)
{
	GMagicEffectInfo* info = GetMagicEffectInfo();
	GMagicEffectInfo* spellInfo = spell->GetMagicEffectInfo();
	float             cost = GetSpellStrength() * info->StruckSpellCostMultiplier;
	if (spell->GetSpellStrength() == 0.0f)
	{
		return true;
	}
	spell->PayFor(cost, true);
	PayForOneEvent();
	float spellStrength = spell->GetSpellStrength();
	float strength = GetSpellStrength();
	if (spellStrength <= 0.0f && strength > 0.0f)
	{
		spell->SetUpDestroyedReaction();
		return true;
	}
	spell->UpdateStruckReaction();
	return false;
}

bool32_t Spell::ApplyDefaultSpellEffect(const SpellEventInfo& info)
{
	EffectValues values;
	if (ClosedDown)
	{
		return false;
	}
	GLandscape::ConvertLandscapePointToMapCoord(info.Pos, Pos);
	if (InitialiseDefaultEffectAndPayForIt(&values) == true)
	{
		float strength = GetTribalPower() * info.Strength;
		values.ModifyWithMultiplier(strength);
		GameThingWithPos* target = NULL;
		if (info.Type == SPELL_EVENT_TYPE_SPELL)
		{
			if (info.Target != NULL && !ApplyEffectToSpell(&values, (Spell*)info.Target))
			{
				return false;
			}
		}
		else
		{
			if (info.CheckShields)
			{
				DefensiveShield* shield = TDefensiveShields::IsPointInAMagicalShield(info.Pos, values.Radius);
				if (shield != NULL)
				{
					SpellEventInfo event(SPELL_EVENT_TYPE_SPELL, info.Pos);
					event.Target = this;
					if (!SpellEvent(event))
					{
						return false;
					}
					shield->SetHitPoint(event.Pos);
				}
			}
			if (info.Type == SPELL_EVENT_TYPE_DESTROY)
			{
				if (info.Target != NULL)
				{
					return ((Object*)info.Target)->CanBeDestroyedBySpell(this) == true;
				}
			}
			else if (info.Type == SPELL_EVENT_TYPE_HEAL && info.Target != NULL)
			{
				if (((Object*)info.Target)->IsEffectReceiver(&values))
				{
					((Object*)info.Target)->ApplyEffect(values, false);
					if (GetMagicInfo()->GetMagicType() == MAGIC_TYPE_HEAL ||
					    GetMagicInfo()->GetMagicType() == MAGIC_TYPE_HEAL_PU_ONE)
					{
						if (((Object*)info.Target)->IsPoisoned())
						{
							((Object*)info.Target)->SetPoisoned(false);
						}
					}
					target = (Object*)info.Target;
				}
			}
			else
			{
				target = (GameThingWithPos*)values.ApplyEffectToMapPos(Pos);
			}
		}
		if (target != NULL && GetPlayer() != NULL && !IsCreatureCasting())
		{
			MAGIC_TYPE             magicType = GetMagicInfo()->GetMagicType();
			DETECTED_PLAYER_ACTION action = CreatureMimicState::ComputeDetectedAction(target, magicType, GetPlayer());
			if (action != DETECTED_PLAYER_ACTION_LAST)
			{
				GetPlayer()->ConsiderMakingCreatureMimicPlayer(GetInterfaceStatus(), action, target,
				                                               GetMagicInfo()->GetMagicType());
			}
		}
		if (
#ifdef VERSION_BW1WCI
			CreatesReaction &&
#endif
			GetMagicEffectInfo()->CreatesReactionOnEvent && SpellReaction.Get() == NULL &&
			GetMagicEffectInfo()->ReactionType != REACTION_NONE)
		{
			SpellReaction = Reaction::CreateReaction(this, GetMagicEffectInfo()->ReactionType, GetPlayer(), false);
		}
		MovementDirection = info.Velocity;
		return true;
	}
	return false;
}

bool32_t Spell::SpellEvent(const SpellEventInfo& info)
{
	switch (info.Type)
	{
	case SPELL_EVENT_TYPE_START:
	case SPELL_EVENT_TYPE_NO_PARTICLE_SYSTEM:
		return true;
	}
	return ApplyDefaultSpellEffect(info);
}

void Spell::ScaleLife(float scale)
{
	Life *= scale;
	if (TimeRemaining > 0.0f)
	{
		TimeRemaining *= scale;
	}
}

void Spell::SetInitialAge(float age)
{
	Age = age;
}

void Spell::SetInitialChants(float chants)
{
	InitialChants = Life = chants;
}

float Spell::IncreaseLife(float amount)
{
	return Life += amount;
}

float Spell::ReduceLife(float amount)
{
	return Life -= amount;
}

void SpellWithObjects::ToBeDeleted(bool32_t delete_now)
{
	CloseDown();
	Objects.RemoveAll();
	Spell::ToBeDeleted(delete_now);
}

bool32_t SpellWithObjects::ProcessSpellObjectsAndRemoveToBeDeleted()
{
	bool32_t processed = false;
	for (LHLinkedNode<Object*>* node = Objects.GetStart(); node != NULL;)
	{
		Object* object = node->payload;
		node = node->next.Get();
		if (!object->IsAvailable())
		{
			Objects.Remove(object);
		}
		else
		{
			object->ProcessBySpell(this);
			processed = true;
		}
	}
	return processed;
}

bool32_t SpellWithObjects::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadSafe(Objects);
		return true;
	}
	return false;
}

bool32_t SpellWithObjects::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteSafe(Objects);
		return true;
	}
	return false;
}

uint32_t SpellWithObjects::Process()
{
	CoreProcess();
	if (ProcessSpellObjectsAndRemoveToBeDeleted() || ParticleSystem != NULL)
	{
		return PSysInterface::PROCESS_CONTINUE;
	}
	return PSysInterface::PROCESS_FINISHED;
}

float SpellWithObjects::GetImpressivePower()
{
	float             scale = GLandBalance::GetValue(GLandBalance::LAND_BALANCE_IMPRESSIVE_SPELL);
	GMagicEffectInfo* info = GetMagicEffectInfo();
	return GetPower() * info->ImpressiveMultiplier * scale;
}

uint32_t SpellWithObjects::ProcessSpellSeed()
{
	return Spell::ProcessSpellSeed();
}

void SpellWithObjects::CloseDown()
{
	CoreCloseDown();
	if (GetSetObjectsDyingOnCloseDown())
	{
		for (LHLinkedNode<Object*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
		{
			Object* object = node->payload;
			if ((object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
			{
				object->SetDying();
			}
		}
	}
}

void Spell::GetMovementDirection(LHPoint* direction)
{
	*direction = MovementDirection;
}

void Spell::DrawSpellSeed()
{
	if (SpellSeedLink.Get() != NULL)
	{
		SpellSeedLink->DrawFromSpell();
	}
}

uint32_t Spell::ProcessSpellSeed()
{
	if (SpellSeedLink.Get() != NULL && SpellSeedLink->IsAvailable())
	{
		return SpellSeedLink->ProcessFromSpell();
	}
	SpellSeedLink = NULL;
	return PSysInterface::PROCESS_CONTINUE;
}

void Spell::ClearSpellSeedLink()
{
	if (SpellSeedLink.Get() != NULL)
	{
		SpellSeed* seed = SpellSeedLink.Get();
		SpellSeedLink = NULL;
		seed->ClearSpellLink();
	}
}

void Spell::CreateSpellPoint(float amount, int from_hand)
{
	WorshipSite* site = GetWorshipSite();
	if (site == NULL)
	{
		return;
	}
	GameThingWithPos* target = dynamic_cast<GameThingWithPos*>(GetCreator());
	if (target == NULL)
	{
		return;
	}
	if (from_hand)
	{
		HandSpellPointAmount += amount;
		if (HandSpellPointAmount > HandSpellPointThreshold)
		{
			HandSpellPointAmount = 0.0f;
			site->CreateManaPathSprite(SpellCastPos, HandSpellPointThreshold, target);
		}
	}
	else
	{
		SpellPointAmount += amount;
		if (SpellPointAmount > SpellPointThreshold)
		{
			SpellPointAmount = 0.0f;
			site->CreateManaPathSprite(Pos, SpellPointThreshold, target);
		}
	}
}

bool Spell::SpellsNeedContinualPackets(GInterfaceStatus* status)
{
	for (Spell* spell = GGame::g_game->GameLists.spells.Get(); spell != NULL; spell = spell->next)
	{
		if (spell->NeedsContinualPackets(status))
		{
			return true;
		}
	}
	return false;
}

bool Spell::NeedsContinualPackets(GInterfaceStatus* status)
{
	return IsCastFromHand() && !ClosedDown && IsHumanPlayerCasting() && status->GetPlayer() == GetPlayer();
}

bool32_t Spell::IsCastFromHand() const
{
	if (SpellSeedLink.Get() != NULL)
	{
		return SpellSeedLink->GetSpellSeedInfo()->ThrownSpell == false;
	}
	return false;
}

uint8_t Spell::MiniMapActivityGet(uint8_t x, uint8_t z)
{
	bool inMap = x < SPELL_MINI_MAP_SIZE && z < SPELL_MINI_MAP_SIZE;
	if (!inMap)
	{
		return 0;
	}
	return MiniMapActivity[x][z];
}

void Spell::MiniMapActivitySet(MapCoords pos, uint8_t activity)
{
	if (pos.InBounds())
	{
		uint8_t x = pos.MapX() / SPELL_MINI_MAP_CELLS_PER_ENTRY;
		uint8_t z = pos.MapZ() / SPELL_MINI_MAP_CELLS_PER_ENTRY;
		if (z < SPELL_MINI_MAP_SIZE && x < SPELL_MINI_MAP_SIZE)
		{
			MiniMapActivity[x][z] = activity;
		}
	}
}

void Spell::ProcessMiniMap()
{
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		for (uint32_t z = 0; z < SPELL_MINI_MAP_SIZE; z++)
		{
			for (uint32_t x = 0; x < SPELL_MINI_MAP_SIZE; x++)
			{
				if (MiniMapActivity[x][z] > 0)
				{
					if (MiniMapActivity[x][z] <= MiniMapActivityDecay)
					{
						MiniMapActivity[x][z] = 0;
					}
					else
					{
						MiniMapActivity[x][z] -= MiniMapActivityDecay;
					}
				}
			}
		}
		MiniMapActivityDecay = SPELL_MINI_MAP_DECAY_STEP;
	}
	else if (MiniMapActivityDecay < SPELL_MINI_MAP_DECAY_MAX)
	{
		MiniMapActivityDecay += SPELL_MINI_MAP_DECAY_STEP;
	}
}

float Spell::GetImpressiveValue(Living* living, Reaction* reaction)
{
	float scale = GLandBalance::GetValue(GLandBalance::LAND_BALANCE_IMPRESSIVE_SPELL);
	float value = reaction->GetDefaultReactionMultiplier(living) * GetMagicEffectInfo()->ImpressiveMultiplier * scale;
	float distance = GUtils::GetDistanceInMetres(living->Pos, Pos);
	float belief = GBelief::DistanceChangeToBelief(distance, reaction->GetInfo()->MaxReactionDistance);
	float power = GetPower();
	return living->GetBoredomMultiplier(reaction) * power * belief * value;
}

float Spell::GetUpdateOfBoredomValue(Reaction* reaction, GameThingWithPos* reactor)
{
	return GameThingWithPos::GetUpdateOfBoredomValue(reaction, reactor);
}

float Spell::GetTribalPower()
{
	return GetMagicEffectInfo()->GetTribalPower(GetPlayer());
}

TRIBE_TYPE Spell::GetTribalPowerTribe()
{
	return GetMagicEffectInfo()->GetTribalPowerTribe(GetPlayer());
}

void Spell::CreatureNoticesPlayerCastingSpell(const MapCoords& pos)
{
	for (uint32_t i = 0; i < 2; i++)
	{
		CREATURE_DESIRES desire = (&GetMagicEffectInfo()->PerceivedPlayerDesire)[i];
		if (desire < NUM_CREATURE_DESIRES)
		{
			GetPlayer()->MakeCreatureEmpathiseWithPlayer(desire, 1.0f, pos);
		}
	}
	TOWN_DESIRE_INFO townDesire = GetMagicEffectInfo()->PerceivedPlayerTownDesire;
	if (townDesire < NUM_CREATURE_DESIRES)
	{
		GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(townDesire, 1.0f, pos);
	}
}

Spell* Spell::FindSpellWithinRadius(MAGIC_TYPE type, const MapCoords& pos, float radius)
{
	for (Spell* spell = GGame::g_game->GameLists.spells.Get(); spell != NULL; spell = spell->next)
	{
		if (spell->IsAvailable() == true && spell->magic_type == type &&
		    GUtils::GetDistanceInMetres(spell->Pos, pos) < radius)
		{
			return spell;
		}
	}
	return NULL;
}

Spell* Spell::FindNearestSpellOrShieldWithinRadius(const MapCoords& pos, float radius)
{
	Spell* nearest = NULL;
	float  nearestDistance = 0.0f;
	for (Spell* spell = GGame::g_game->GameLists.spells.Get(); spell != NULL; spell = spell->next)
	{
		if (spell->IsAvailable() == true)
		{
			float distance = GUtils::GetDistanceInMetres(spell->Pos, pos);
			if (distance < radius)
			{
				if (nearest == NULL || distance < nearestDistance)
				{
					nearest = spell;
					nearestDistance = radius;
				}
			}
		}
	}
	if (nearest != NULL)
	{
		return nearest;
	}
	return SpellShield::IsPointInAShield(pos, (SHIELD_TYPE)(SHIELD_TYPE_PHYSICAL | SHIELD_TYPE_MAGIC));
}

HELP_TEXT Spell::GetQueryFirstEnumText()
{
	return GetMagicEffectInfo()->HelpEnum;
}

HELP_TEXT Spell::GetQueryLastEnumText()
{
	return GetMagicEffectInfo()->LastHelpEnum;
}

uint32_t Spell::GetFOVHelpMessageSet()
{
	return GetMagicEffectInfo()->FOVHelpMessageSet;
}

uint32_t Spell::GetFOVHelpCondition()
{
	return GetMagicEffectInfo()->FOVHelpCondition;
}

GInterfaceStatus* Spell::GetInterfaceStatus()
{
	return InterfaceStatus.Get();
}

void Spell::SetHasAlreadyBeenLearnedFrom(bool learned)
{
	if (SpellSeedLink.Get() != NULL)
	{
		SpellSeedLink->HasAlreadyBeenLearnedFrom = learned;
	}
}

bool Spell::GetHasAlreadyBeenLearnedFrom()
{
	if (SpellSeedLink.Get() != NULL)
	{
		return SpellSeedLink->HasAlreadyBeenLearnedFrom;
	}
	return false;
}

bool32_t Spell::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		uint32_t check = SPELL_SAVE_CHECK_PARTICLE_SYSTEM;
		file.WriteIt(check);
		file.WritePtr((GameThing*)ParticleSystem);
		check = SPELL_SAVE_CHECK_REACTION;
		file.WriteIt(check);
		file.WritePtr((GameThing*)SpellReaction.Get());
		file.WriteIt(MovementDirection);
		file.WriteIt(SpellCastPos);
		file.WriteIt(Velocity);
		file.WriteIt(Life);
		file.WriteIt(InitialChants);
		file.WriteIt(ClosedDown);
		file.WriteIt(MyInterfaceCasting);
		file.WriteIt(CreatureCasting);
		file.WriteIt(HumanPlayerCasting);
		file.WriteIt(ProcessInfo);
		file.WriteIt(TimeRemaining);
		file.WriteIt(Free);
#ifdef VERSION_BW1WCI
		file.WriteIt(CreatesReaction);
#else
		file.WriteIt(field_0x5d);
#endif
		file.WritePtr(creator.Get());
		file.WritePtr(Player.Get());
		file.WritePtr((GameThing*)InterfaceStatus.Get());
		file.WritePtr((GameThing*)SpellSeedLink.Get());
		file.WriteIt(magic_type);
		file.WriteIt(Age);
		file.WriteIt(SpellMagnitude);
		file.WriteIt(StrengthMult);
		file.WriteIt(InitialCastPos);
		file.WriteIt(HandSpellPointAmount);
		file.WriteIt(SpellPointAmount);
		return true;
	}
	return false;
}

bool32_t Spell::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		uint32_t check;
		file.ReadIt(check);
		file.ReadPtr((GameThing**)&ParticleSystem);
		file.ReadIt(check);
		file.ReadPtr((GameThing**)&SpellReaction);
		file.ReadIt(MovementDirection);
		file.ReadIt(SpellCastPos);
		file.ReadIt(Velocity);
		file.ReadIt(Life);
		file.ReadIt(InitialChants);
		file.ReadIt(ClosedDown);
		file.ReadIt(MyInterfaceCasting);
		file.ReadIt(CreatureCasting);
		file.ReadIt(HumanPlayerCasting);
		file.ReadIt(ProcessInfo);
		file.ReadIt(TimeRemaining);
		file.ReadIt(Free);
#ifdef VERSION_BW1WCI
		file.ReadIt(CreatesReaction);
#else
		file.ReadIt(field_0x5d);
#endif
		file.ReadPtr((GameThing**)&creator);
		file.ReadPtr((GameThing**)&Player);
		file.ReadPtr((GameThing**)&InterfaceStatus);
		file.ReadPtr((GameThing**)&SpellSeedLink);
		file.ReadIt(magic_type);
		file.ReadIt(Age);
		file.ReadIt(SpellMagnitude);
		file.ReadIt(StrengthMult);
		file.ReadIt(InitialCastPos);
		file.ReadIt(HandSpellPointAmount);
		file.ReadIt(SpellPointAmount);
		return true;
	}
	return false;
}
