#ifndef BW1_DECOMP_PLAYER_MESSAGE_INCLUDED_H
#define BW1_DECOMP_PLAYER_MESSAGE_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/Prss.h> /* For struct Prss */

#define PLAYER_MESSAGE_INPUT_ID     (-1)
#define PLAYER_MESSAGE_INPUT_LENGTH 48

class PlayerMessage : public Prss
{
public:
	int Data;

	// BW1W120 0066b580 BW1M119 null
	static PlayerMessage* Create(Prss* parent, int data);

	// BW1W120 0066b5e0 BW1M119 null
	virtual Prss* ProcessTurn();
	// BW1W120 0066b610 BW1M119 null
	virtual void Display();
	// BW1W120 0066b620 BW1M119 null
	virtual void ClickFunction(int id, int button, int data);
	// BW1W120 0066b630 BW1M119 null
	virtual void StringFunction(long id, char* text, int data);

	// BW1W120 inlined BW1M119 null
	PlayerMessage(int data) { Data = data; }
};
static_assert(sizeof(PlayerMessage) == 0x14, "Data type is of wrong size");

#endif /* BW1_DECOMP_PLAYER_MESSAGE_INCLUDED_H */
