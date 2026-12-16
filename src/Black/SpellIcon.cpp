#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "SpellSeedGraphic.h"
#include "SpellIconInfo.h"
#include "SpellSeedInfo.h"
#include "Game.h"
#include "Game3DObject.h"
#include "Interface.h"
#include "MagicInfo.h"
#include "WorshipSite.h"
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

inline LightSheet::~LightSheet()
{
	Close();
}

// BW1W120 00d9d3e8
GSpellIconInfo GSpellIconInfo::Infos[SPELL_ICON_INFO_LAST];

// BW1W120 00725f30 BW1M119 0152c180
MESH_LIST GSpellIconInfo::GetMesh() const
{
	return Mesh;
}

// BW1W120 00725fe0 BW1M119 010179f0
void SpellIcon::UpdateChargingData() {}

// BW1W120 00726080 BW1M119 0152ccb0
SpellIcon::~SpellIcon() {}

// BW1W120 007260a0 BW1M119 0152cbe0
void SpellIcon::ToBeDeleted(bool32_t delete_now)
{
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	if (graphic.Get() != NULL)
	{
		graphic.Get()->ToBeDeleted(false);
		graphic.Clear();
	}
	MultiMapFixed::ToBeDeleted(delete_now);
}

// BW1W120 007261a0 BW1M119 0152c800
void SpellIcon::Create3DObject()
{
	const GObjectInfo* object_info = info;
	Game3dObject = Game3DObject::Create(Pos, LH3DObject::STATIC, object_info->GetMesh(), GetYAngle(), GetScale());
	if (Game3dObject != NULL)
	{
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetCastDynamicShadow(true);
		Create3DSpellObject();
	}
}

// BW1W120 00726280 BW1M119 0152c5e0
GMagicEffectInfo* SpellIcon::GetMagicEffectInfo(GESTURE_TYPE gesture)
{
	return GetMagicInfo(gesture)->GetMagicEffectInfo();
}

// BW1W120 007262c0 BW1M119 0152c4e0
GMagicInfo* SpellIcon::GetMagicInfo(GESTURE_TYPE gesture)
{
	return seed_info->GetMagicInfo(gesture);
}

// BW1W120 007262e0 BW1M119 0152c450
bool32_t SpellIcon::GetInteract()
{
	return (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) && GGame::g_game->MyInterface()->GetInteractObject() == this;
}

// BW1W120 00726380 BW1M119 0152c1c0
MAGIC_TYPE SpellIcon::GetMagicType()
{
	return seed_info->GetFirstMagicType();
}

// BW1W120 00726420 BW1M119 0152c010
uint32_t SpellIcon::GetOverwriteTapToolTip()
{
	return seed_info->PickUpToolTip;
}

// BW1W120 00726540 BW1M119 0152bd70
GPlayer* SpellIcon::GetPlayer()
{
	if (GetWorshipSite() != NULL)
	{
		return GetWorshipSite()->GetPlayer();
	}
	return GameThing::GetPlayer();
}

// BW1W120 00726690 BW1M119 0152bae0
SpellIcon::TChargingData::TChargingData()
{
	PulseObject = NULL;
	SheetInitialised = false;
	field_0x74 = 0;
	field_0x70 = -1;
}

// BW1W120 007266b0 BW1M119 0152ba10
SpellIcon::TChargingData::~TChargingData()
{
	if (PulseObject != NULL)
	{
		PulseObject->Release();
	}
	if (SheetInitialised)
	{
		Sheet.Close();
	}
}

// BW1W120 00726d20 BW1M119 0152b110
void SpellIcon::DrawMagicSystem()
{
	ChargingData.Draw(this);
}

// BW1W120 00726d30 BW1M119 0152b050
void SpellIcon::DrawSpellSeedGraphic(uint8_t alpha)
{
	if (graphic.Get() != NULL && IsDrawSeedGraphic())
	{
		graphic.Get()->UpdateOnly(LH3DTech::g_game_time_inc);
		graphic.Get()->DrawSpellGraphic(this, false, true, alpha);
	}
}

uint32_t SpellSeedGraphic::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SEED_GRAPHIC;
}

char* SpellSeedGraphic::GetDebugText()
{
	return "SpellSeedGraphic:";
}

const char* SpellSeedGraphic::GetText()
{
	return "Seed Graphics";
}

bool SpellIcon::InteractsWithPhysicsObjects()
{
	return false;
}

uint32_t SpellIcon::Process()
{
	return 1;
}

int SpellIcon::GetSpellIconPlacementIndex()
{
	return 0;
}

GSpellSeedInfo* SpellIcon::GetSpellSeedInfo() const
{
	return (GSpellSeedInfo*)seed_info.Get();
}

GBaseInfo* GSpellIconInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPELL_ICON_INFO_LAST;
	return Infos;
}

// BW1W120 00726e50 BW1M119 01528be0
SpellSeedGraphic::~SpellSeedGraphic() {}

// BW1W120 00727060 BW1M119 0152a7b0
void SpellSeedGraphic::SetPowerUpType(POWER_UP_TYPE type)
{
	power_up_type = type;
	if (type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

// BW1W120 007270e0 BW1M119 0152a530
void SpellSeedGraphic::ConvertFromCentrePos(const MapCoords& centre, MapCoords* coords, LHPoint* point)
{
	BandPos = centre.GetLHPoint();
	*coords = centre;
	GLandscape::ConvertMapCoordToLandscapePoint(centre, *point);
	GSpellSeedInfo* info = GetSpellSeedInfo();
	coords->altitude += info->MapHeightOffset * Size;
	point->y += info->LandscapeHeightOffset * Size;
}

// BW1W120 00727340 BW1M119 0152a280
float SpellSeedGraphic::GetScale()
{
	return Size;
}

// BW1W120 00727630 BW1M119 01529cb0
void SpellSeedGraphic::DrawUpdateAtPos(const LHMatrix& matrix, float scale)
{
	Size = scale;
	LHPoint point;
	ConvertFromCentrePos(MapCoords(matrix.GetPos()), &Pos, &point);
	Update(point, scale, LH3DTech::g_game_time_inc);
}

// BW1W120 00727690 BW1M119 01529be0
bool32_t SpellSeedGraphic::IsSpellG3DObjectDrawn()
{
	return GetSpellSeedInfo()->DrawsMesh;
}

// BW1W120 007276a0 BW1M119 01529ba0
GPlayer* SpellSeedGraphic::GetPlayer()
{
	return Player;
}

// BW1W120 007276e0 BW1M119 01529a70
PARTICLE_TYPE SpellSeedGraphic::GetParticleType()
{
	return GetSpellSeedInfo()->ParticleType;
}

// BW1W120 00727700 BW1M119 015299f0
GSpellSeedInfo* SpellSeedGraphic::GetSpellSeedInfo() const
{
	return GSpellSeedInfo::GetInfo() + SeedType;
}

// BW1W120 007277b0 BW1M119 01529770
int SpellSeedGraphic::ForDrawFXGetNumVertices()
{
	if (Game3dObject != NULL)
	{
		return Game3dObject->GetMesh()->GetVerticesCount();
	}
	return 0;
}

// BW1W120 00727800 BW1M119 01529580
bool SpellSeedGraphic::ForDrawFXGetVertexPos(int index, LHPoint* pos)
{
	if (Game3dObject != NULL)
	{
		LH3DMesh* mesh = Game3dObject->GetMesh();
		if (mesh != NULL)
		{
			if (index > mesh->GetVerticesCount())
			{
				return false;
			}
			LH3DSubMesh** submesh = mesh->GetListPtrSubmesh();
			LH3DSubMesh** submeshEnd = submesh + mesh->GetSubmeshCount();
			for (; submesh < submeshEnd; submesh++)
			{
				LH3DPrimitive** primitive = (*submesh)->GetListPtrPrimitive();
				LH3DPrimitive** primitiveEnd = primitive + (*submesh)->GetPrimitiveCount();
				for (; primitive < primitiveEnd; primitive++)
				{
					int count = (*primitive)->GetVerticesCount();
					if (index < count)
					{
						LH3DVertex* vertex = (*primitive)->GetListVertex() + index;
						pos->Set(vertex->position);
						Game3dObject->matrix.TransformPoint(*pos);
						return true;
					}
					index -= count;
				}
			}
		}
	}
	return false;
}
