#ifndef BW1_DECOMP_PLAYER_COMPUTER_INFO_INCLUDED_H
#define BW1_DECOMP_PLAYER_COMPUTER_INFO_INCLUDED_H

#include "PlayerComputer.h" /* For class CPDesireNodeInfo */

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
