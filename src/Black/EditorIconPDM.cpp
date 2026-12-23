#include "CellSize.h" /* For CellSize, ahead of PI in .rdata */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For std::string */
#endif
#include "EditorIconPDM.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

// BW1W120 00cc63cc BW1M119 null
static uint32_t UnusedStatic[2] = {0};

EditorIconPDM::EditorIconPDM(LHRegion* region, char* text, int reserved, unsigned long flags)
	: EditorIconBool(LHRegion(region->X1(), region->Y1(), region->Width(), TextHeight), Open, text, NULL, flags)
{
	Place.Init(this);
	PDMRegion = *region;
	Flags = flags;
	Open = false;
}

EditorIconPDM::~EditorIconPDM()
{
	Items.DeleteAll();
}

void EditorIconPDM::Draw(bool32_t parent_active)
{
	EditorIconBool::Draw(Active | parent_active);
	if (Open)
	{
		EditorIconShow* item = NULL;
		while ((item = Items.FindNext(item)) != NULL)
		{
			if (item->Processed && !item->Hidden)
			{
				item->Draw(parent_active);
			}
		}
	}
}

bool32_t EditorIconPDM::Process()
{
	Layout();
	bool32_t changed = EditorIconBool::Process();
	if (Open)
	{
		EditorIconShow* item = NULL;
		while ((item = Items.FindNext(item)) != NULL)
		{
			changed |= item->Process();
		}
	}
	return changed;
}

bool32_t EditorIconPDM::Arrange(EditorIconPlace& place)
{
	GetPDMRegion()->Set(place.X, place.Y, place.GetAvailWidth(), GetPDMRegion()->Height());
	bool32_t changed = Process();
	place.Y = Place.Y;
	return changed;
}

void EditorIconPDM::Layout()
{
	Place.Start(GetPDMRegion()->X1(), GetPDMRegion()->Y1(), GetContentHeight());
	SetRegion(Place);
}

void EditorIconPDM::SetRegion(EditorIconPlace& place)
{
	GetPDMRegion()->Set(place.X, place.Y, place.GetAvailWidth(), GetPDMRegion()->Height());
	Place.X = place.X;
	Place.Y = place.Y;
	EditorIconShow::SetRegion(Place);
	if (Open)
	{
		Place.X += EditorIconPlace::ItemIndent;
		EditorIconShow* item = NULL;
		while ((item = Items.FindNext(item)) != NULL)
		{
			item->SetRegion(Place);
		}
		Place.X -= EditorIconPlace::ItemIndent;
	}
	place.Y = Place.Y;
}

bool32_t EditorIconPDM::HasText(const char* text)
{
	return Text != NULL && strcmp(text, Text) == 0;
}

EditorIconPDM* EditorIconPDM::AddPDM(char* text, int reserved, unsigned long flags)
{
	EditorIconPDM* pdm = CreatePDM(GetPDMRegion(), text, reserved, flags);
	if (pdm != NULL)
	{
		Items.AddToLast(pdm);
		return pdm;
	}
	return NULL;
}

EditorIconShow* EditorIconPDM::AddItem(EditorIconShow* item)
{
	Items.AddToLast(item);
	return item;
}

EditorIconPDM* EditorIconPDM::CreatePDM(LHRegion* region, char* text, int reserved, unsigned long flags)
{
	return NEW(132) EditorIconPDM(region, text, reserved, flags);
}

EditorIconPDM* EditorIconPDM::FindPDM(const char* text)
{
	if (HasText(text))
	{
		return this;
	}
	EditorIconShow* item = NULL;
	while ((item = Items.FindNext(item)) != NULL)
	{
		EditorIconPDM* pdm = dynamic_cast<EditorIconPDM*>(item);
		if (pdm != NULL && pdm->HasText(text))
		{
			return pdm;
		}
	}
	return NULL;
}

EditorIconShow* EditorIconPDM::FindItem(const char* text)
{
	EditorIconShow* item = NULL;
	while ((item = Items.FindNext(item)) != NULL)
	{
		if (item->Text != NULL && strcmp(text, item->Text) == 0)
		{
			return item;
		}
	}
	return NULL;
}

bool32_t EditorIconPDM::IsItemActive(const char* text)
{
	EditorIconShow* item = NULL;
	while ((item = Items.FindNext(item)) != NULL)
	{
		if (item->Text != NULL && strcmp(text, item->Text) == 0)
		{
			return item->Active;
		}
	}
	return false;
}

int EditorIconPDM::GetContentHeight()
{
	int height = GetRegion()->Height();
	if (Open)
	{
		EditorIconShow* item = NULL;
		while ((item = Items.FindNext(item)) != NULL)
		{
			height += item->GetRegion()->Height();
		}
	}
	return height;
}

void EditorIconPDM::DeleteItems()
{
	Items.DeleteAll();
}

void EditorIconPDM::RemoveItem(EditorIconShow* item)
{
	if (item != NULL)
	{
		Items.Remove(item);
	}
}
