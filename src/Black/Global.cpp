#include "Global.h"

#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For strcpy */
#include <windows.h> /* For GetCurrentDirectory, MessageBeep */

#include "Audio.h"
#include "Game.h"
#include "Player.h"

#include <Lionhead/LH3DLib/development/Font.h>      /* For Fonts */
#include <Lionhead/LH3DLib/development/LH3DTech.h>  /* For LH3DTech::g_delta_time */
#include <Lionhead/LH3DLib/development/LH3DVideo.h> /* For LH3DVideo */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>         /* For LHResetFPU */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>         /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>            /* For NEW */

GGlobal::GGlobal()
{
	GetCurrentDirectory(sizeof(CurrentDirectory), CurrentDirectory);
	EditorMode = false;
	Editor = NULL;
	ReactionsEnabled = true;
	CreatureUpdatesEnabled = true;
	CreatureBodyUpdatesEnabled = true;
	CreatureProcessingEnabled = true;
	CreatureLookingEnabled = true;
	CreatureTimePassingEnabled = true;
	RandomiseCreatureMinds = true;
	LoadNewCreature = true;
	field_0x2d2d4 = false;
	ShowCreatureFailureReasons = false;
	field_0x2d2dc = true;
	CreatureSpellsNeedPlayerMagic = false;
}

#ifndef VERSION_BW1W100
void GGlobal::SetEditor(Prss* editor)
{
	if (Editor == NULL)
	{
		EditorMode = true;
		Editor = editor;
	}
}
#endif

void GGlobal::CloseAudio()
{
	if (audio != NULL)
	{
		audio->ToBeDeleted(false);
	}
	audio = NULL;
}

void GGlobal::InitialiseAudio()
{
	audio = NEW(46) GAudio;
	LHResetFPU();
}

void GGlobal::AddPlayerTextMessage(long player, char* text)
{
	int i = 0;
	while (i < GLOBAL_MESSAGE_COUNT && Messages[i].Text[0] != '\0')
	{
		i++;
	}
	if (i == GLOBAL_MESSAGE_COUNT)
	{
		ShuntMessages();
		i = GLOBAL_MESSAGE_COUNT - 1;
	}
	Messages[i].Player = player;
	strcpy(Messages[i].Text, text);
	Messages[i].TimeLeft = GLOBAL_MESSAGE_DURATION;
	MessageBeep(GLOBAL_MESSAGE_BEEP);
}

void GGlobal::ShuntMessages()
{
	int i = 0;
	while (i < GLOBAL_MESSAGE_COUNT - 1 && Messages[i + 1].Text[0] != '\0')
	{
		Messages[i] = Messages[i + 1];
		i++;
	}
	Messages[i].Text[0] = '\0';
}

void GGlobal::DisplayPlayerTextMessages()
{
	int height = Fonts[FONT_SIZE_SMALL].Height;
	if (Messages[0].Text[0] != '\0' && Messages[0].TimeLeft < 0)
	{
		ShuntMessages();
	}
	if (Messages[0].Text[0] == '\0')
	{
		return;
	}
	if (LHSystem::GetScreen().Lock(0))
	{
		return;
	}
	for (int i = 0; i < GLOBAL_MESSAGE_COUNT && Messages[i].Text[0] != '\0'; i++)
	{
		int  y = i * height;
		char line[0x200];
		int  x;
		if (Messages[i].Player != -1)
		{
			sprintf(line, "%s: ", GGame::g_game->GetPlayer(Messages[i].Player)->name);
			x = Fonts[FONT_SIZE_SMALL].Length(line);
			LH3DVideo::RectFill(0, y, x, y + height, 0);
			Fonts[FONT_SIZE_SMALL].Mess(line, 0, y, &green, &black, FONT_NO_CURSOR);
		}
		else
		{
			x = 0;
		}
		strcpy(line, Messages[i].Text);
		int width = Fonts[FONT_SIZE_SMALL].Length(line);
		LH3DVideo::RectFill(x, y, x + width, y + height, 0);
		Fonts[FONT_SIZE_SMALL].Mess(line, x, y, &white, &black, FONT_NO_CURSOR);
		Messages[i].TimeLeft -= min(GLOBAL_MESSAGE_MAX_FRAME_TIME, LH3DTech::g_delta_time);
	}
	LHSystem::GetScreen().Unlock();
}
