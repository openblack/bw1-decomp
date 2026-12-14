#include "HelpSystem.h"

#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For IsObjectOnScreen */

#include "Bubble.h"
#include "CreditsRoom.h"
#include "Game3DObject.h"
#include "Game.h"
#include "HelpText.h"
#include "Landscape.h"
#include "Script.h"

static GatheringText* BubbleFont;

#include "ColourConstants.h" /* For White */

void HelpSystem::ProcessBubble()
{
	if (BubbleObject && BubbleObject->IsAvailable() && IsObjectOnScreen(BubbleObject->Game3dObject))
	{
		SpeechBubble->DisplayTime = BUBBLE_DISPLAY_TIME;
	}
	else
	{
		BubbleObject = NULL;
	}
}

void HelpSystem::SetBubbleProperties(Object* object, unsigned long script_id, DYK_CATEGORY category)
{
	if (SpeechBubble)
	{
		if (BubbleObject != object)
		{
			BubbleText = script_id;
			uint32_t num_dyk_seen =
				CreditsRoom::NumDidYouKnowSeen[DYK_NAVIGATION] + CreditsRoom::NumDidYouKnowSeen[DYK_CREATURE] +
				CreditsRoom::NumDidYouKnowSeen[DYK_VILLAGE_LIFE] + CreditsRoom::NumDidYouKnowSeen[DYK_MIRACLES] +
				CreditsRoom::NumDidYouKnowSeen[DYK_MISC];
			if (num_dyk_seen == 0)
			{
				GGame::g_game->script->StartScriptStoppingHelpScriptsInControl("FirstDYKExplained");
			}
			CreditsRoom::AddDidYouKnow(BubbleText, category);
			BubbleObject = object;
			SpeechBubble->ScrollPos = 1000.0f;
			SpeechBubble->TextHeight = 0.0f;
			return;
		}
		BubbleObject = NULL;
	}
}

void HelpSystem::DrawBubble()
{
	if (BubbleObject && SpeechBubble)
	{
		if (!IsInScriptWideScreen())
		{
			LHPoint pos;
			GLandscape::ConvertMapCoordToLandscapePoint(BubbleObject->Pos, pos);
			pos.y += BubbleObject->GetHeight() * 0.75f;
			SpeechBubble->UpdateAndDraw(BubbleCallBackStub, (unsigned long)GGame::g_game->help_system, pos, NULL, 0);
		}
	}
	else
	{
		BubbleObject = NULL;
	}
}

void HelpSystem::InitBubble()
{
	BubbleFont = GatheringText::gamefont[GAME_FONT_DEFAULT];
	if (!SpeechBubble)
	{
		SpeechBubble = NEW(79) Bubble;
	}
	if (SpeechBubble)
	{
		SpeechBubble->Font = BubbleFont;
		SpeechBubble->SetDefaultSizes(400.0f, 250.0f, 19.0f);
	}
}

bool32_t HelpSystem::BubbleCallBack(int index, LH3DColor* colour, wchar_t** text, float* scale, GatheringText** font)
{
	LH3DColor bubble_colour(0xff, 0xff, 0xff);

	*colour = bubble_colour;
	*font = GGame::g_game->help_system->SpeechBubble->Font;
	*scale = 1.0f;
	if (index == 0)
	{
		*text = HelpTextDataBase::HelpTextDatabase.GetHelpText(BubbleText);
		return true;
	}
	if (index == 1)
	{
		*text = L" ";
		return true;
	}
	if (index == 2)
	{
		*text = HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DYK_TITLE);
		return true;
	}
	return false;
}

int __stdcall HelpSystem::BubbleCallBackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
                                             float* scale, GatheringText** font)
{
	if (user != 0)
	{
		return ((HelpSystem*)user)->BubbleCallBack(index, colour, text, scale, font);
	}
	return false;
}
