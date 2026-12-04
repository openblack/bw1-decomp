#ifndef BW1_DECOMP_FALLING_SPELL_INCLUDED_H
#define BW1_DECOMP_FALLING_SPELL_INCLUDED_H

#define FALLING_SPELL_STAGE_FINISHED 4

class FallingSpell
{
public:
	unsigned char field_0x0[0x20];
	int           Stage;
	unsigned char field_0x24[0x1c];

	// BW1W120 00527240 BW1M119 010d2740
	FallingSpell();
	// BW1W120 00527250 BW1M119 010d26b0
	~FallingSpell();
	// BW1W120 00526060 BW1M119 010d3a10
	void Init();
	// BW1W120 005264a0 BW1M119 010d3880
	void Close();
	// BW1W120 00526e00 BW1M119 010d2780
	void Update();
	// BW1W120 005267d0 BW1M119 010d2cc0
	void Draw();
};
static_assert(sizeof(FallingSpell) == 0x40, "Data type is of wrong size");

#endif /* BW1_DECOMP_FALLING_SPELL_INCLUDED_H */
