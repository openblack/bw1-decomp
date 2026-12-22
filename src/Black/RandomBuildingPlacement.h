#ifndef BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H
#define BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H

#include <Lionhead/LH3DLib/development/LH3DPolygonIsland.h> /* For class LH3DPolygonIsland */
#include <chlasm/Enum.h>                                    /* For enum SPELL_SEED_TYPE, enum TRIBE_TYPE */
#include <re_common.h>                                      /* For bool32_t */

// Forward Declares

class GPlayer;
struct MapCoords;
class Town;
class WorshipSite;

#define RANDOM_BUILDING_PLACEMENT_TOWN_SPELLS  4
#define RANDOM_BUILDING_PLACEMENT_TRIBE_SPELLS 3

#define RANDOM_BUILDING_PLACEMENT_BRUSHES_PATH  "scripts\\brushes\\"
#define RANDOM_BUILDING_PLACEMENT_FEATURES_PATH RANDOM_BUILDING_PLACEMENT_BRUSHES_PATH "features\\"

#ifndef VERSION_BW1W100
struct AltitudeRange
{
	float Highest; /* 0x0 */
	float Lowest;  /* 0x4 */
	float Average; /* 0x8 */
	float Range;   /* 0xc */

	// BW1W120 006de700 BW1M119 null
	void Calculate(const MapCoords& centre, float radius);
};
#endif

class RandomBuildingPlacement
{
public:
	// BW1W120 00c09aa8 BW1M119 null
	static SPELL_SEED_TYPE TownSpells[RANDOM_BUILDING_PLACEMENT_TOWN_SPELLS];
	// BW1W120 00c09ab8 BW1M119 null
	static SPELL_SEED_TYPE TribeSpells[TRIBE_TYPE_LAST][RANDOM_BUILDING_PLACEMENT_TRIBE_SPELLS];
	// BW1W120 00d4ef18 BW1M119 null
	static char FeatureFileName[0x100];
	// BW1W120 00d4f018 BW1M119 null
	static char BrushFileName[0x100];
	// BW1W120 00d4f118 BW1M119 null
	static int NumPlayers;
	// BW1W120 00d4f11c BW1M119 null
	static float FurthestTownDistance;
	// BW1W120 00d4f120 BW1M119 null
	static LH3DPolygonIsland* Island;
	// BW1W120 00d4f554 BW1M119 null
	static int CentreY;
	// BW1W120 00d4f558 BW1M119 null
	static int CentreX;
	// BW1W120 00d4f55c BW1M119 null
	static float BrushRadius;
	// BW1W120 00d4f560 BW1M119 null
	static float BrushDepth;
	// BW1W120 00d4f564 BW1M119 null
	static float BrushWidth;
	// BW1W120 00d4f58c BW1M119 null
	static int NextTownID;
	// BW1W120 00d4f590 BW1M119 null
	static LH3DPolygonIsland::SPoint* CurrentPoint;
	// BW1W120 00d4f594 BW1M119 01b46990
	static GPlayer* PlacementPlayer;

#ifndef VERSION_BW1W100
	// BW1W120 006de6d0 BW1M119 null
	static float GetSubtendedAngle(float inner_radius, float radius);
	// BW1W120 006de840 BW1M119 null
	static void PlaceAll(int num_players, int towns_per_player);
	// BW1W120 006dea00 BW1M119 null
	static void CreateClimate(int climate_type);
	// BW1W120 006deb80 BW1M119 null
	static void CreateCitadels(int num_players, int towns_per_player);
	// BW1W120 006decd0 BW1M119 null
	static void GetCurrentPosition(MapCoords* position);
	// BW1W120 006decf0 BW1M119 null
	static void CreatePlayerTowns(int player_number, int count);
	// BW1W120 006deef0 BW1M119 null
	static void CreateNeutralTowns();
	// BW1W120 006df250 BW1M119 null
	static void CreateFishFarms();
	// BW1W120 006df3d0 BW1M119 null
	static float GetCitadelDistanceRatio(Town* town);
	// BW1W120 006df450 BW1M119 null
	static void CreateTownResources(Town* town, bool owned);
	// BW1W120 006df600 BW1M119 null
	static void CreateFields(Town* town, int count);
	// BW1W120 006df780 BW1M119 null
	static void CreateRocks(Town* town, int count);
	// BW1W120 006df8d0 BW1M119 null
	static void AddTribeSpells(Town* town, WorshipSite* site);
	// BW1W120 006dfa40 BW1M119 null
	static void AddAllowedSpells(Town* town, int count);
	// BW1W120 006dfa90 BW1M119 null
	static void CreateOneShotSpells(int count);
	// BW1W120 006dfcb0 BW1M119 null
	static void CreateRocksBelowSlopes();
	// BW1W120 006dfe60 BW1M119 null
	static char* LoadRandomBrush(TRIBE_TYPE tribe_type);
	// BW1W120 006dff60 BW1M119 null
	static char* LoadRandomFeature(const char* name);
#endif
};

#endif /* BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_INCLUDED_H */
