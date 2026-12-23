#include <IFC/IFC.h>
#include <LHALL/Released/Headers/LH3DDivers.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "Camera.h"
#include "CameraMode.h"
#include "Game.h"
#include "Global.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceImmersion.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Object.h"
#include "Temple.h"
#include "TempleRoom.h"
#include "WorldRoomCamera.h"
#include "alexmfc.h"

#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For malloc, free */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 11)
#endif

CImmMouse*            GInterface::IMouse;
CImmProject*          GInterface::IMouseProject;
CImmCompoundEffect**  GInterface::ICompoundEffect;
IMMERSION_EFFECT_TYPE GInterface::ImmersionTypePrev;
bool32_t              GInterface::ImmersionWasPlaying;

ImmersionData GInterface::ImmersionTable[IMMERSION_EFFECT_TYPE_LAST] = {
	{"Fur", 0, 0, IMMERSION_LEVEL_MEDIUM},                      //
	{"CreatureSlap", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"CreatureHit", 0, 0, IMMERSION_LEVEL_MEDIUM},              //
	{"GestureSuccess", 0, 0, IMMERSION_LEVEL_MEDIUM},           //
	{"GripForce", 0, 0, IMMERSION_LEVEL_MEDIUM},                //
	{"MiscUpRoot", 0, 0, IMMERSION_LEVEL_MEDIUM},               //
	{"HitInfluence", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"LeashPull", 0, 0, IMMERSION_LEVEL_MEDIUM},                //
	{"GestureTrail", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"SpellCrackle", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"Heart", 0, 0, IMMERSION_LEVEL_MEDIUM},                    //
	{"SprinkleFood", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"SprinkleWood", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"MovingHandBurning", 0, 0, IMMERSION_LEVEL_MEDIUM},        //
	{"OneShotSpellPop", 0, 0, IMMERSION_LEVEL_MEDIUM},          //
	{"InHandHeavy", 0, 0, IMMERSION_LEVEL_MEDIUM},              //
	{"TradeMark", 0, 0, IMMERSION_LEVEL_LOW},                   //
	{"Challenge1", 0, 0, IMMERSION_LEVEL_LOW},                  //
	{"SpellFireballSmall", 0, 0, IMMERSION_LEVEL_MEDIUM},       //
	{"SpellFireballMedium", 0, 0, IMMERSION_LEVEL_MEDIUM},      //
	{"SpellFireballLarge", 0, 0, IMMERSION_LEVEL_MEDIUM},       //
	{"SpellLightningBolt", 0, 0, IMMERSION_LEVEL_MEDIUM},       //
	{"AnimatingInHand", 0, 0, IMMERSION_LEVEL_MEDIUM},          //
	{"SpellGeneral", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"SpellShield", 0, 0, IMMERSION_LEVEL_MEDIUM},              //
	{"SprinkleWater", 0, 0, IMMERSION_LEVEL_MEDIUM},            //
	{"SpellReleaseBirds", 0, 0, IMMERSION_LEVEL_MEDIUM},        //
	{"SpellCreateFlockOnGround", 0, 0, IMMERSION_LEVEL_MEDIUM}, //
	{"SpellCastOnCreature", 0, 0, IMMERSION_LEVEL_MEDIUM},      //
	{"MovingHandSpell", 0, 0, IMMERSION_LEVEL_MEDIUM},          //
	{"MovingHandGeneric", 0, 0, IMMERSION_LEVEL_MEDIUM},        //
	{"MovingHandStraw", 0, 0, IMMERSION_LEVEL_HIGH},            //
	{"MovingHandSmooth", 0, 0, IMMERSION_LEVEL_HIGH},           //
	{"MovingHandWood", 0, 0, IMMERSION_LEVEL_HIGH},             //
	{"MovingHandCanvas", 0, 0, IMMERSION_LEVEL_HIGH},           //
	{"SilverScroll", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
	{"GoldScroll", 0, 0, IMMERSION_LEVEL_MEDIUM},               //
	{"MovingHandTrees", 0, 0, IMMERSION_LEVEL_HIGH},            //
	{"Creed", 0, 0, IMMERSION_LEVEL_MEDIUM},                    //
	{"MovingHandSingingStone", 0, 0, IMMERSION_LEVEL_HIGH},     //
	{"Vortex", 0, 0, IMMERSION_LEVEL_MEDIUM},                   //
	{"MovingHandCitadel", 0, 0, IMMERSION_LEVEL_HIGH},          //
	{"HitInfluenceBorder", 0, 0, IMMERSION_LEVEL_MEDIUM},       //
	{"MovingFish", 0, 0, IMMERSION_LEVEL_HIGH},                 //
	{"MiscCommandSuccess", 0, 0, IMMERSION_LEVEL_HIGH},         //
	{"Hanoi", 0, 0, IMMERSION_LEVEL_HIGH},                      //
	{"MiscPlantObject", 0, 0, IMMERSION_LEVEL_MEDIUM},          //
	{"SpellTeleport", 0, 0, IMMERSION_LEVEL_MEDIUM},            //
#ifdef VERSION_BW1WCI
	{"MovingHandSpecialCrops", 0, 0, IMMERSION_LEVEL_MEDIUM}, //
	{"CannonFire", 0, 0, IMMERSION_LEVEL_MEDIUM},             //
#endif
};

IMMERSION_EFFECT_TYPE GInterface::GetHandObjectImmersion()
{
	Object* object = status->GetFirstObjectInCurrentHand();

	if (object != NULL)
	{
		if (object->IsOnFire())
		{
			return IMMERSION_EFFECT_TYPE_BURNING;
		}
		return object->GetInHandImmersionTexture();
	}

	return IMMERSION_EFFECT_TYPE_NONE;
}

IMMERSION_EFFECT_TYPE GInterface::GetHandOverObjectImmersion()
{
	Object* object = Collide.GetObjectA();

	if (object != NULL)
	{
		if (object->IsOnFire())
		{
			return IMMERSION_EFFECT_TYPE_BURNING;
		}
		return object->GetImmersionTexture();
	}

	return IMMERSION_EFFECT_TYPE_NONE;
}

void GInterface::ResetImmersion()
{
	StopAllImmersion();
	ImmersionTypePrev = IMMERSION_EFFECT_TYPE_NONE;
	ImmersionWasPlaying = false;
}

IMMERSION_EFFECT_TYPE GInterface::GetTempleImmersion()
{
	Temple*     temple = GGame::g_game->temple;
	TempleRoom* room = temple->ActiveRoom;
	if (room == NULL)
	{
		return IMMERSION_EFFECT_TYPE_NONE;
	}
	if (room->HandOverControl)
	{
		return IMMERSION_EFFECT_TYPE_HAND_OVER_SMOOTH;
	}
	if (room == temple->GetRoom(TEMPLE_ROOM_WORLD) && room->camera != NULL)
	{
		if (room->camera->MouseHitType == INNER_CAMERA_HIT_NEAR)
		{
			return IMMERSION_EFFECT_TYPE_HAND_OVER_CITADEL;
		}
		if (room->camera->HighlightedDoor == WORLD_ROOM_DOOR_NO_ROOM)
		{
			return IMMERSION_EFFECT_TYPE_NONE;
		}
	}
	if (room->camera != NULL && room->camera->HighlightedDoor != -1)
	{
		return IMMERSION_EFFECT_TYPE_HAND_OVER_CITADEL;
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

IMMERSION_EFFECT_TYPE GInterface::GetFrontEndImmersion()
{
	if (SetupBox::GetCurrentActiveBox() != NULL)
	{
		if (SetupBox::GetCurrentActiveBox()->HoverWidget != NULL &&
		    SetupBox::GetCurrentActiveBox()->HoverWidget->TabStop)
		{
			if (SetupThing::MouseCaptured || SetupThing::RightClicked)
			{
				return IMMERSION_EFFECT_TYPE_HEAVY;
			}
			else
			{
				return IMMERSION_EFFECT_TYPE_HAND_OVER_SMOOTH;
			}
		}
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

IMMERSION_EFFECT_TYPE GInterface::GetHandOverPosImmersion()
{
	LHPoint point;

	if (!Collide.GetPos().IsZero())
	{
		GLandscape::ConvertMapCoordToLandscapePoint(Collide.GetPos(), point);

		if (FishRush::CollideWithFish(&point) != NULL)
		{
			return IMMERSION_EFFECT_TYPE_MOVING_FISH;
		}
	}

	return IMMERSION_EFFECT_TYPE_NONE;
}

void GInterface::UpdateCollideImmersion()
{
	IMMERSION_EFFECT_TYPE immersionTypeToApply = IMMERSION_EFFECT_TYPE_NONE;
	static uint32_t       debugGameTurn = 0;

	if (IsImmersionInstalled())
	{
		if (HandState.GetState() != HAND_STATE_GRIP_LANDSCAPE && !GGame::g_game->help_system->IsInScriptWideScreen())
		{
#ifdef VERSION_BW1WCI
			if (GGame::g_game->GetCamera() != NULL)
			{
				immersionTypeToApply = GGame::g_game->GetCamera()->GetCurrentMode()->GetCameraImmersion();
			}

			if (immersionTypeToApply == IMMERSION_EFFECT_TYPE_NONE)
#endif
			{
				if (GGame::g_game->IsInCitadel())
				{
					immersionTypeToApply = GetTempleImmersion();
				}
				else if (SetupBox::Showing)
				{
					immersionTypeToApply = GetFrontEndImmersion();
				}
				else if (status->GetFirstObjectInCurrentHand() != NULL)
				{
					immersionTypeToApply = GetHandObjectImmersion();
				}
				else if (!flags.IsLocked())
				{
					immersionTypeToApply = GetHandOverObjectImmersion();

					if (immersionTypeToApply == IMMERSION_EFFECT_TYPE_NONE)
					{
						immersionTypeToApply = GetHandOverPosImmersion();
					}
				}
			}
		}

		if (immersionTypeToApply != ImmersionTypePrev)
		{
			if (ImmersionTypePrev != IMMERSION_EFFECT_TYPE_NONE && !ImmersionWasPlaying)
			{
				StopImmersion(ImmersionTypePrev);
			}

			if (immersionTypeToApply != IMMERSION_EFFECT_TYPE_NONE)
			{
				ImmersionWasPlaying = IsImmersionPlaying(immersionTypeToApply);
				StartImmersion(immersionTypeToApply);
			}

			ImmersionTypePrev = immersionTypeToApply;
		}
		else
		{
			if (ImmersionWasPlaying && ImmersionTypePrev != IMMERSION_EFFECT_TYPE_NONE &&
			    !IsImmersionPlaying(ImmersionTypePrev))
			{
				ImmersionWasPlaying = false;
				StartImmersion(ImmersionTypePrev);
			}
		}

		if (debugGameTurn != GGame::g_game->GetGameTurn())
		{
			if (immersionTypeToApply == IMMERSION_EFFECT_TYPE_NONE)
			{
				GGlobal::Global.debug.SetMessage(IMMERSION_DEBUG_CATEGORY, "Immersion: IMMERSION_EFFECT_TYPE_NONE");
			}
			else
			{
				GGlobal::Global.debug.SetMessage(IMMERSION_DEBUG_CATEGORY, "Immersion: %s",
				                                 ImmersionTable[immersionTypeToApply].Name);
			}
			debugGameTurn = GGame::g_game->GetGameTurn();
		}
	}
}

CImmPeriodic* GInterface::GetPeriodic(IMMERSION_EFFECT_TYPE type, unsigned long offset)
{
	if (!(type >= IMMERSION_EFFECT_TYPE_FIRST && type < IMMERSION_EFFECT_TYPE_LAST))
	{
		return NULL;
	}

	if (IsImmersionInstalled() && ICompoundEffect[type] != NULL)
	{
		if (IsEqualGUID(ICompoundEffect[type]->GetContainedEffect(offset)->GetGUID(), GUID_Imm_SawtoothUp) ||
		    IsEqualGUID(ICompoundEffect[type]->GetContainedEffect(offset)->GetGUID(), GUID_Imm_SawtoothDown) ||
		    IsEqualGUID(ICompoundEffect[type]->GetContainedEffect(offset)->GetGUID(), GUID_Imm_Sine) ||
		    IsEqualGUID(ICompoundEffect[type]->GetContainedEffect(offset)->GetGUID(), GUID_Imm_Square))
		{
			CImmPeriodic* periodic = (CImmPeriodic*)ICompoundEffect[type]->GetContainedEffect(offset);

			return periodic;
		}
	}

	return NULL;
}

bool32_t GInterface::IsImmersionPlaying(IMMERSION_EFFECT_TYPE type)
{
	if (IsImmersionInstalled())
	{
		CImmCompoundEffect* compound = ICompoundEffect[type];

		if (compound != NULL && GGame::g_game->help_system->ImmersionLevel >= ImmersionTable[type].RequiredLevel)
		{
			DWORD effectStatus;

			for (int count = 0; count < compound->GetNumberOfContainedEffects(); count++)
			{
				compound->GetContainedEffect(count)->GetStatus(&effectStatus);
				if (effectStatus & IMM_STATUS_PLAYING)
				{
					return true;
				}
			}
		}
	}

	return false;
}

void GInterface::InitImmersionData()
{
	long count;
	char ifrFileName[256];

	if (!IsImmersionInstalled())
	{
		IFC_SET_ERROR_HANDLING(IFC_OUTPUT_ERR_TO_DEBUG);
		IMouse = NEW(324) CImmMouse();
		if (IMouse != NULL)
		{
			if (IMouse->Initialize(LHSys.HInstance, LHSystem::GetScreen().GetMSWindowHandle()))
			{
#ifdef VERSION_BW1WCI
				LPIIMM_DEVICE piDevice = IMouse->GetDevice();

				if (piDevice != NULL)
				{
					FEELIT_DEVCAPS devcaps;
					devcaps.dwSize = sizeof(FEELIT_DEVCAPS);
					HRESULT hRes = piDevice->GetCapabilities(&devcaps);
					if (SUCCEEDED(hRes))
					{
						switch (devcaps.dwDevType)
						{
						case 0x00000022:
						case 0x00000202:
							sprintf(ifrFileName, IMMERSION_DATA_PATH "FullFeedback.ifr");
							break;
						default:
							sprintf(ifrFileName, IMMERSION_DATA_PATH "Tactile.ifr");
							break;
						}
						IMouseProject = NEW(355) CImmProject();

						if (!IMouseProject->OpenFile(ifrFileName, IMouse))
						{
							switch (devcaps.dwDevType)
							{
							case 0x00000022:
							case 0x00000202:
								sprintf(ifrFileName, "." IMMERSION_DATA_PATH "FullFeedback.ifr");
								break;
							default:
								sprintf(ifrFileName, "." IMMERSION_DATA_PATH "Tactile.ifr");
								break;
							}
							if (!IMouseProject->OpenFile(ifrFileName, IMouse))
							{
								goto failed;
							}
						}
						{
							ICompoundEffect = (CImmCompoundEffect**)malloc((sizeof(CImmCompoundEffect*)) *
							                                               IMMERSION_EFFECT_TYPE_LAST);

							if (ICompoundEffect != NULL)
							{
								for (count = 0; count < IMMERSION_EFFECT_TYPE_LAST; count++)
								{
									ICompoundEffect[count] =
										IMouseProject->CreateEffect(ImmersionTable[count].Name, NULL);

									if (ICompoundEffect[count] != NULL)
									{
										CImmPeriodic* periodic = GetPeriodic((IMMERSION_EFFECT_TYPE)count);
										if (periodic != NULL)
										{
											IMM_EFFECT     eff;
											LPIMM_PERIODIC per;
											eff.dwSize = sizeof(IMM_EFFECT);

											ICompoundEffect[count]->GetContainedEffect((ULONG)0)->GetParameters(eff);
											per = (LPIMM_PERIODIC)eff.lpvTypeSpecificParams;

											ImmersionTable[count].Period = per->dwPeriod / 1000;
											ImmersionTable[count].Ratio = (float)eff.dwDuration / (float)per->dwPeriod;
										}
										else
										{
											ImmersionTable[count].Period = 0;
											ImmersionTable[count].Ratio = 0;
										}
									}
								}
								return;
							}
						}
					}
				}
#else
				LPIIMM_DEVICE piDevice = IMouse->GetDevice();

				if (piDevice != NULL)
				{
					FEELIT_DEVCAPS devcaps;
					devcaps.dwSize = sizeof(FEELIT_DEVCAPS);
					HRESULT hRes = piDevice->GetCapabilities(&devcaps);
					if (SUCCEEDED(hRes))
					{
						switch (devcaps.dwDevType)
						{
						case 0x00000022:
						case 0x00000202:
							sprintf(ifrFileName, IMMERSION_DATA_PATH "FullFeedback.ifr");
							break;
						default:
							sprintf(ifrFileName, IMMERSION_DATA_PATH "Tactile.ifr");
							break;
						}
					}
				}
				IMouseProject = NEW(355) CImmProject();

				if (IMouseProject->OpenFile(ifrFileName, IMouse))
				{
					ICompoundEffect = (CImmCompoundEffect**)malloc((sizeof(CImmCompoundEffect*)) *
					                                               IMouseProject->GetNumEffectsFromIFR());

					if (ICompoundEffect != NULL)
					{
						for (count = 0; count < IMMERSION_EFFECT_TYPE_LAST; count++)
						{
							ICompoundEffect[count] = IMouseProject->CreateEffect(ImmersionTable[count].Name, NULL);

							if (ICompoundEffect[count] != NULL)
							{
								CImmPeriodic* periodic = GetPeriodic((IMMERSION_EFFECT_TYPE)count);
								if (periodic != NULL)
								{
									IMM_EFFECT     eff;
									LPIMM_PERIODIC per;
									eff.dwSize = sizeof(IMM_EFFECT);

									ICompoundEffect[count]->GetContainedEffect((ULONG)0)->GetParameters(eff);
									per = (LPIMM_PERIODIC)eff.lpvTypeSpecificParams;

									ImmersionTable[count].Period = per->dwPeriod / 1000;
									ImmersionTable[count].Ratio = (float)eff.dwDuration / (float)per->dwPeriod;
								}
								else
								{
									ImmersionTable[count].Period = 0;
									ImmersionTable[count].Ratio = 0;
								}
							}
						}
						return;
					}
				}
#endif
			}
		}
#ifdef VERSION_BW1WCI
	failed:
#endif
		if (IMouseProject != NULL)
		{
			delete IMouseProject;
			IMouseProject = NULL;
		}
		if (IMouse != NULL)
		{
			delete IMouse;
			IMouse = NULL;
		}
		if (ICompoundEffect != NULL)
		{
			free(ICompoundEffect);
			ICompoundEffect = NULL;
		}
	}
	LHResetFPU();
}

void GInterface::ReleaseImmersionData()
{
	if (IsImmersionInstalled())
	{
		if (ICompoundEffect != NULL)
		{
			if (IMouseProject != NULL)
			{
				for (uint32_t count = 0; count < IMMERSION_EFFECT_TYPE_LAST; count++)
				{
					if (ICompoundEffect[count] != NULL)
					{
						IMouseProject->DestroyEffect(ICompoundEffect[count]);
					}
				}
			}

			free(ICompoundEffect);
			ICompoundEffect = NULL;
		}

		if (IMouseProject != NULL)
		{
			IMouseProject->Close();
			delete IMouseProject;
			IMouseProject = NULL;
		}

		if (IMouse != NULL)
		{
			delete IMouse;
			IMouse = NULL;
		}
	}
	LHResetFPU();
}

void GInterface::ActualStartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long count)
{
	ICompoundEffect[type]->Start(count);
}

void GInterface::StartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long count)
{
	if (type == IMMERSION_EFFECT_TYPE_NONE)
	{
		return;
	}

	if (!(type >= IMMERSION_EFFECT_TYPE_FIRST && type < IMMERSION_EFFECT_TYPE_LAST))
	{
		return;
	}

	if (IsImmersionInstalled())
	{
		if (GGame::g_game->MyInterface() == this)
		{
			if (ICompoundEffect[type] != NULL &&
			    GGame::g_game->help_system->ImmersionLevel >= ImmersionTable[type].RequiredLevel)
			{
				ICompoundEffect[type]->Start(count);
			}
		}
	}
}

void GInterface::StopImmersion(IMMERSION_EFFECT_TYPE type)
{
	if (type == IMMERSION_EFFECT_TYPE_NONE)
	{
		return;
	}

	if (!(type >= IMMERSION_EFFECT_TYPE_FIRST && type < IMMERSION_EFFECT_TYPE_LAST))
	{
		return;
	}

	if (IsImmersionInstalled())
	{
		if (GGame::g_game->MyInterface() == this)
		{
			if (ICompoundEffect[type] != NULL &&
			    GGame::g_game->help_system->ImmersionLevel >= ImmersionTable[type].RequiredLevel)
			{
				ICompoundEffect[type]->Stop();
			}
		}
	}
}

void GInterface::StopAllImmersion()
{
	long count;

	if (IsImmersionInstalled())
	{
		if (GGame::g_game->MyInterface() == this)
		{
			for (count = 0; count < IMMERSION_EFFECT_TYPE_LAST; count++)
			{
				if (ICompoundEffect[count] != NULL)
				{
					ICompoundEffect[count]->Stop();
				}
			}
		}
	}
}

void GInterface::ChangeImmersionBaseParams(IMMERSION_EFFECT_TYPE type, unsigned long gain, long angle)
{
	if (IsImmersionInstalled())
	{
		if (ICompoundEffect[type] != NULL)
		{
			for (int count = 0; count < ICompoundEffect[type]->GetNumberOfContainedEffects(); count++)
			{
				ICompoundEffect[type]->GetContainedEffect(count)->ChangeBaseParamsPolar(
					angle, IMM_EFFECT_DONT_CHANGE, (LPIMM_ENVELOPE)IMM_EFFECT_DONT_CHANGE_PTR, IMM_EFFECT_DONT_CHANGE,
					gain);
			}
		}
	}
}

void GInterface::ChangeImmersionStrength(float strength)
{
	unsigned long gain;

	strength *= 10000;
	gain = strength;

	if (IsImmersionInstalled())
	{
		for (int outerCount = 0; outerCount < IMMERSION_EFFECT_TYPE_LAST; outerCount++)
		{
			if (ICompoundEffect[outerCount] != NULL)
			{
				for (int innerCount = 0; innerCount < ICompoundEffect[outerCount]->GetNumberOfContainedEffects();
				     innerCount++)
				{
					ICompoundEffect[outerCount]
						->GetContainedEffect(innerCount)
						->ChangeBaseParamsPolar(IMM_EFFECT_DONT_CHANGE, IMM_EFFECT_DONT_CHANGE,
					                            (LPIMM_ENVELOPE)IMM_EFFECT_DONT_CHANGE_PTR, IMM_EFFECT_DONT_CHANGE,
					                            gain);
				}
			}
		}
	}
}

void GInterface::SetImmersionFrequency(IMMERSION_EFFECT_TYPE type, float frequency)
{
	if (IsImmersionInstalled())
	{
		CImmPeriodic* periodic1 = GetPeriodic(type, 0);
		CImmPeriodic* periodic2 = GetPeriodic(type, 1);

		if (periodic1 != NULL)
		{
			periodic1->ChangeParameters(IMM_EFFECT_DONT_CHANGE, 1000 / frequency);
		}
		if (periodic2 != NULL)
		{
			periodic2->ChangeParameters(IMM_EFFECT_DONT_CHANGE, 1000 / frequency);
		}
	}
}

void GInterface::SetPeriodAndDurationKeepingRatio(IMMERSION_EFFECT_TYPE type, float percentage)
{
	if (IsImmersionInstalled())
	{
		if (!(ImmersionTable[type].Ratio > 0.0f))
		{
			return;
		}

		percentage = 1 - percentage;

		CImmPeriodic* periodic = GetPeriodic(type);

		if (periodic != NULL)
		{
			DWORD period = max(MIN_IMMERSION_PERIOD, (DWORD)((float)ImmersionTable[type].Period * percentage));
			DWORD duration = (DWORD)((float)period * ImmersionTable[type].Ratio);

			periodic->ChangeParameters(IMM_EFFECT_DONT_CHANGE, period, duration);
		}
	}
}

void GInterface::SetImmersionGainAndFrequency(IMMERSION_EFFECT_TYPE type, unsigned long period, unsigned long magnitude)
{
	if (IsImmersionInstalled())
	{
		CImmPeriodic* periodic = GetPeriodic(type);

		if (periodic != NULL)
		{
			periodic->ChangeParameters(magnitude, period);
		}
	}
}
