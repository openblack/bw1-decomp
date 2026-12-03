#ifndef BW1_DECOMP_CREATURE_SELECT_INCLUDED_H
#define BW1_DECOMP_CREATURE_SELECT_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/Prss.h> /* For struct Prss */

#define CREATURE_SELECT_BUTTON_WIDTH 12
#define CREATURE_SELECT_MENU_LINES   2

enum CREATURE_SELECT_TARGET
{
	CREATURE_SELECT_TARGET_NEW,
	CREATURE_SELECT_TARGET_OTHER,
	CREATURE_SELECT_TARGET_CONVERT
};

enum CREATURE_SELECT_BUTTON
{
	CREATURE_SELECT_BUTTON_TARGET = 1,
	CREATURE_SELECT_BUTTON_LOAD_OLD,
	CREATURE_SELECT_BUTTON_CREATURE_TYPE,
	CREATURE_SELECT_BUTTON_REMOVE,
	CREATURE_SELECT_BUTTON_REMOVE_OTHER,
	CREATURE_SELECT_BUTTON_CANCEL
};

class CreatureSelect : public Prss
{
public:
	bool32_t               ChoosingTarget;
	CREATURE_SELECT_TARGET Target;

	CreatureSelect() { ChoosingTarget = true; }

	// BW1W120 004f7210 BW1M119 null
	virtual Prss* ProcessTurn();
	// BW1W120 004f7250 BW1M119 null
	virtual void Display();
	// BW1W120 004f74d0 BW1M119 null
	virtual void ClickFunction(int id, int button, int data);

	// BW1W120 004f7190 BW1M119 null
	static CreatureSelect* Create(Prss* parent);

	// BW1W120 004f75b0 BW1M119 null
	void ChooseCreatureType(long creature_type);
};
static_assert(sizeof(CreatureSelect) == 0x18, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_SELECT_INCLUDED_H */
