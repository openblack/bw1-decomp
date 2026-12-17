#ifndef BW1_DECOMP_PLAYER_COMPUTER_INFO_INCLUDED_H
#define BW1_DECOMP_PLAYER_COMPUTER_INFO_INCLUDED_H

#include "PlayerComputer.h" /* For class CPDesireNodeInfo */

static_assert(sizeof(CPDesireNodeInfo) == 0x78, "Data type is of wrong size");

class CPObjectInfo
{
public:
	static CPDesireNodeInfo* GetInfo();

	static CPDesireNodeInfo Infos[50];
};

class CPActionInfo
{
public:
	static CPDesireNodeInfo* GetInfo();

	static CPDesireNodeInfo Infos[54];
};

class CPDesireInfo
{
public:
	static CPDesireNodeInfo* GetInfo();

	static CPDesireNodeInfo Infos[19];
};

class CDesireTopLayerInfo
{
public:
	static CPDesireNodeInfo* GetInfo();

	static CPDesireNodeInfo Infos[6];
};

#endif /* BW1_DECOMP_PLAYER_COMPUTER_INFO_INCLUDED_H */
