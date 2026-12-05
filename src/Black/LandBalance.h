#ifndef BW1_DECOMP_LAND_BALANCE_INCLUDED_H
#define BW1_DECOMP_LAND_BALANCE_INCLUDED_H

class GameOSFile;
class LHOSFile;
struct MapCoords;

class GLandBalance
{
public:
	// BW1W120 00bf33f0
	static float LostTownScale;

	enum LAND_BALANCE
	{
		LAND_BALANCE_TOWN_BOREDOM,
		LAND_BALANCE_IMPRESSIVE,
		LAND_BALANCE_IMPRESSIVE_SPELL,
		LAND_BALANCE_MISSIONARY,
		LAND_BALANCE_VILLAGER_SPEEDUP,
		LAND_BALANCE_TREE_WOOD_VALUE,
		LAND_BALANCE_ARTIFACT_SPEED,
		LAND_BALANCE_VILLAGER_BELIEF_SPEED,
		LAND_BALANCE_LAST
	};

	// Static data

	// BW1W120 00d1a280 BW1M119 01b1e464
	static GLandBalance Values;

	// Static methods

	// BW1W120 inlined BW1M119 0137fa90
	static float GetValue(LAND_BALANCE type) { return Values.Value[type]; }
	// BW1W120 005e2890 BW1M119 0137faf0
	static void Init();
	// BW1W120 005e28f0 BW1M119 0137f9b0
	static void Init(LAND_BALANCE type, float value, GPlayer* player);
	// BW1W120 005e2900 BW1M119 0137f890
	static uint32_t SaveObject(LHOSFile& file, const MapCoords& coords);
	// BW1W120 005e2990 BW1M119 0137f7d0
	static bool SaveAll(GameOSFile& file);
	// BW1W120 005e29e0 BW1M119 0137f710
	static bool LoadAll(GameOSFile& file);
	// BW1W120 005e28c0 BW1M119 0137fa10
	static void ReInit();

	// BW1W120 inlined BW1M119 inlined
	GLandBalance() {}

	float Value[LAND_BALANCE_LAST];
};

#endif /* BW1_DECOMP_LAND_BALANCE_INCLUDED_H */
