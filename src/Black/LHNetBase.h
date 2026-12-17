#ifndef BW1_DECOMP_LH_NET_BASE_INCLUDED_H
#define BW1_DECOMP_LH_NET_BASE_INCLUDED_H

#include <stdint.h>
#include <string.h> /* For memset */

#include <Lionhead/LHMultiplayer/ver4.0/LHMPPacketSave.h> /* For struct LHReplayPacketInfo, enum LH_PACKET_SOURCE */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUser.h>      /* For struct LH_USER_ID */

#define LH_NET_BASE_CREATURE_MIND_PATH ".\\Scripts\\CreatureMind\\"

#define LH_NET_BASE_OTHER_LIST_USER_ID 9999999

#define LH_NET_BASE_INTERNET_CHECK_INTERVAL 400000

#define LH_NET_BASE_GAME_STATUS_GAME_OVER 2

class LHLobby;
class LHLobbyChannel;
class LHSession;
class LHTransport;
class LHTransportInfo;
class LHNetEvent;
class LHNetUser;
struct SetupBox;

enum LH_NET_STATE
{
	LH_NET_STATE_INTERNET = 1,
	LH_NET_STATE_LOCAL_LOBBY = 2,
	LH_NET_STATE_STANDALONE = 3,
};

class LHNetBase
{
public:
	LHLobby*           Lobby; /* 0x0 */
	LHLobby*           InternetLobby;
	LHLobby*           RemoteLobby;
	uint32_t           field_0xc;
	LHReplayPacketInfo ReplayInfo; /* 0x10 */
	LHTransport*       Transport;
	LHLobbyChannel*    Channel;
	LHSession*         Session;
	LHLobby*           CurrentLobby;
	LHNetUser*         User;
	LH_NET_STATE       State;
	uint32_t           field_0x34;
	uint32_t           field_0x38;
	void*              Peer;
	char               UserName[100];

	// BW1W120 005ea7b0 BW1M119 0137e780
	LHNetBase();
	// BW1W120 005ea920 BW1M119 0137e680
	~LHNetBase();

	// BW1W120 005ea770 BW1M119 inlined
	void ClearAllData();

	// BW1W120 005ebaa0 BW1M119 0137d1d0
	void ListenForChats();
	// BW1W120 005ea980 BW1M119 0137e440
	void Shutdown();
	// BW1W120 005eb970 BW1M119 0137d250
	static void UpdateUserData();
	// BW1W120 00d204a8
	static LHNetBase Instance;
	// BW1W120 00d2054c
	static SetupBox* MessageBox;
	// BW1W120 005eb890 BW1M119 0137d420
	LHNetEvent* Read(unsigned long timeout);
	// BW1W120 005eb430 BW1M119 0137d9d0
	void BroadcastIAmHere();
	// BW1W120 005eb020 BW1M119 0137dba0
	void RequestOnlineStatus(unsigned long count, unsigned long* user_ids, LHTransportInfo* transport_info);
	// BW1W120 005ebaf0 BW1M119 0137cd50
	void StartAGame(LH_PACKET_SOURCE source);
	// BW1W120 005eb120 BW1M119 0137da90
	void Ping(LHTransportInfo* info);
	// BW1W120 005eab10 BW1M119 0137e360
	void SendSpecial(wchar_t* text);
	// BW1W120 005eab60 BW1M119 0137e260
	wchar_t* AdjustMessage(wchar_t* text);
	// BW1W120 005eabe0 BW1M119 0137de30
	void Chat(LH_USER_ID user_id, wchar_t* text, LHTransportInfo* transport_info);
	// BW1W120 005eb470 BW1M119 0137d870
	void SendIAmHere(LHTransportInfo* transport_info);
	// BW1W120 005ebd20 BW1M119 0137cbc0
	int WaitUntilGameLoopStarted();
	// BW1W120 005eaf60 BW1M119 0137dcc0
	void SendToOtherList(wchar_t* text, LHTransportInfo* transport_info);
	// BW1W120 005eb4e0 BW1M119 0137d660
	void UDPSend(LHNetEvent* event);
	// BW1W120 005eb820 BW1M119 null
	bool32_t CheckForSuperPacket();
};

// BW1W120 005ea750 BW1M119 0137e980
void RunWebPage(const char* url);

#endif
