#include "GameTimeConstants.h"
#include "PSysModifiers.h"
#include "GJAnimVolFX.h"
#include "PSysRules.h"
#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include "GLightSheet.h"
#include "PlayerSymbolSprite.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "TownCentre.h"

// BW1W120 00d4ece0
static GJDoubleLinkList<UR_VolFXOnObject::AtomData> VolFXOnObjectList;

// BW1W120 00d4ecf0
static GJDoubleLinkList<UR_LightSheetOnObject::AtomData> LightSheetOnObjectList;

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
		LightSheetOnObjectList.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	LightSheetOnObjectList.Count--;
	Next = NULL;
	Previous = NULL;
}

void UR_LightSheetOnObject::AtomData::DrawAll()
{
	for (AtomData* data = LightSheetOnObjectList.First; data != NULL; data = data->Next)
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
		VolFXOnObjectList.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	VolFXOnObjectList.Count--;
	Next = NULL;
	Previous = NULL;
	if (VolFX != NULL)
	{
		VolFX->Release();
	}
}

GJDoubleLinkList<GJAnimVolFX> GJAnimVolFX::List;

void GJAnimVolFX::ProcessAll()
{
	GJAnimVolFX* next;
	for (GJAnimVolFX* node = List.First; node != NULL; node = next)
	{
		next = node->Next;
		node->Process();
	}
}

void GJAnimVolFX::DrawAll()
{
	GJAnimVolFX* next;
	for (GJAnimVolFX* node = List.First; node != NULL; node = next)
	{
		next = node->Next;
		node->Draw();
	}
}

void GJAnimVolFX::Reset()
{
	GJAnimVolFX* next;
	for (GJAnimVolFX* node = List.First; node != NULL; node = next)
	{
		next = node->Next;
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

void TownCentre::ProcessPSys()
{
	if (psys != NULL)
	{
		PSysProcessInfo info;
		psys->Process(info);
	}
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
