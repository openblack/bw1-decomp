#ifndef BW1_DECOMP_FALLING_SPELL_INCLUDED_H
#define BW1_DECOMP_FALLING_SPELL_INCLUDED_H

class FallingSpell
{
public:
	FallingSpell();
	~FallingSpell();
	void          Close();
	void          Update();
	void          Init();
	unsigned char field_0x0[0x20];
	int           field_0x20;
	unsigned char field_0x24[0x1c];
	// BW1W120 005267d0 BW1M119 010d2cc0
	void Draw();
};

#endif /* BW1_DECOMP_FALLING_SPELL_INCLUDED_H */
