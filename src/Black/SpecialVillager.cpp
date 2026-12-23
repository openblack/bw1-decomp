#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimePerYear.h"
#include "SpecialVillager.h"

#include <string.h> /* For strncpy */
#include <wchar.h>  /* For wcsncpy */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DText.h>  /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHString.h>         /* For CHAR2WCHAR */
#include <Lionhead/LHMultiplayer/ver4.0/LHMail.h>   /* For class LHMail */

#include "Bubble.h" /* For struct Bubble */
#include "Game.h"
#include "Game3DObject.h"
#include "Landscape.h" /* For class GLandscape */
#include "GameThing.h"
#include "SpecialVillagerInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Player.h"
#include "Rand.h" /* For GAME_RAND */
#include "Town.h"
#include "VillagerInfo.h"
#include "VillagerNames.h" /* For struct VillagerName */

GSpecialVillagerInfo GSpecialVillagerInfo::Infos[SPECIAL_VILLAGER_INFO_LAST];

GSpecialVillagerInfo* GSpecialVillagerInfo::InfoList;

// BW1W120 00d9b160 BW1M119 01a69874
static uint32_t NumInfos = 0;

// BW1W120 00d9c368 BW1M119 01a69870
static Bubble* SpeechBubble = NULL;

// BW1W120 00d9c36c BW1M119 01a6986c
static SpecialVillager* Speaker = NULL;

// BW1W120 00d9a954 BW1M119 01a6906c
static wchar_t SpeechText[SPECIAL_VILLAGER_SPEECH_LENGTH];

GBaseInfo* GSpecialVillagerInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPECIAL_VILLAGER_INFO_LAST;
	return Infos;
}

bool32_t SpecialVillager::BubbleCallBack(int index, LH3DColor* colour, wchar_t** text, float* scale,
                                         GatheringText** font)
{
	*colour = LH3DColor(0xff, 0xff, 0xff);
	*font = GatheringText::gamefont[GAME_FONT_DEFAULT];
	*scale = 1.0f;
	if (index == 0)
	{
		*text = SpeechText;
		return true;
	}
	return false;
}

int __stdcall SpecialVillager::BubbleCallBackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
                                                  float* scale, GatheringText** font)
{
	if (user != 0)
	{
		return ((SpecialVillager*)user)->BubbleCallBack(index, colour, text, scale, font);
	}
	return false;
}

void SpecialVillager::MakeHimSpeak(wchar_t* text)
{
	if (text != NULL)
	{
		Speaker = this;
		wcsncpy(SpeechText, text, ARRAY_SIZE(SpeechText) - 1);
		if (SpeechBubble == NULL)
		{
			SpeechBubble = NEW(50) Bubble();
		}
		SpeechBubble->Font = GatheringText::gamefont[GAME_FONT_DEFAULT];
		SpeechBubble->SetDefaultSizes(SPECIAL_VILLAGER_BUBBLE_WIDTH, SPECIAL_VILLAGER_BUBBLE_HEIGHT,
		                              SPECIAL_VILLAGER_BUBBLE_TEXT_SIZE);
		SpeechBubble->ScrollPos = SPECIAL_VILLAGER_BUBBLE_SCROLL_POS;
		SpeechBubble->TextHeight = 0.0f;
		SpeechBubble->DisplayTime = SPECIAL_VILLAGER_BUBBLE_DISPLAY_TIME;
		SpeechBubble->DistanceAlpha = 1.0f;
		SpeechBubble->Near.FadeDistance = 1.0f;
	}
	else if (Speaker == this)
	{
		Speaker = NULL;
		if (SpeechBubble != NULL)
		{
			delete SpeechBubble;
			SpeechBubble = NULL;
		}
	}
}

void SpecialVillager::SpecialVillagerDead(DEATH_REASON reason, GPlayer* player, float damage)
{
	MakeHimSpeak(NULL);
	VillagerDead(reason, player, damage, true);
}

void SpecialVillager::ToBeDeleted(bool32_t delete_now)
{
	MakeHimSpeak(NULL);
	Villager::ToBeDeleted(delete_now);
}

SpecialVillager::SpecialVillager(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                 bool32_t skeleton, GSpecialVillagerInfo* info)
	: Villager(coords, villager_info, age, skeleton)
{
	InfoIndex = info - GSpecialVillagerInfo::InfoList;
	GSpecialVillagerInfo* specialInfo = GetSpecialInfo();
	specialInfo->UseCount++;
	if (age != 1)
	{
		age = GetSpecialInfo()->Age;
	}
	SetAge(age);
}

SpecialVillager::~SpecialVillager()
{
	if (GetSpecialInfo() != NULL)
	{
		GetSpecialInfo()->UseCount--;
	}
}

SpecialVillager* SpecialVillager::Create(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                         bool32_t skeleton, GSpecialVillagerInfo* info)
{
	if (GGame::g_game->IsMultiplayerGame())
	{
		return NULL;
	}
	if (info == NULL)
	{
		info = GSpecialVillagerInfo::GetRandomName(villager_info->sex, VILLAGER_JOB_NONE, true);
		if (info == NULL)
		{
			return NULL;
		}
	}
	SpecialVillager* villager = NEW(137) SpecialVillager(coords, villager_info, age, skeleton, info);
	if (villager != NULL)
	{
		villager->CallVirtualFunctionsForCreation(coords);
		info->UseCount++;
	}
	return villager;
}

bool SpecialVillager::DrawVillagerInfo()
{
	if (SpeechBubble != NULL && Speaker == this && Game3dObject != NULL)
	{
		return false;
	}
	if (!Villager::DrawVillagerInfo() &&
	    (GGame::g_game->VillagerNamesFade > SPECIAL_VILLAGER_NAME_FADE_MINIMUM || (status & LIVING_STATUS_SHOW_NAME)) &&
	    !(GGame::g_game->GameFlags & GAME_FLAG_SHOW_VILLAGER_INFO) && !(status & LIVING_STATUS_SHOW_INFO) &&
	    CanShowName())
	{
		wchar_t* text = CHAR2WCHAR(GetVillagerName());
		float    fade = GGame::g_game->VillagerNamesFade;
		LHPoint  point;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
		if (Game3dObject != NULL)
		{
			point = Game3dObject->matrix.GetPos();
		}
		point.y += SPECIAL_VILLAGER_NAME_HEIGHT;
		LH3DColor color(0xff, 0xff, 0xff, 0xff);
		if (GetTown() != NULL && GetTown()->GetPlayer() != NULL)
		{
			color = GetTown()->GetPlayer()->GetPlayer3DColor();
		}
		VillagerName::Add(fade, point, text, color);
		return true;
	}
	return false;
}

void SpecialVillager::Draw()
{
	Villager::Draw();
	if (SpeechBubble != NULL && Speaker == this && Game3dObject != NULL)
	{
		LHPoint point = Game3dObject->matrix.GetPos();
		point.y += SPECIAL_VILLAGER_BUBBLE_ABOVE_VILLAGER;
		SpeechBubble->UpdateAndDraw(BubbleCallBackStub, (unsigned long)this, point, NULL, 0);
		if (SpeechBubble->DisplayTime <= 0.0f || (Flags & VILLAGER_FLAG_AT_HOME))
		{
			MakeHimSpeak(NULL);
		}
	}
}

bool SpecialVillager::CanShowName()
{
	if (IsInScript())
	{
		return false;
	}
	return (GameThing::Flags & GAME_THING_FLAG_NAME_HIDDEN) ? false : true;
}

const char* SpecialVillager::GetVillagerName()
{
	return GSpecialVillagerInfo::InfoList[InfoIndex].name;
}

GSpecialVillagerInfo* GSpecialVillagerInfo::GetRandomName(SEX_TYPE sex, VILLAGER_JOB job, bool32_t)
{
	uint32_t count = GetNumInfos();
	if (count != 0)
	{
		uint32_t index = GAME_RAND(249, count);
		uint32_t remaining = count;
		while (remaining != 0)
		{
			GSpecialVillagerInfo* info = &InfoList[index];
			if ((sex == SEX_NONE || sex == info->Sex) &&
			    (job == VILLAGER_JOB_NONE || job == info->Job || info->Job == VILLAGER_JOB_NONE) &&
			    info->UseCount == 0 && info->name[0] != '\0')
			{
				return info;
			}
			remaining--;
			index = (index + 1) % count;
		}
	}
	return NULL;
}

bool32_t GSpecialVillagerInfo::AreAllNamesUsed()
{
	GSpecialVillagerInfo* info = InfoList;
	uint32_t              count = GetNumInfos();
	while (count != 0)
	{
		if (info->UseCount == 0)
		{
			return false;
		}
		count--;
		info++;
	}
	return true;
}

bool32_t SpecialVillager::Save(GameOSFile& file)
{
	if (Villager::Save(file))
	{
		file.WriteIt(InfoIndex);
		return true;
	}
	return false;
}

bool32_t SpecialVillager::Load(GameOSFile& file)
{
	if (Villager::Load(file))
	{
		file.ReadIt(InfoIndex);
		return true;
	}
	return false;
}

void GSpecialVillagerInfo::InitOnStartup()
{
	LHLinkedList<LHMailContacts*>* contacts = NULL;
	uint32_t                       index = 0;
	NumInfos = SPECIAL_VILLAGER_MAX_INFOS;
	unsigned long count = SPECIAL_VILLAGER_MAX_INFOS;
	if (GGame::Mail != NULL)
	{
		if (GGame::Mail->GetContactNames(&count))
		{
			contacts = GGame::Mail->GetContactList();
			count = 0;
			if (contacts != NULL)
			{
				count = contacts->count;
			}
		}
	}
	else
	{
		count = 0;
	}
	NumInfos = count + SPECIAL_VILLAGER_INFO_LAST;
	InfoList = NEW(388) GSpecialVillagerInfo[SPECIAL_VILLAGER_MAX_INFOS];
	if (contacts != NULL)
	{
		for (LHLinkedNode<LHMailContacts*>* node = contacts->head.Get(); node != NULL; node = node->next.Get())
		{
			if (node->payload != NULL)
			{
				strncpy(InfoList[index].name, node->payload->Name, sizeof(InfoList[index].name) - 1);
				InfoList[index].UseCount = 0;
				InfoList[index].Age = GRand::LocalRand(SPECIAL_VILLAGER_AGE_RANGE) + SPECIAL_VILLAGER_MIN_AGE;
				InfoList[index].Sex = (SEX_TYPE)(index & 1);
				InfoList[index].Job = VILLAGER_JOB_NONE;
				InfoList[index].field_0x4c = GRand::LocalRand(2);
				InfoList[index].field_0x50 = -1;
				InfoList[index].field_0x54 = GRand::LocalRand(31);
				InfoList[index].field_0x58 = 0;
				index++;
			}
		}
	}
	uint32_t end = NumInfos - index;
	for (uint32_t i = 0; index < end; i++, index++)
	{
		InfoList[index] = Infos[i];
	}
	NumInfos = index;
}

void SpecialVillager::InitOnStartup()
{
	GSpecialVillagerInfo::InitOnStartup();
}

uint32_t GSpecialVillagerInfo::GetNumInfos()
{
	return GGame::g_game->IsMultiplayerGame() ? SPECIAL_VILLAGER_INFO_LAST : NumInfos;
}

GSpecialVillagerInfo::~GSpecialVillagerInfo() {}

void GSpecialVillagerInfo::OnClearMap()
{
	GSpecialVillagerInfo* info = InfoList;
	for (uint32_t i = GetNumInfos(); i != 0; i--)
	{
		info->UseCount = 0;
		info++;
	}
}
