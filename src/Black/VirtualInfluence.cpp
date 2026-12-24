#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "VirtualInfluence.h"

#include <windows.h> /* For min */

#include <chlasm/AudioSFX.h> /* For AUDIO_SFX_BANK_TYPE_IN_GAME */
#include <chlasm/LHSample.h> /* For LH_SAMPLE_G_VIRTUALINFLUENCE_04 */

#include "Audio.h"           /* For class GAudio */
#include "Citadel.h"         /* For class Citadel */
#include "CitadelInfo.h"     /* For class GCitadelInfo */
#include "ControlHand.h"     /* For class CHand */
#include "Game.h"            /* For class GGame */
#include "GJUtils.h"         /* For GJUtils::Linterp */
#include "Global.h"          /* For struct GGlobal */
#include "Influence.h"       /* For class Influence */
#include "Interface.h"       /* For class GInterface */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Player.h"          /* For class GPlayer */
#include "PSysGlobal.h"      /* For class PSysGlobal */
#include "Utils.h"           /* For GUtils::GetDistanceModifier */
#include "WorshipSite.h"     /* For class WorshipSite */

class fn_class
{
public:
	fn_class(GVirtualInfluence* influence) : Influence(influence) {}

	bool32_t operator()(const MapCoords& pos) const
	{
		return Influence::IsInAntiInfluence(pos, Influence->GetInterfaceStatus()->GetPlayer()) ||
		       Influence::IsInPlayerRawInfluence(pos, Influence->GetInterfaceStatus()->GetPlayer());
	}

	GVirtualInfluence* Influence;
};

GVirtualInfluence::GVirtualInfluence(GInterfaceStatus* status)
{
	InterfaceStatus = status;
	Strength = 1.0f;
	SoundStartStrength = 1.0f;
	MaxRadius = VIRTUAL_INFLUENCE_MAX_RADIUS;
	Disabled = false;
	LastPosInInfluence.Clear();
	InfluenceEdgePos.Clear();
	SoundPlaying = false;
}

GVirtualInfluence::~GVirtualInfluence() {}

void GVirtualInfluence::Process()
{
	if (Disabled)
	{
		return;
	}

	field_0x48 = HandPos = InterfaceStatus->GetHandCollide();
	if (Influence::IsInAntiInfluence(HandPos, InterfaceStatus->GetPlayer()))
	{
		Strength = 0.0f;
		return;
	}

	if (Influence::IsInPlayerRawInfluence(HandPos, InterfaceStatus->GetPlayer()))
	{
		LastPosInInfluence = HandPos;
		InfluenceEdgePos.Clear();
		LastTurnInInfluence = GGame::g_game->GetGameTurn();
		Strength = min(Strength + VIRTUAL_INFLUENCE_STRENGTH_INCREASE, 1.0f);
		return;
	}

	float distance = LastPosInInfluence.GetDistance(HandPos);
	float turns = (float)(GGame::g_game->GetGameTurn() - LastTurnInInfluence);
	float chantFactor = 1.0f / (1.0f + TakeChants() / GetChantScale());
	float distanceModifier = GUtils::GetDistanceModifier(distance, GetMaximumDistance());
	float timeModifier = GUtils::GetDistanceModifier(turns * chantFactor, GetMaximumTime());
	ChantFactor = chantFactor;
	Strength -= 1.0f - distanceModifier * timeModifier;
	if (Strength < VIRTUAL_INFLUENCE_MIN_STRENGTH)
	{
		Strength = 0.0f;
	}
}

void GVirtualInfluence::StartSound(float fraction)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_VIRTUALINFLUENCE_04;
	options.AttachedObject = InterfaceStatus->GetPlayer();
	options.Positional = false;
	options.Follow = false;
	options.PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	options.Pitch = (uint32_t)(fraction * VIRTUAL_INFLUENCE_SOUND_PITCH_SCALE);
	GGlobal::Global.audio->PlaySoundEffect(&options);
	SoundPlaying = true;
}

void GVirtualInfluence::StopSound()
{
#ifdef VERSION_BW1WCI
	if (!SoundPlaying)
	{
		return;
	}
#endif
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_VIRTUALINFLUENCE_04,
	                                              (uint32_t)InterfaceStatus->GetPlayer(), AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundPlaying = false;
}

void GVirtualInfluence::SetSoundFraction(float fraction)
{
	if (!GGlobal::Global.audio->IsSamplePlaying((unsigned long)InterfaceStatus->GetPlayer(),
	                                            LH_SAMPLE_G_VIRTUALINFLUENCE_04, AUDIO_SFX_BANK_TYPE_IN_GAME))
	{
		StartSound(fraction);
	}
	LH_AudioBank* bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	GGlobal::Global.audio->SampleSetPitch(bank, (unsigned long)InterfaceStatus->GetPlayer(),
	                                      LH_SAMPLE_G_VIRTUALINFLUENCE_04,
	                                      (unsigned long)(fraction * VIRTUAL_INFLUENCE_SOUND_PITCH_SCALE));
}

void GVirtualInfluence::Draw()
{
	if (InterfaceStatus != GGame::g_game->MyInterface()->GetStatus())
	{
		return;
	}

	MapCoords handPos;
	LHPoint&  renderPos = InterfaceStatus->GetInterface()->GetRenderHand()->GetPos();
	handPos.SetWholeX((long)(renderPos.x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
	handPos.SetWholeZ((long)(renderPos.z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
	handPos.SetAltitude(0.0f);

	if (Strength != 0.0f && LastPosInInfluence.WholeX() != 0 && !Disabled &&
	    !Influence::IsInAntiInfluence(LastPosInInfluence, InterfaceStatus->GetPlayer()) &&
	    Influence::IsInPlayerRawInfluence(LastPosInInfluence, InterfaceStatus->GetPlayer()) &&
	    !Influence::IsInAntiInfluence(handPos, InterfaceStatus->GetPlayer()) &&
	    !Influence::IsInPlayerRawInfluence(handPos, InterfaceStatus->GetPlayer()))
	{
		float strength = min(Strength, 1.0f);
		if (!SoundPlaying)
		{
			SoundStartStrength = Strength;
			StartSound(Strength);
		}
		if (InfluenceEdgePos.WholeX() == 0)
		{
			fn_class inInfluence(this);
			for (long i = 0; i < VIRTUAL_INFLUENCE_BISECTION_ITERATIONS; i++)
			{
				GJUtils::Linterp(handPos, LastPosInInfluence, 0.5f, &InfluenceEdgePos);
				inInfluence(InfluenceEdgePos);
			}
			GJUtils::Linterp(handPos, LastPosInInfluence, 0.5f, &InfluenceEdgePos);
		}
		PSysGlobal::AddManaPathSprite(InfluenceEdgePos, handPos, InterfaceStatus->GetPlayer()->GetPlayer3DColor(),
		                              strength);
		SetSoundFraction(min(Strength, SoundStartStrength));
	}
	else if (SoundPlaying)
	{
		StopSound();
	}
}

#ifndef VERSION_BW1W100
bool32_t GVirtualInfluence::IsActive()
{
	return Strength > 0.0f && !Disabled;
}
#endif

float GVirtualInfluence::GetChantScale()
{
	return GCitadelInfo::GetInfo()->VirtualInfluenceChantScale;
}

float GVirtualInfluence::GetMaximumDistance()
{
	return GCitadelInfo::GetInfo()->VirtualInfluenceDistance +
	       InterfaceStatus->GetPlayer()->InfluencePower / VIRTUAL_INFLUENCE_PLAYER_DIVISOR;
}

float GVirtualInfluence::GetMaximumTime()
{
	return GCitadelInfo::GetInfo()->VirtualInfluenceTime +
	       (InterfaceStatus->GetPlayer()->InfluencePower) / VIRTUAL_INFLUENCE_PLAYER_DIVISOR;
}

float GVirtualInfluence::TakeChants()
{
	Citadel* citadel = InterfaceStatus->GetPlayer()->GetCitadel();
	float    total = 0.0f;
	if (citadel != NULL)
	{
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			WorshipSite* site = citadel->WorshipSites[i];
			if (site != NULL)
			{
				float chants = site->GetChantsAvailableForVirtualInfluence();
				site->UseChants(chants);
				total += chants;
			}
		}
	}
	return total;
}

float GVirtualInfluence::GetClampedStrength()
{
	return min(Strength, 1.0f);
}

float GVirtualInfluence::GetInterfaceStatusInfluence(const MapCoords& pos, INFL_CALC_TYPE type)
{
	if (Influence::IsInAntiInfluence(pos, InterfaceStatus->GetPlayer()))
	{
		return 0.0f;
	}

	MapCoords handPos = InterfaceStatus->GetHandCollide();
	MapCoords influencePos = pos;
	if ((type == INFL_CALC_TYPE_DEFAULT && !GGame::g_game->InGameTurn) || type == INFL_CALC_TYPE_ALWAYS_INCLUDE_HAND)
	{
		if (InterfaceStatus == GGame::g_game->MyInterfaceStatus())
		{
			influencePos += handPos - InterfaceStatus->GetInterface()->Collide.GetPos();
		}
	}

	if (handPos.GetDistance(influencePos) < GetRadius())
	{
		return GetClampedStrength();
	}
	return 0.0f;
}

float GVirtualInfluence::GetRadius()
{
	return GetClampedStrength() * MaxRadius;
}
