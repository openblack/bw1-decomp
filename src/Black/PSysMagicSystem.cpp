#include "ZeroPointConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "PSysModifiers.h"
#include "GJAnimVolFX.h"
#include "PSysRules.h"
#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include "GJUtils.h"
#include "GJVnoise.h"
#include "GLightSheet.h"
#include "Camera.h"
#include "Game.h"
#include "Game3DObject.h"
#include "Landscape.h"
#include "Particle3DSprite.h"
#include "ParticleCreator.h"
#include "ParticlePlayerSymbol.h"
#include "Player.h"
#include "PlayerSymbolSprite.h"
#include "PSysAtomCore.h"
#include "PSysGlobal.h"
#include "PSysInterface.h"
#include "PSysManager.h"
#include "PSysProcessInfo.h"
#include "SpellPointInf.h"
#include "SpriteBank.h"
#include "TotemStatue.h"
#include "Town.h"
#include "TownCentre.h"
#include <Lionhead/LH3DLib/development/InfluenceCircle.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 1)
#endif

#define MANA_PATH_MAX_ATOMS        100
#define MANA_PATH_MIN_DISTANCE     0.01f
#define MANA_PATH_NOISE_RANGE      0.8f
#define MANA_PATH_NOISE_MIN        0.6f
#define MANA_PATH_NOISE_MAX_OFFSET 256.0f
#define MANA_PATH_NOISE_FADE_TIME  0.2f

#define BELIEF_SPRITE_MAX_COUNT        400
#define BELIEF_SPRITE_SEED_SCALE       0.3f
#define BELIEF_SPRITE_SCALE_PHASE      0.23f
#define BELIEF_SPRITE_RISE_VARIATIONS  13
#define BELIEF_SPRITE_RISE_STEP        0.083f
#define BELIEF_SPRITE_REMOVE_DELAY     0.3f
#define TOWN_BELIEF_ATOM_SCALE         1.5f
#define TOWN_BELIEF_ANGLE_SPEED_SCALE  0.846f
#define TOWN_BELIEF_INFLUENCE_SCALE    3.0f
#define TOWN_BELIEF_INFLUENCE_ALPHA    0x14000000
#define PSYS_SECONDS_PER_MILLISECOND   0.001f
#define LIGHT_SHEET_WAVE_HEIGHT        10.0f
#define LIGHT_SHEET_SCALE_FACTOR       1.1f
#define LIGHT_SHEET_NUM_SAMPLES        32
#define LIGHT_SHEET_NEUTRAL_COLOUR     0xff777777
#define PLAYER_SYMBOL_FRAMES_PER_ROW   4
#define PLAYER_SYMBOL_FRAME_COUNT      32.0f
#define PLAYER_SYMBOL_GLOW_ANGLE_SPEED 0.002f
#define PLAYER_SYMBOL_HALO_ALPHA       100

// BW1W120 00c0436c BW1M119 019920bc
static long AnimVolFXMaterial = 2;
// BW1W120 00c04370 BW1M119 019920c0
static float AnimVolFXSpeedU = 0.3f;
// BW1W120 00c04374 BW1M119 019920c4
static float AnimVolFXSpeedV = 0.31f;
// BW1W120 00c04378 BW1M119 019920c8
static float AnimVolFXIntensity = 0.8f;
// BW1W120 00c0437c BW1M119 019920cc
static float AnimVolFXTextureFracU = 0.7f;
// BW1W120 00c04380 BW1M119 019920d0
static float AnimVolFXTextureFracV = 0.2f;
// BW1W120 00c04384 BW1M119 019920d4
static uint8_t AnimVolFXAlpha = 0xff;
// BW1W120 00d4ed34 BW1M119 01b429dc
static uint8_t AnimVolFXSpecular;
// BW1W120 00d4ed30 BW1M119 01b42a60
static long NumBeliefSprites;

// BW1W120 00936fc4 BW1M119 01651770
static const float OneOverAtomRandomSeedCount = 1.0f / ATOM_CORE_RANDOM_SEED_COUNT;
// BW1W120 00936fd4 BW1M119 01651738
static const float TownBeliefMaxViewScale = 10.0f;

SpellPointInf::SpellPointInf(const LHPoint& to, float speed, const LHPoint& from, unsigned long colour)
	: Colour(colour), From(from), To(to), Speed(speed)
{
}

void UR_ManaPathNew::AtomData::InitNoise(const UR_ManaPathNew* rule)
{
	NoiseFrequency = (PSysManager::PSysFloatRand(MANA_PATH_NOISE_RANGE) + MANA_PATH_NOISE_MIN) * rule->NoiseFrequency;
	NoiseAmplitude = (PSysManager::PSysFloatRand(MANA_PATH_NOISE_RANGE) + MANA_PATH_NOISE_MIN) * rule->NoiseAmplitude;
	NoiseOffset = PSysManager::PSysFloatRand(1.0f) * MANA_PATH_NOISE_MAX_OFFSET;
}

bool UR_ManaPathNew::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	SpellTargets& targets = collection->Manager->Targets;
	while (targets.GetNumObjects() > 0)
	{
		GameThing*     target = targets.TakeTargetGameThing();
		SpellPointInf* inf = dynamic_cast<SpellPointInf*>(target);
		if (inf != NULL)
		{
			if (collection->Atoms.GetCount() < MANA_PATH_MAX_ATOMS)
			{
				AtomCore* atom = AtomCore::Create();
				collection->InitNewAtom(atom, NextGroups);
				atom->Particle = PCreator->CreateParticle(atom);
				AtomData* data;
				atom->GetModifierData(this, data);
				data->InitNoise(this);
				data->Start = inf->From;
				data->End = inf->To;
				LH3DColor colour = inf->Colour;
				atom->Colour =
					(atom->Colour.GetColor() & LH3D_COLOR_ALPHA_MASK) | (((colour.r << 8) | colour.g) << 8) | colour.b;
				LHPoint direction = data->End - data->Start;
				direction.y = 0.0f;
				data->Distance = direction.Normalize();
				data->Side = LHPoint(direction.z, 0.0f, -direction.x);
				LHPoint tangent = data->End - data->Start;
				tangent.SetSize(TimeToTravel * GlowPosSpeed);
				data->Path.InitParams(data->Start, data->End, tangent, tangent);
				atom->SetAngleY((float)atan2(direction.z, direction.x) + HALF_PI_F);
				if ((float)fabs(data->Distance) < MANA_PATH_MIN_DISTANCE)
				{
					collection->DeleteFromAtomList(atom);
				}
			}
			delete inf;
		}
	}
	GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms);
	while (!atom.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next(atom);
		next++;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (data->PathFraction > 1.0f)
		{
			collection->DeleteFromAtomList(atom.GetRef());
		}
		else
		{
			UpdatePos(atom.GetRef(), data);
		}
		atom = next;
	}
	return true;
}

inline float LinterpRange(float x, float x0, float x1, float y0, float y1)
{
	if (x >= x0 && x <= x1)
	{
		return y0 + (x - x0) * (y1 - y0) / (x1 - x0);
	}
	return x < x0 ? y0 : y1;
}

void UR_ManaPathNew::UpdatePos(AtomCore* core, AtomData* data) const
{
	float age = core->GetAtomAge();
	if (UseConstantSpeed)
	{
		data->PathFraction = age * GlowPosSpeed / data->Distance;
	}
	else
	{
		data->PathFraction = age / TimeToTravel;
	}
	float   fraction = boundf(0.0f, data->PathFraction, 1.0f);
	LHPoint pos;
	if (UseConstantSpeed)
	{
		GJUtils::Linterp(data->Start, data->End, fraction, &pos);
	}
	else
	{
		pos = data->Path.EvalAtT(data->PathFraction);
	}
	if (PSysGlobal::ApplyManaPathNoise)
	{
		float noisePos = data->NoiseFrequency * data->Distance * fraction + data->NoiseOffset;
		float noise = Noise::VSNoise1To1(noisePos);
		float fadeTime = MANA_PATH_NOISE_FADE_TIME;
		if (fraction < fadeTime)
		{
			noise *= LinterpRange(fraction, 0.0f, fadeTime, 0.0f, 1.0f);
		}
		else if (fraction > 1.0f - fadeTime)
		{
			noise *= LinterpRange(fraction, 1.0f - fadeTime, 1.0f, 1.0f, 0.0f);
		}
		noise *= data->NoiseAmplitude;
		pos += data->Side * noise;
		pos.y = LH3DIsland::GetAltitude(pos) + Height;
	}
	core->SetLocalPos(pos);
}

GJVector<UR_BeliefSprite::BeliefSpriteInf> UR_BeliefSprite::BeliefSprites;

void PSysGlobal::CreateBeliefSprite(GameThingWithPos* thing, const LHPoint& point, long value, unsigned long color)
{
	if (ProcessBeliefSprites == true && NumBeliefSprites < BELIEF_SPRITE_MAX_COUNT)
	{
		UR_BeliefSprite::BeliefSpriteInf sprite;
		sprite.Position.Set(point);
		sprite.Value = value;
		sprite.Colour = color;
		UR_BeliefSprite::BeliefSprites.PushBack(sprite);
	}
}

void UR_BeliefSprite::OnClearMap()
{
	BeliefSprites.Clear();
}

bool UR_BeliefSprite::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	while (BeliefSprites.GetSize() != 0)
	{
		BeliefSpriteInf sprite;
		BeliefSprites.Pop(&sprite);
		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = PCreator->CreateParticle(atom);
		AtomData* data;
		atom->GetModifierData(this, data);
		data->Origin = sprite.Position;
		data->Alpha = (uint8_t)FloatToInt(GJUtils::Linterp(
			(float)AlphaMin, (float)AlphaMax,
			boundf(0.0f, (float)(sprite.Value - ValueAlphaMin) / (float)(ValueAlphaMax - ValueAlphaMin), 1.0f)));
		atom->SetScale(1.0f);
		atom->Colour = (atom->Colour.GetColor() & LH3D_COLOR_ALPHA_MASK) | (sprite.Colour & LH3D_COLOR_RGB_MASK);
		atom->SetLocalPos(sprite.Position);
		if (sprite.Value > ValueAlphaMin)
		{
			atom->StartSound(SoundOfBelief);
		}
	}
	float oneOverAgeAtMaxOffset = 1.0f / AgeAtMaxOffset;
	float oneOverFadeTime = 1.0f / (FadeTimeEnd - FadeTimeStart);

	GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms);
	while (!atom.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next(atom);
		next++;
		AtomData* data;
		atom->GetModifierData(this, data);
		float   age = atom->GetAtomAge();
		float   time = age * NoiseFreq;
		float   x1 = time + atom->RandomSeed;
		float   x2 = time * 2.0f + atom->RandomSeed;
		float   xHigh = Noise::VSNoise1To1(x2);
		float   noiseX = Noise::VSNoise1To1(x1) + xHigh * 0.5f;
		float   z1 = time + atom->RandomSeed * BELIEF_SPRITE_SEED_SCALE;
		float   z2 = time * 2.0f + atom->RandomSeed * BELIEF_SPRITE_SEED_SCALE;
		float   zHigh = Noise::VSNoise1To1(z2);
		float   noiseZ = Noise::VSNoise1To1(z1) + zHigh * 0.5f;
		LHPoint wiggle(noiseX, 0.0f, noiseZ);
		wiggle *= GJUtils::Linterp(0.0f, MaxWiggleOffset, boundf(0.0f, age * oneOverAgeAtMaxOffset, 1.0f));
		float riseSpeed = ((float)(atom->RandomSeed % BELIEF_SPRITE_RISE_VARIATIONS) * BELIEF_SPRITE_RISE_STEP *
		                       BELIEF_SPRITE_SEED_SCALE +
		                   1.0f) *
		                  RiseSpeed;
		atom->SetLocalPos(LHPoint(0.0f, riseSpeed, 0.0f) * age + data->Origin + wiggle);
		float fade;
		if (age > FadeTimeStart)
		{
			fade = boundf(0.0f, (age - FadeTimeStart) * oneOverFadeTime, 1.0f);
		}
		else
		{
			fade = 0.0f;
		}
		atom->SetAlpha(FloatToInt(GJUtils::Linterp((float)data->Alpha, 0.0f, fade)));
		if (atom->Particle->IsParticle3DSprite() != NULL)
		{
			float scaleSeed = atom->RandomSeed;
			float angle = scaleSeed * BELIEF_SPRITE_SCALE_PHASE +
			              (scaleSeed * OneOverAtomRandomSeedCount * BELIEF_SPRITE_SEED_SCALE + 1.0f) *
			                  atom->GetAtomAge() * ScaleFreq;
			float wave = (float)sin(angle);
			atom->SetStretchHeight(GJUtils::Linterp(ScaleMin, ScaleMax, wave * 0.5f + 1.0f));
		}
		if (atom->GetAtomAge() > FadeTimeEnd + BELIEF_SPRITE_REMOVE_DELAY)
		{
			collection->DeleteFromAtomList(atom.GetRef());
		}
		atom = next;
	}
	return true;
}

void TownCentre::CreatePSys()
{
	if (psys != NULL)
	{
		delete psys;
		psys = NULL;
	}
	psys = PSysInterface::Create(NULL, PARTICLE_TYPE_TOWN_BELIEF, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f),
	                             1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	if (psys != NULL)
	{
		psys->AddTarget(this);
	}
	ProcessPSys();
}

void TownCentre::DeletePSys()
{
	if (psys != NULL)
	{
		delete psys;
		psys = NULL;
	}
}

void TownCentre::ProcessPSys()
{
	if (psys != NULL)
	{
		PSysProcessInfo info;
		psys->Process(info);
	}
}

void TownCentre::DrawPSys()
{
	GPlayer* player = GetPlayer();
	if (player != NULL && InfluenceCircle::g_b_valid[player->GetPlayerNumber()])
	{
		LHPoint cameraPos;
		GGame::g_game->GetCamera()->GetPosition(cameraPos);
		LHPoint centre = Game3dObject->GetMesh()->BoundingBox.centre;
		Game3dObject->matrix.TransformPoint(centre);
		LHPoint direction = cameraPos - centre;
		float   angle = (float)atan2(direction.z, direction.x);
		angle += HALF_PI_F;
		LHMatrix matrix;
		matrix.SetRotationY(angle);
		matrix.PreScale(1.0f, TOWN_BELIEF_INFLUENCE_SCALE, 1.0f);
		matrix.SetTranslateOnly(centre);
		GameObject->matrix = matrix;
		GameObject->scale = TOWN_BELIEF_INFLUENCE_SCALE;
		unsigned long colour = (player->GetPlayerColour() & LH3D_COLOR_RGB_MASK) | TOWN_BELIEF_INFLUENCE_ALPHA;
		GameObject->SetColorSpecular(colour, 0);
		GameObject->SetDrawWithGlobalAlpha(true);
		GameObject->AddDrawing();
	}
	if (psys != NULL)
	{
		psys->Draw(true);
	}
}

bool UR_TownCentreBelief::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* collectionData;
	collection->GetModifierData(this, collectionData);
	if (collectionData->FirstUpdate && collection->Manager->Targets.GetNumObjects() != 0)
	{
		collectionData->FirstUpdate = false;
		collectionData->Centre = dynamic_cast<TownCentre*>(collection->Manager->Targets.TakeTargetObject());
		for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
		     player = GGame::g_game->GetNextActivePlayer(player))
		{
			unsigned long playerNumber = player->GetPlayerNumber();
			AtomCore*     atom = AtomCore::Create();
			atom->BaseScale = TOWN_BELIEF_ATOM_SCALE;
			collection->InitNewAtom(atom, NextGroups);
			AtomData* data;
			atom->GetModifierData(this, data);
			data->PlayerNumber = playerNumber;
			atom->Particle = NEW(430) ParticlePlayerSymbol((uint8_t)playerNumber);
			data->Angle = PSysManager::PSysFloatRand(TWO_PI);
			data->Tilt = PSysManager::PSysFloatRand(TWO_PI);
		}
	}
	if (collectionData->Centre.Get() == NULL)
	{
		return true;
	}
	TownCentre* centre = collectionData->Centre.Get();
	if (centre == NULL)
	{
		return true;
	}
	TotemStatue* statue = centre->totem_statue.Get();
	Town*        town = centre->town.Get();
	if (statue == NULL)
	{
		return true;
	}
	if (town == NULL)
	{
		return true;
	}
	LHPoint pos;
	if (statue->Object::Game3dObject != NULL)
	{
		pos = statue->Object::Game3dObject->matrix.GetPos();
	}
	else
	{
		GLandscape::ConvertMapCoordToLandscapePoint(statue->Pos, pos);
	}
	pos.y += statue->GetHeight() + HeightAt1;
	float viewScale = 1.0f;
	if (UseFixedScale)
	{
		viewScale = (LH3DTech::g_camera.pos - pos).GetNorme() * FixedScale;
		viewScale = boundf(1.0f, viewScale, TownBeliefMaxViewScale);
	}
	GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms);
	while (!atom.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next(atom);
		next++;
		AtomData* data;
		atom->GetModifierData(this, data);
		float belief = town->GetBeliefInPlayer(GGame::g_game->GetPlayer((uint32_t)data->PlayerNumber));
		belief = boundf(0.0f, belief, 1.0f);
		int   order = town->GetBeliefOrderForPlayer(data->PlayerNumber);
		float fight = 0.0f;
		float radius;
		float speed;
		float scale;
		if (order == 0)
		{
			radius = 0.0f;
			scale = belief == 0.0f ? 0.0f : GJUtils::Linterp(ScaleAt0, ScaleAt1, belief);
			speed = 0.0f;
		}
		else
		{
			radius = GJUtils::Linterp(RadiusAt0, RadiusAt1, belief);
			speed = GJUtils::Linterp(SpeedAt0, SpeedAt1, belief);
			scale = belief == 0.0f ? 0.0f : GJUtils::Linterp(ScaleAt0, ScaleAt1, belief);
			speed /= radius;
			if (order == 1)
			{
				if (data->TimeToNextFight <= 0.0f)
				{
					data->FightAge += PSysManager::TimeStep;
					if (data->FightAge > data->FightDuration)
					{
						float timeBetweenFights = GJUtils::Linterp(TimeBetweenFightsAt0, TimeBetweenFightsAt1, belief);
						data->TimeToNextFight = timeBetweenFights * PSysManager::PSysFloatRand(0.5f, 1.5f);
						float fightDuration = GJUtils::Linterp(FightDurationAt0, FightDurationAt1, belief);
						data->FightDuration = fightDuration * PSysManager::PSysFloatRand(0.5f, 1.5f);
						data->FightAge = 0.0f;
					}
					float fraction = data->FightAge / data->FightDuration;
					fraction = boundf(0.0f, fraction, 1.0f) * 2.0f - 1.0f;
					fight = 1.0f - fraction * fraction;
				}
				else
				{
					data->TimeToNextFight -= PSysManager::TimeStep;
				}
				speed *= GJUtils::LinterpNoBoundsCheck(1.0f, SpeedUpDuringFight, fight);
			}
		}
		float height = order * HeightPerLevel;
		data->SpeedPhase = fmodf(PSysManager::TimeStep * AngleSpeedPhaseSpeed + data->SpeedPhase, TWO_PI);
		float angleSpeed = ((1.0f + cosf(data->SpeedPhase)) * 0.25f + 0.5f) * speed;
		data->Angle = fmodf(angleSpeed * PSysManager::TimeStep * TOWN_BELIEF_ANGLE_SPEED_SCALE + data->Angle, TWO_PI);
		data->Tilt = fmodf(speed * PSysManager::TimeStep + data->Tilt, TWO_PI);
		LHPoint direction(cosf(data->Tilt) * cosf(data->Angle), sinf(data->Angle),
		                  sinf(data->Tilt) * cosf(data->Angle));
		LHPoint offset = direction * radius;
		offset.y += (1.0f - fight) * height;
		atom->SetLocalPos(pos + offset * viewScale);
		atom->SetScale(scale);
		for (GJDoubleLinkList<AtomCollection>::Iterator child(atom->GetSubCollections()); !child.IsFinished(); child++)
		{
			if (child->Group == GroupFightSparkle)
			{
				float fraction = boundf(0.0f, fight, 1.0f) * 2.0f - 1.0f;
				child->Alpha = (uint8_t)((1.0f - fraction * fraction) * LH3D_COLOR_CHANNEL_MAX);
				child->ShouldBeEmitting = fight > FightFracWhenEmitting;
			}
		}
		atom = next;
	}
	return true;
}

uint32_t UR_LightSheetOnObject::AtomData::GetSaveType()
{
	return GAME_THING_TYPE_UR_LIGHT_SHEET_ON_OBJECT_ATOM_DATA;
}

uint32_t UR_VolFXOnObject::AtomData::GetSaveType()
{
	return GAME_THING_TYPE_UR_VOL_FX_ON_OBJECT_ATOM_DATA;
}

char* UR_LightSheetOnObject::AtomData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

char* UR_VolFXOnObject::AtomData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

UR_LightSheetOnObject::AtomData::~AtomData()
{
	if (Previous != NULL)
	{
		Previous->Next = Next;
	}
	else
	{
		List.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	List.Count--;
	Next = NULL;
	Previous = NULL;
}

GJDoubleLinkList<UR_LightSheetOnObject::AtomData> UR_LightSheetOnObject::AtomData::List;

UR_LightSheetOnObject::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Previous(NULL), Next(NULL)
{
	Sheet = NULL;
	Colour = LH3D_COLOR_WHITE;
	List.InsertIntoList(this);
}

UR_LightSheetOnObject::UR_LightSheetOnObject(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	RadiusFP = NULL;
	DefaultRadius = 20.0f;
	NumAtoms = 1;
}

bool UR_LightSheetOnObject::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	CollectionData* collectionData;
	collection->GetModifierData(this, collectionData);
	if (collectionData->FirstUpdate)
	{
		collectionData->FirstUpdate = false;
		for (int i = 0; i < NumAtoms; i++)
		{
			AtomCore* newAtom = AtomCore::Create();
			newAtom->Particle = PCreator->CreateParticle(newAtom);
			collection->InitNewAtom(newAtom, NextGroups);
			AtomData* newData;
			newAtom->GetModifierData(this, newData);
			GPlayer*  player = collection->Manager->GetPlayer();
			LH3DColor colour = player != NULL ? player->GetPlayer3DColor() : LH3DColor(LIGHT_SHEET_NEUTRAL_COLOUR);
			newData->Colour = colour.GetColor();
		}
	}
	GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms);
	while (!atom.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next(atom);
		next++;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (data->Sheet == NULL)
		{
			float radius = RadiusFP != NULL ? RadiusFP->GetValue() : DefaultRadius;
			data->Sheet =
				NEW(654) GLightSheet(LHPoint(atom->GetLocalPos()), radius, LH3DColor(0xff, 0xff, 0xff, 0xff),
			                         LIGHT_SHEET_WAVE_HEIGHT, LIGHT_SHEET_SCALE_FACTOR, LIGHT_SHEET_NUM_SAMPLES);
		}
		GLightSheet* sheet = data->Sheet;
		if (sheet != NULL)
		{
			uint32_t colour = data->Colour;
			uint8_t  alpha = atom->GetAlpha();
			uint32_t a = (colour >> 24) * alpha >> 8;
			uint32_t r = ((colour >> 16) & LH3D_COLOR_CHANNEL_MAX) * alpha >> 8;
			uint32_t g = ((colour >> 8) & LH3D_COLOR_CHANNEL_MAX) * alpha >> 8;
			uint32_t b = (colour & LH3D_COLOR_CHANNEL_MAX) * alpha >> 8;
			sheet->SetColour((a << 24) | (r << 16) | (g << 8) | b);
		}
		atom = next;
	}
	return true;
}

void UR_LightSheetOnObject::DrawLightSheets()
{
	for (AtomData* data = AtomData::List.First; data != NULL; data = data->Next)
	{
		if (data->Sheet != NULL)
			data->Sheet->Draw();
	}
}

UR_VolFXOnObject::AtomData::~AtomData()
{
	if (Previous != NULL)
	{
		Previous->Next = Next;
	}
	else
	{
		List.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	List.Count--;
	Next = NULL;
	Previous = NULL;
	if (VolFX != NULL)
	{
		VolFX->Release();
	}
}

GJDoubleLinkList<UR_VolFXOnObject::AtomData> UR_VolFXOnObject::AtomData::List;

UR_VolFXOnObject::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Previous(NULL), Next(NULL)
{
	Init();
}

void UR_VolFXOnObject::AtomData::Init()
{
	VolFX = NULL;
	List.InsertIntoList(this);
}

UR_VolFXOnObject::UR_VolFXOnObject(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	MatInd = 2;
	AnimSpeedU = 0.25f;
	AnimSpeedV = 0.16f;
	ZoomProportionMin = 0.1f;
	ZoomProportionMax = 1.0f;
	TextFracU = 0.18f;
	TextFracV = 0.16f;
	Alpha = 207;
	UsePlayerColor = false;
	SetAlphaFromStrength = false;
}

void UR_VolFXOnObject::DrawVolFXs()
{
	for (AtomData* data = AtomData::List.First; data != NULL; data = data->Next)
	{
		LH3DGJAnimVolFX* volFX = data->VolFX;
		if (volFX != NULL)
		{
			volFX->Update(LH3DTech::GetGameTimeInc() * PSYS_SECONDS_PER_MILLISECOND);
			volFX->AddDrawing();
		}
	}
}

LH3DGJAnimVolFX* UR_VolFXOnObject::CreateVolFX(LH3DObject* object) const
{
	if (object == NULL)
	{
		return NULL;
	}
	LH3DGJAnimVolFX* volFX =
		LH3DGJAnimVolFX::Create(object, GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)MatInd));
	if (volFX != NULL)
	{
		volFX->SetUSpeed(AnimSpeedU);
		volFX->SetVSpeed(AnimSpeedV);
		volFX->SetIntensity(ZoomProportionMin);
		volFX->SetTextureFracU(TextFracU);
		volFX->SetTextureFracV(TextFracV);
	}
	return volFX;
}

bool UR_VolFXOnObject::ModifyAtomCollection(AtomCollection* collection) const
{
	SpellTargets& targets = collection->Manager->Targets;
	while (targets.GetNumObjects() > 0)
	{
		GameThingWithPos* target = targets.TakeTargetObject();
		Object*           object = dynamic_cast<Object*>(target);
		if (object == NULL || PCreator == NULL)
		{
			return false;
		}
		LH3DObject* object3D = object->Game3dObject;
		if (object3D != NULL)
		{
			AtomCore* newAtom = AtomCore::Create();
			newAtom->Particle = PCreator->CreateParticle(newAtom);
			collection->InitNewAtom(newAtom, NextGroups);
			AtomData* newData;
			newAtom->GetModifierData(this, newData);
			newData->Target = object;
			newData->VolFX = CreateVolFX(object3D);
		}
	}
	GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms);
	while (!atom.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next(atom);
		next++;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (data->Target.Get() == NULL || !data->Target.IsValid())
		{
			collection->DeleteFromAtomList(atom.GetRef());
		}
		else
		{
			if (data->VolFX == NULL)
			{
				data->VolFX = CreateVolFX(data->Target.Get()->Game3dObject);
			}
			LH3DGJAnimVolFX* volFX = data->VolFX;
			if (volFX != NULL)
			{
				float         strength = boundf(0.0f, collection->Manager->ProcessInfo.Strength, 1.0f);
				unsigned long alpha = Alpha;
				if (SetAlphaFromStrength)
				{
					alpha = (unsigned long)(alpha * strength);
				}
				else
				{
					volFX->SetIntensity(GJUtils::Linterp(ZoomProportionMin, ZoomProportionMax, strength) *
					                    atom->GetScale());
				}
				GPlayer*      player;
				unsigned long colour;
				if (UsePlayerColor && (player = collection->Manager->GetPlayer()) != NULL)
				{
					colour = (player->GetPlayerColour() & LH3D_COLOR_RGB_MASK) |
					         (collection->Alpha * alpha / LH3D_COLOR_CHANNEL_MAX) << 24;
				}
				else
				{
					colour = (collection->Alpha * alpha / LH3D_COLOR_CHANNEL_MAX) << 24 | LH3D_COLOR_RGB_MASK;
				}
				volFX->SetColorSpecular(colour, atom->Specular);
			}
		}
		atom = next;
	}
	return true;
}

LHListHead<GJAnimVolFX> GJAnimVolFX::List;

GJAnimVolFX::GJAnimVolFX(GameThing* owner, LH3DObject* object)
{
	Owner = owner;
	field_0x20 = 0;
	if (object != NULL)
	{
		AnimVolFXMaterial %= GlobalTextures::VOL_FX_MAT_TYPE_COUNT;
		VolFX = LH3DGJAnimVolFX::Create(
			object, GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)AnimVolFXMaterial));
		if (VolFX != NULL)
		{
			VolFX->SetUSpeed(AnimVolFXSpeedU);
			VolFX->SetVSpeed(AnimVolFXSpeedV);
			VolFX->SetIntensity(AnimVolFXIntensity);
			VolFX->SetTextureFracU(AnimVolFXTextureFracU);
			VolFX->SetTextureFracV(AnimVolFXTextureFracV);
		}
	}
	List.AddToFirst(this);
}

#if !defined(VERSION_BW1W100)
GJAnimVolFX::~GJAnimVolFX()
{
	List.Remove(this);
}
#endif

void GJAnimVolFX::ProcessAll()
{
	FOREACH_LH_LIST_HEAD_SAFE(GJAnimVolFX, node, List)
	{
		node->Process();
	}
}

void GJAnimVolFX::DrawAll()
{
	FOREACH_LH_LIST_HEAD_SAFE(GJAnimVolFX, node, List)
	{
		node->Draw();
	}
}

void GJAnimVolFX::Reset()
{
	FOREACH_LH_LIST_HEAD_SAFE(GJAnimVolFX, node, List)
	{
#ifdef VERSION_BW1W120
		delete node;
#else
		delete (PSysBase*)node;
#endif
	}
}

void GJAnimVolFX::Process()
{
	if (Owner->IsAvailable() != true)
		delete this;
}

void GJAnimVolFX::Draw()
{
	if (VolFX != NULL)
	{
		VolFX->Material = GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)AnimVolFXMaterial);
		VolFX->SetUSpeed(AnimVolFXSpeedU);
		VolFX->SetVSpeed(AnimVolFXSpeedV);
		VolFX->SetIntensity(AnimVolFXIntensity);
		VolFX->SetTextureFracU(AnimVolFXTextureFracU);
		VolFX->SetTextureFracV(AnimVolFXTextureFracV);
		VolFX->SetColorSpecular(AnimVolFXAlpha << 24 | LH3D_COLOR_RGB_MASK,
		                        LH3D_BLEND_COLOR(0, LH3D_COLOR_RGB_MASK, AnimVolFXSpecular));
		VolFX->Update(LH3DTech::GetGameTimeInc() * PSYS_SECONDS_PER_MILLISECOND);
		VolFX->AddDrawing();
	}
}

GJAnimVolFX* GJAnimVolFX::Find(GameThing* owner)
{
	FOREACH_LH_LIST_HEAD(GJAnimVolFX, node, List)
	{
		if (node->Owner == owner)
		{
			return node;
		}
	}
	return NULL;
}

void GJAnimVolFX::Remove(GameThing* owner)
{
	FOREACH_LH_LIST_HEAD(GJAnimVolFX, node, List)
	{
		if (node->Owner == owner)
		{
			delete node;
			return;
		}
	}
}

void GJAnimVolFX::Create(Object* object)
{
	LH3DObject* object3D = object->Game3dObject;
	if (object3D != NULL)
	{
		NEW(999) GJAnimVolFX(object, object3D);
	}
}

// BW1W120 00937534 BW1M119 01651714
static const float PlayerSymbolGlowFrameSpeed = 23.0f * PSYS_SECONDS_PER_MILLISECOND;
// BW1W120 00937538 BW1M119 0165170c
static const float PlayerSymbolHaloFrameSpeed = 20.0f * PSYS_SECONDS_PER_MILLISECOND;

PlayerSymbolSprite* PlayerSymbolSprite::Create(uint8_t player_number)
{
	PlayerSymbolSprite* sprite = NEW(1007) PlayerSymbolSprite();
	if (sprite != NULL)
	{
		sprite->SetPlayer(player_number);
	}
	return sprite;
}

PlayerSymbolSprite::PlayerSymbolSprite()
{
	HaloFrame = 0.0f;
	GlowFrame = 0.0f;
	GlowAngle = 0.0f;
	Halo = Symbol = NULL;
	Colour = LH3D_COLOR_WHITE;
	Halo = SpriteBank::CreateSprite(true);
	Halo->SetMaterial(GlobalTextures::GetAdditiveSmokeMaterial());
	Symbol = SpriteBank::CreateSprite(true);
	Symbol->FramesPerRow = PLAYER_SYMBOL_FRAMES_PER_ROW;
	Symbol->SetMaterial(GlobalTextures::GetAdditiveSmokeMaterial());
	SetAlphaColor(LH3D_COLOR_WHITE);
}

PlayerSymbolSprite::~PlayerSymbolSprite()
{
	if (Halo != NULL)
	{
		Halo->Release();
		Halo = NULL;
	}
	if (Symbol != NULL)
	{
		Symbol->Release();
		Symbol = NULL;
	}
}

void PlayerSymbolSprite::SetPlayer(uint8_t player_number)
{
	Colour = GPlayer::PlayerColours[GetRemapedPlayer(player_number)] | LH3D_COLOR_ALPHA_MASK;
	Symbol->SetFrame(player_number);
	Symbol->SetMaterial(GlobalTextures2::GetPlayerSymbolMaterial());
	SetAlphaColor(LH3D_COLOR_WHITE);
}

void PlayerSymbolSprite::SetAlphaColor(uint32_t color)
{
	uint32_t modulated = GJUtils::ModulateColor(Colour, color);
	Symbol->colour = modulated;
	uint32_t haloAlpha = (modulated >> 24) * PLAYER_SYMBOL_HALO_ALPHA << 16;
	Halo->colour = (modulated & LH3D_COLOR_RGB_MASK) | (haloAlpha & LH3D_COLOR_ALPHA_MASK);
}

void PlayerSymbolSprite::Release()
{
	delete this;
}

void PlayerSymbolSprite::SetScale(float scale)
{
	Halo->Size = scale * PLAYER_SYMBOL_HALO_SCALE;
	Symbol->Size = scale;
}

void PlayerSymbolSprite::SetPos(const LHPoint& pos)
{
	Symbol->pos = pos;
	Halo->pos = Symbol->pos;
}

void PlayerSymbolSprite::AddDrawing()
{
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&PlayerSymbolSprite::Draw,
	                                  LH3DTech::GetValueForZSorter(Symbol->pos), 0);
}

void PlayerSymbolSprite::Draw()
{
	HaloFrame -= LH3DTech::GetGameTimeInc() * PlayerSymbolHaloFrameSpeed;
	while (HaloFrame < 0.0f)
	{
		HaloFrame += PLAYER_SYMBOL_FRAME_COUNT;
	}
	GlowFrame -= LH3DTech::GetGameTimeInc() * PlayerSymbolGlowFrameSpeed;
	while (GlowFrame < 0.0f)
	{
		GlowFrame += PLAYER_SYMBOL_FRAME_COUNT;
	}
	GlowAngle += LH3DTech::GetGameTimeInc() * PLAYER_SYMBOL_GLOW_ANGLE_SPEED;
	while (GlowAngle > TWO_PI)
	{
		GlowAngle -= TWO_PI;
	}
	Halo->SetRotation(0.0f);
	Halo->SetOffset((unsigned long)HaloFrame);
	Halo->Draw();
	uint32_t colour = Halo->colour.GetColor();
	Halo->colour = colour | LH3D_COLOR_RGB_MASK;
	Halo->SetRotation(GlowAngle);
	Halo->SetOffset((unsigned long)GlowFrame);
	Halo->Draw();
	Halo->colour = colour;
	Symbol->Draw();
}
