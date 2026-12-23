#define LH_MULTIPLAYER_EXPORTS
#include "LHSession.h"

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include <GameSpy/src/GameSpy/gcdkey/gcdkeyc.h>
#include <Lionhead/LHLib/ver5.0/LHLinkedListIterator.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include "LHLobby.h"
#include "LHMPPacketSave.h"
#include "LHMessageServer.h"
#include "LHNetLog.h"
#include "LHNetEvent.h"
#include "LHNetUtils.h"
#include "LHPlayer.h"
#include "LHTransportInfo.h"

#define GAMESPY_CD_KEY              "4087-5c31-7b03-1f32"
#define LH_MESSAGE_SERVER_PORT      2612
#define SUPER_PACKET_HISTORY_SIZE   10
#define SYNC_POLL_TIMEOUT           10
#define MIGRATE_HOST_FLUSH_TIMEOUT  1000
#define CHECKSUM_FAILURE_TIMEOUT    10000
#define CONNECT_TO_NEW_HOST_TIMEOUT 10000
#define MIGRATION_TIMEOUT           25000

LHDynamicQueue<LHNetEvent*>    LHSession::SuperPacketQ;
LHDynamicQueue<unsigned long*> LHSession::SuperPacketNGTQ;

template <class T> static inline void EmptyQueue(LHDynamicQueue<T>* queue)
{
	LHDynamicQueueNode<T>* node = queue->Head;
	while (node != NULL)
	{
		LHDynamicQueueNode<T>* next = node->Next;
		delete node->Payload;
		delete node;
		node = next;
	}
	queue->Count = 0;
	queue->Tail = NULL;
	queue->Head = NULL;
}

template <class T> static inline T RemoveFromQueue(LHDynamicQueue<T>* queue)
{
	LHDynamicQueueNode<T>* node = queue->Head;
	T                      payload = node->Payload;
	queue->Head = node->Next;
	delete node;
	if (--queue->Count == 0)
	{
		queue->Tail = NULL;
		queue->Head = NULL;
	}
	return payload;
}

LH_RETURN LHSession::SendChecksum(unsigned long checksum, unsigned long game_turn, void* data, unsigned long length)
{
	LH_USER_ID    savedUser;
	unsigned long savedChecksum;
	unsigned long savedGameTurn;
	unsigned long savedLength;
	void*         savedData;
	LHNetEvent*   event;
	LHNetEvent*   savedEvent;

	if (IsSinglePlayer() || Players.count < 2 || !SendChecksums)
		return LH_OK;

	ChecksumCount++;
	if (SendFullChecksum)
		event = LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_CHECKSUM, GetUserID(), checksum, game_turn,
		                            GetUserID(), length, data);
	else
		event = LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_CHECKSUM, GetUserID(), checksum, game_turn,
		                            GetUserID(), 0, NULL);
	if (event == NULL)
		return LH_ERROR;

	switch (GetPacketSource())
	{
	case LH_PACKET_SOURCE_RECORD:
		GetMPPacketSave()->WriteEventToFile(event);
		break;
	case LH_PACKET_SOURCE_PLAYBACK:
		savedEvent = GetMPPacketSave()->ReadEventFromFile();
		if (savedEvent->GetType() != LH_NETEVENT_TYPE_MSERVE_CLIENT_CHECKSUM)
		{
			GetMPPacketSave()->UnReadEvent();
			break;
		}
		if (savedEvent->VDecode(LH_NETEVENT_TYPE_MSERVE_CLIENT_CHECKSUM, &savedChecksum, &savedGameTurn, &savedUser,
		                        &savedLength, &savedData) != LH_OK)
			return LH_FAIL;
		if (savedGameTurn != game_turn)
			return LH_FAIL;
		if (savedChecksum != checksum)
		{
			LHNetEvent* savedFailure =
				LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE, savedUser, true, savedChecksum,
			                        savedGameTurn, savedUser, savedLength, savedData);
			AddToIncomingEventQ(savedFailure);
			LHNetEvent* currentFailure = LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE, GetUserID(),
			                                                 false, checksum, game_turn, GetUserID(), length, data);
			AddToIncomingEventQ(currentFailure);
		}
		break;
	}
	return Write(event);
}

LH_RETURN LHSession::SendOOSChecksumAndWaitForSync(unsigned long checksum, unsigned long game_turn, void* data,
                                                   unsigned long length)
{
	if (IsSinglePlayer() || Players.count < 2 || !SendOOSChecksums)
		return LH_OK;

	OOSChecksumCount++;
	Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_FULL_CHECKSUM, GetUserID(), checksum, game_turn,
	                          GetUserID()));
	SyncAllAndStartSession(INFINITE);
	if (RawPeek(0, LH_NETEVENT_TYPE_MSERVE_CHECKSUM_SYNC) == NULL)
		return LH_OK;

	SendChecksums = false;
	SendOOSChecksums = false;
	memset(OOSData, 0, sizeof(OOSData));
	Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_CHECKSUM_DATA, GetUserID(), length, data));
	SyncAllAndStartSession(INFINITE);
	if (RawPeek(0, LH_NETEVENT_TYPE_MSERVE_CHECKSUM_DATA) != NULL)
	{
		LHSPrintf report;
		report.SetString("***OUT OF SYN IN OOS BUILD***\n");
		for (LHLinkedListIterator<LHPlayer*> it = Players.GetStart(); it; it++)
		{
			LHPlayer* player = it.Get();
			if (player != NULL)
			{
				LH_USER_ID    user;
				unsigned long size;
				void*         oosData;
				unsigned long playerChecksum;
				unsigned long playerGameTurn;

				LHNetEvent* event = RawRead(0, LH_NETEVENT_TYPE_MSERVE_CHECKSUM_DATA);
				event->VDecode(LH_NETEVENT_TYPE_MSERVE_CHECKSUM_DATA, &user, &size, &oosData);
				OOSData[player->GetPlayerID()].Set(oosData, size, GetPlayer(user));

				event = RawRead(0, LH_NETEVENT_TYPE_MSERVE_CHECKSUM_SYNC);
				if (event->VDecode(LH_NETEVENT_TYPE_MSERVE_CHECKSUM_SYNC, &playerChecksum, &playerGameTurn, &user) !=
				    LH_OK)
					return LH_FAIL;
				report.AppendString("<%s:%d> checksum: %d\n", LIBWCHAR2CHAR(GetPlayer(user)->GetName()), playerGameTurn,
				                    playerChecksum);
			}
		}
	}
	return LH_FAIL;
}

void LHSession::ClearAllData()
{
	LHConnection::ClearAllData();
	SendFullChecksum = false;
	memset(LastJoinChannelPlayerName, 0, sizeof(LastJoinChannelPlayerName));
	GameTickInterval = INFINITE;
	LastGameEventRead = NULL;
	LobbyChannel = NULL;
	GameLoopRunning = false;
	GameEventQ = NULL;
	OwnsGameEventQ = false;
	ChecksumFromFile = false;
	ChecksumErrorPlayer = NULL;
	SuperPacketReceived = false;
	GameFileReceived = false;
	LocalPlayer = NULL;
	Fake = false;
	memset(OOSData, 0, sizeof(OOSData));
	MGJInProgressFlag = false;
	SuperPacketGameTurn = -1;
	SuperPacketNumber = -1;
	OOSChecksumCount = -1;
	ChecksumCount = -1;
	EmptyQueue(&SuperPacketQ);
	EmptyQueue(&SuperPacketNGTQ);
	SendChecksums = true;
	SendOOSChecksums = true;
	LeftPlayer = NULL;
	memset(GamePlayerInfo, 0, sizeof(GamePlayerInfo));
}

char* LHSession::GetChannelName()
{
	return LobbyChannel->GetName();
}

void LHSession::ClearLastGameEventRead()
{
	delete LastGameEventRead;
	LastGameEventRead = NULL;
}

LH_RETURN LHSession::Write(void* packet, unsigned long length)
{
	LHNetEvent* event = LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_GAME_PACKET, LocalPlayer->GetPlayerID(),
	                                             length, packet);
	if (event == NULL)
		return LH_ERROR;
	if (Mode == LH_OPERATING_MODE_SYNCHRONOUS)
	{
		GameEventQ->Add(event);
		return LH_OK;
	}
	return Write(event);
}

void LHSession::SetupGamePlayerInfo()
{
	memset(GamePlayerInfo, 0, sizeof(GamePlayerInfo));
	for (LHLinkedNode<LHPlayer*>* node = Players.GetStart(); node != NULL; node = node->next.Get())
	{
		LHPlayer* player = node->payload;
		if (player->TeamNumber >= 1 && player->TeamNumber <= LH_MAX_TEAMS && player->TeamMemberNumber >= 1 &&
		    player->TeamMemberNumber <= LH_MAX_TEAM_MEMBERS)
		{
			GamePlayerInfo[player->TeamNumber - 1][player->TeamMemberNumber - 1].UserID = player->GetUserID().Number;
			GamePlayerInfo[player->TeamNumber - 1][player->TeamMemberNumber - 1].ClanID = player->ClanID;
		}
	}
}

void LHSession::SendDataPacketToAllGamePlayers(unsigned long type, void* data, int length)
{
	Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_DATA_PACKET, LocalPlayer->GetPlayerID(), type, length,
	                          data));
}

LH_RETURN LHSession::GetSuperPacketNextData(void** data, unsigned long* length, LHPlayer** player)
{
	if (!IsSinglePlayer() && GetLastEventRead()->GetType() != LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET)
		return LH_ERROR;
	if (GameEventQ->Count == 0)
		return LH_FAIL;

	ClearLastGameEventRead();
	LastGameEventRead = RemoveFromQueue(GameEventQ);
	*data = LastGameEventRead->GetDataPtr();
	*length = LastGameEventRead->GetDataLen();
	*player = LHPlayer::GetPlayerFromPlayerNumber(LastGameEventRead->GetUserID(), &Players);
	if (*player != NULL)
		return LH_OK;
	return LH_ERROR;
}

void LHSession::ClearGameEventQ()
{
	if (OwnsGameEventQ)
	{
		OwnsGameEventQ = false;
		if (GameEventQ != NULL)
			EmptyQueue(GameEventQ);
		delete GameEventQ;
		GameEventQ = NULL;
	}
	ClearLastGameEventRead();
}

LH_RETURN LHSession::ProcessEvent(LHNetEvent* net_event)
{
	long type = net_event->GetType();
	switch (type)
	{
	case LH_NETEVENT_TYPE_REMOVE_CONNECTION:
		return ProcessMServeHostMigration(net_event);
	case LH_NETEVENT_TYPE_SERVER_NEW_IDLE_TIME:
		return ProcessServerNewIdleTime(net_event);
	case LH_NETEVENT_TYPE_MSERVE_GREETING:
		return ProcessMServeGreeting(net_event);
	case LH_NETEVENT_TYPE_SERVER_SHUTDOWN:
		return ProcessServerShutdown();
	case LH_NETEVENT_TYPE_MSERVE_PLAYER_LIST:
		return ProcessMServePlayerList(net_event);
	case LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET:
		return ProcessMServeSuperPacket(net_event);
	case LH_NETEVENT_TYPE_MSERVE_STOP_GAME_LOOP:
		GameLoopRunning = false;
		return LH_OK;
	case LH_NETEVENT_TYPE_SERVER_ERROR:
	case LH_NETEVENT_TYPE_MSERVE_CHECKSUM_SYNC:
	case LH_NETEVENT_TYPE_MSERVE_HOST_MIGRATION_COMPLETE:
	case LH_NETEVENT_TYPE_MSERVE_CLIENT_DATA_PACKET:
		return LH_OK;
	case LH_NETEVENT_TYPE_MSERVE_GAME_LOOP_STARTED:
		return ProcessMServeGameLoopStarted(net_event);
	case LH_NETEVENT_TYPE_MSERVE_TERMINATE_GAME_LOOP:
		Close();
		return LH_OK;
	case LH_NETEVENT_TYPE_MSERVE_RESTART_GAME_LOOP:
	case LH_NETEVENT_TYPE_MSERVE_SYNC_COMPLETE:
		GameLoopRunning = true;
		return LH_OK;
	case LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE:
		SendChecksums = false;
		return ProcessMServeCheckSumFailure(net_event);
	case LH_NETEVENT_TYPE_MSERVE_GAME_FILE:
		return ProcessMServeGameFile(net_event);
	case LH_NETEVENT_TYPE_MSERVE_MGJ:
		return ProcessMServeMGJ(net_event);
	case LH_NETEVENT_TYPE_MSERVE_CHALLENGE_KEY:
		return ProcessMServeChallengeKey(net_event);
	case LH_NETEVENT_TYPE_MSERVE_HOST_MIGRATION:
		return ProcessMServeHostMigration(net_event);
	default:
		return LH_FAIL;
	}
}

LH_RETURN LHSession::ProcessServerShutdown()
{
	return LH_OK;
}

LH_RETURN LHSession::ProcessMServeGreeting(LHNetEvent* net_event)
{
	char*         serverName;
	unsigned long serverProtocolVersion;
	unsigned long protocolVersion;

	if (net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_GREETING, &serverName, &serverProtocolVersion, &protocolVersion,
	                       &SendFullChecksum) != LH_OK)
		return LH_ERROR;
	if (protocolVersion != LHMessageServer::GetMServeProtocolVersion())
	{
		Close();
		return LH_FAIL;
	}
	return LH_OK;
}

LH_RETURN LHSession::ProcessMServeRequestLastSuperpacketData(LHNetEvent* net_event)
{
	unsigned long firstTurn;
	unsigned long length;

	if (net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_REQUEST_LAST_SUPERPACKET_DATA, &firstTurn) != LH_OK)
		return LH_FAIL;
	void*       block = BuildSuperpacketDatablock(firstTurn, &length);
	LHNetEvent* reply =
		LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_LAST_SUPERPACKET_DATA, GetUserID(), length, block);
	free(block);
	Write(reply);
	return LH_OK;
}

void* LHSession::BuildSuperpacketDatablock(unsigned long first_turn, unsigned long* length)
{
	LHNetEvent*                         events[SUPER_PACKET_HISTORY_SIZE + 1];
	LHDynamicQueueNode<LHNetEvent*>*    node = SuperPacketQ.Head;
	LHDynamicQueueNode<unsigned long*>* turnNode = SuperPacketNGTQ.Head;

	memset(events, 0, sizeof(events));
	for (; node != NULL; node = node->Next)
	{
		unsigned long turn = *turnNode->Payload;
		if (turn >= first_turn)
			events[turn - first_turn] = node->Payload;
		turnNode = turnNode->Next;
	}

	unsigned long size = 0;
	int           i;
	for (i = 0; events[i] != NULL; i++)
		size += (unsigned short)(events[i]->GetPacket()->GetDataLen() + sizeof(unsigned short));

	unsigned char* block = (unsigned char*)malloc(size);
	unsigned long  offset = 0;
	for (i = 0; events[i] != NULL; i++)
	{
		LHPacket*      packet = events[i]->GetPacket();
		unsigned char* destination = block + offset;
		unsigned long  packetLength = (unsigned short)(packet->GetDataLen() + sizeof(unsigned short));
		offset += packetLength;
		memcpy(destination, packet, packetLength);
	}
	*length = offset;
	return block;
}

LH_RETURN LHSession::ProcessMServeCheckSumFailure(LHNetEvent* net_event)
{
	bool32_t      fromFile;
	unsigned long checksum;
	unsigned long gameTurn;
	unsigned long size;
	void*         data;

	if (net_event->GetDataLen() == 0)
		return LH_OK;

	LH_USER_ID user;
	LH_USER_ID failedUser;
	memset(OOSData, 0, sizeof(OOSData));
	if (net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE, &fromFile, &checksum, &gameTurn, &user, &size,
	                       &data) != LH_OK)
		return LH_FAIL;

	failedUser = user;
	ChecksumErrorData = data;
	ChecksumErrorLength = size;
	ChecksumFromFile = fromFile;
	LHPlayer* player = GetPlayer(user);
	OOSData[player->GetPlayerID()].Set(data, size, player);

	for (LHLinkedNode<LHPlayer*>* node = Players.GetStart(); node != NULL; node = node->next.Get())
	{
		LHPlayer* other = node->payload;
		if (other != NULL && other->GetUserID() != failedUser)
		{
			LHNetEvent* event = RawRead(CHECKSUM_FAILURE_TIMEOUT, LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE);
			if (event != NULL)
			{
				event->VDecode(LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE, &fromFile, &checksum, &gameTurn, &user, &size,
				               &data);
				LHPlayer* player = GetPlayer(user);
				OOSData[player->GetPlayerID()].Set(data, size, player);
			}
		}
	}

	AddToFrontOfIncomingEventQ(
		LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE, GetUserID(), 0, NULL));
	if (GetPacketSource() != LH_PACKET_SOURCE_PLAYBACK)
		ChecksumErrorPlayer = LHPlayer::GetPlayer(user, &Players);
	if (GetPacketSource() == LH_PACKET_SOURCE_RECORD)
	{
		GetMPPacketSave()->Info.OutOfSyncGameTurn = gameTurn;
		GetMPPacketSave()->UpdateInfoBlock();
	}
	return LH_FAIL;
}

LHPlayer* LHSession::GetPlayerFromNum(unsigned long player_number)
{
	for (LHLinkedNode<LHPlayer*>* node = Players.GetStart(); node != NULL; node = node->next.Get())
	{
		LHPlayer* player = node->payload;
		if (player != NULL && player->GetPlayerID() == player_number)
			return player;
	}
	return NULL;
}

LH_RETURN LHSession::ProcessMServePlayerList(LHNetEvent* net_event)
{
	char*                   channelName;
	wchar_t*                playerName;
	LH_USER_ID              user;
	LH_PLAYER_EVENT         playerEvent;
	LHLinkedList<LHPlayer*> playerList;
	LHPlayer*               player;

	playerName = NULL;
	net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_PLAYER_LIST, &channelName, &playerName, &user, &playerEvent,
	                   LHPlayer::Create, &playerList);
	if (LHPlayer::GetPlayer(user, &Players) != NULL && playerEvent == LH_PLAYER_EVENT_JOINED)
	{
		SetLastEventReadToBeIgnored();
		playerList.DeleteAll();
		return LH_OK;
	}

	if (playerEvent == LH_PLAYER_EVENT_LEFT)
	{
		player = LHPlayer::GetPlayer(user, &Players);
		if (player != NULL)
		{
			Players.Remove(player);
			delete LeftPlayer;
			LeftPlayer = player;
		}
	}
	else
	{
		player = LHPlayer::GetPlayer(user, &playerList);
		for (LHLinkedListIterator<LHPlayer*> it = playerList.GetStart(); it; it++)
		{
			LHPlayer* listed = it.Get();
			if (GetPlayer(listed->GetUserID()) == NULL)
			{
				LHPlayer* newPlayer = new LHPlayer;
				newPlayer->SetDetails(listed);
				Players.Add(newPlayer);
			}
		}
	}

	wcscpy(LastJoinChannelPlayerName, playerName);
	LastJoinChannelEvent = playerEvent;
	LastJoinPlayerID = player != NULL ? player->PlayerId : LH_ALL_USERS_ID;
	for (LHLinkedListIterator<LHPlayer*> it = Players.GetStart(); it; it++)
	{
		LHPlayer* sessionPlayer = it.Get();
		if (IsThisMe(sessionPlayer))
		{
			LocalPlayer = sessionPlayer;
			break;
		}
	}
	playerList.DeleteAll();

	LHLinkedList<LHPlayer*> sorted;
	while (Players.count != 0)
	{
		LHPlayer* highest = NULL;
		for (LHLinkedListIterator<LHPlayer*> it = Players.GetStart(); it; it++)
		{
			LHPlayer* candidate = it.Get();
			if (highest == NULL || candidate->PlayerId > highest->PlayerId)
				highest = candidate;
		}
		Players.Remove(highest);
		sorted.Add(highest);
	}
	Players.head = sorted.head;
	Players.count = sorted.count;
	sorted.count = 0;
	sorted.head = NULL;
	return LH_OK;
}

LHPlayer* LHSession::GetLobbyPlayer(LHPlayer* player)
{
	if (Fake)
		return NULL;
	if (LobbyChannel == NULL)
		return NULL;
	for (LHLinkedNode<LHPlayer*>* node = LobbyChannel->Players.GetStart(); node != NULL; node = node->next.Get())
	{
		LHPlayer* lobbyPlayer = node->payload;
		if (lobbyPlayer->GetUserID() == player->GetUserID())
			return lobbyPlayer;
	}
	return NULL;
}

LHSession::~LHSession()
{
	delete LeftPlayer;
	Close();
}

void LHSession::FakeOpen(LHNetUser* user)
{
	LHTransportInfo transportInfo(LH_TRANSPORT_TYPE_BASE);

	RawOpen(user, &transportInfo);
	LHPlayer* player = new LHPlayer(user);
	player->PlayerId = 0;
	LocalPlayer = player;
	Players.Add(LocalPlayer);
	LobbyChannel = new LHLobbyChannel;
	OwnsGameEventQ = true;
	GameEventQ = new LHDynamicQueue<LHNetEvent*>;
	GameLoopRunning = true;
	Fake = true;
}

bool32_t LHSession::IsSinglePlayer()
{
	if (!IsOpen())
		return false;
	if (LobbyChannel == NULL)
		return true;
	return Mode != LH_OPERATING_MODE_ASYNCHRONOUS;
}

LH_RETURN LHSession::ProcessMServeMGJ(LHNetEvent* net_event)
{
	unsigned long joiningUser = 0;
	LHLobby*      lobby = GetLobby();

	if (lobby == NULL || lobby->IsDisconnected())
		return LH_FAIL;
	if (net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_MGJ, &joiningUser) != LH_OK)
		return LH_ERROR;
	if (LHLobby::MGJCallback != NULL)
	{
		switch (LHLobby::MGJCallback(LHLobby::MGJCallbackParam))
		{
		case LH_MGJ_CALLBACK_RETURN_REFUSE:
			lobby->FeedbackLastError(LobbyChannel->GetName());
			return LH_FAIL;
		case LH_MGJ_CALLBACK_RETURN_ACCEPT:
			break;
		case LH_MGJ_CALLBACK_RETURN_SAVES_COMPLETE:
			SavesCompleteForMGJ();
			break;
		default:
			return LH_ERROR;
		}
	}
	return LH_OK;
}

void LHSession::SavesCompleteForMGJ()
{
	LHLobby* lobby = GetLobby();
	lobby->SendUserFileToServer(GetChannelName());
	if (MessageServerRunningHere())
	{
		Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_GAME_FILE_SAVED, GetUserID(), 0, NULL));
		MGJInProgressFlag = false;
	}
}

LH_RETURN LHSession::ProcessMServeGameFile(LHNetEvent* net_event)
{
	char*         fileName;
	unsigned long fileUser = 0;
	long          gameTurn;
	LHLobby*      lobby = GetLobby();

	if (net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_GAME_FILE, &fileName, &fileUser, &gameTurn) != LH_OK)
		return LH_ERROR;
	SuperPacketGameTurn = gameTurn - 1;
	GameFileReceived = true;
	lobby->CheckSessionReady(LobbyChannel);
	return LH_OK;
}

LH_RETURN LHSession::ProcessMServeChallengeKey(LHNetEvent* net_event)
{
	unsigned long challenge;
	char          response[LH_MSERVE_CHALLENGE_RESPONSE_SIZE];

	memcpy(&challenge, net_event->GetDataPtr(), sizeof(challenge));
	gcd_compute_response(GAMESPY_CD_KEY, LHSPrintf("%d", challenge).Text, response);
	return Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_CHALLENGE_RESPONSE, GetUserID(),
	                                      strlen(response) + 1, response));
}

LHPlayer* LHSession::GetPlayer(LH_USER_ID user_id)
{
	for (LHLinkedNode<LHPlayer*>* node = Players.GetStart(); node != NULL; node = node->next.Get())
	{
		LHPlayer* player = node->payload;
		if (player->GetUserID().Number == user_id.Number)
			return player;
	}
	return NULL;
}

LH_RETURN LHSession::ProcessMServeSuperPacket(LHNetEvent* net_event)
{
	long gameTurn;

	SuperPacketReceived = true;
	if (GetPacketSource() == LH_PACKET_SOURCE_PLAYBACK)
	{
		LHNetEvent* received = net_event;
		net_event = GetMPPacketSave()->ReadEventFromFile();
		if (net_event == NULL)
		{
			SetPacketSource(LH_PACKET_SOURCE_NETWORK);
			net_event = received;
		}
		else if (Mode == LH_OPERATING_MODE_SYNCHRONOUS)
		{
			EmptyQueue(GameEventQ);
		}
	}

	if (Mode != LH_OPERATING_MODE_SYNCHRONOUS || GetPacketSource() == LH_PACKET_SOURCE_PLAYBACK)
	{
		if (net_event->DecodeMServeSuperPacket(GameEventQ, &gameTurn) != LH_OK)
			return LH_ERROR;
		if (GetPacketSource() == LH_PACKET_SOURCE_RECORD)
			GetMPPacketSave()->WriteEventToFile(net_event);
	}
	else
	{
		gameTurn = net_event->GetNetGameTurn();
		if (net_event->GetDataLen() != sizeof(gameTurn))
			return LH_ERROR;
		if (GetPacketSource() == LH_PACKET_SOURCE_RECORD)
		{
			LHNetEvent* superPacket =
				LHNetEvent::CreateMServeSuperPacket(net_event->GetUserID(), gameTurn, GameEventQ, false);
			GetMPPacketSave()->WriteEventToFile(superPacket);
			delete superPacket;
		}
	}

	ClearLastGameEventRead();
	SuperPacketGameTurn = gameTurn;
	SuperPacketNumber++;
	SuperPacketQ.Add(LHNetEvent::CreateFromEvent(net_event));
	unsigned long* number = new unsigned long;
	*number = SuperPacketNumber;
	SuperPacketNGTQ.Add(number);
	if (SuperPacketQ.Count > SUPER_PACKET_HISTORY_SIZE)
	{
		delete RemoveFromQueue(&SuperPacketQ);
		number = RemoveFromQueue(&SuperPacketNGTQ);
		delete number;
	}
	return LH_OK;
}

LH_RETURN LHSession::ProcessServerNewIdleTime(LHNetEvent* net_event)
{
	unsigned long idleTime;
	char*         userName;

	net_event->VDecode(LH_NETEVENT_TYPE_SERVER_NEW_IDLE_TIME, &idleTime, &userName);
	GameTickInterval = idleTime;
	return LH_OK;
}

LH_RETURN LHSession::ProcessMServeGameLoopStarted(LHNetEvent* net_event)
{
	unsigned long tickInterval;

	LHLobby::GameRunning = true;
	if (GetPacketSource() != LH_PACKET_SOURCE_NETWORK)
		GetMPPacketSave()->Open(GetPacketSource(), this);
	SuperPacketReceived = true;
	if (net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_GAME_LOOP_STARTED, &tickInterval) != LH_OK)
		return LH_FAIL;
	GameTickInterval = tickInterval;
	return LH_OK;
}

bool LHSession::SyncPoint(char* name, int value)
{
	char* data = (char*)malloc(sizeof(value) + strlen(name) + 1);
	*(int*)data = value;
	strcpy(data + sizeof(value), name);
	bool result = SyncData(sizeof(value) + strlen(name) + 1, data, false);
	free(data);
	return result;
}

bool LHSession::SyncData(unsigned long length, void* data, bool wait)
{
	if (this == NULL || IsDisconnected() || IsSinglePlayer())
		return true;
	Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_SYNC_PACKET, GetUserID(), length, data));
	while (RawPeek(SYNC_POLL_TIMEOUT, LH_NETEVENT_TYPE_MSERVE_SYNC_COMPLETE) == NULL)
		;
	RawRead(0, LH_NETEVENT_TYPE_MSERVE_SYNC_COMPLETE);
	if (RawPeek(0, LH_NETEVENT_TYPE_MSERVE_SYNC_DATA_FAILED) != NULL)
		return false;
	return true;
}

LH_RETURN LHSession::SyncAllAndStartSession(unsigned long timeout)
{
	Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_SYNC_PACKET, GetUserID(), 0, NULL));
	while (RawPeek(INFINITE, LH_NETEVENT_TYPE_MSERVE_SYNC_COMPLETE) == NULL)
	{
		if (IsDisconnected())
			return LH_FAIL;
	}
	RawRead(0, LH_NETEVENT_TYPE_MSERVE_SYNC_COMPLETE);
	return LH_OK;
}

void LHSession::Close()
{
	if (IsOpen())
	{
		ClearGameEventQ();
		Players.DeleteAll();
		if (Fake)
		{
			delete LobbyChannel;
			LobbyChannel = NULL;
		}
		LHLobby::GameRunning = false;
		LHConnection::Close();
	}
}

LH_RETURN LHSession::SetIdlePeriod(unsigned long period)
{
	if (GameTickInterval == period)
		return LH_OK;
	return Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_CLIENT_NEW_IDLE_TIME, GetUserID(), period));
}

LH_RETURN LHSession::StopSession()
{
	return Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_STOP_GAME_LOOP, GetUserID(), 0, NULL));
}

LH_RETURN LHSession::StartSession()
{
	return Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_RESTART_GAME_LOOP, GetUserID(), 0, NULL));
}

LH_RETURN LHSession::CloseSession()
{
	return Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_TERMINATE_GAME_LOOP, GetUserID(), 0, NULL));
}

LH_RETURN LHSession::Open(LHNetUser* user, LHLobbyChannel* lobby_channel, LHTransportInfo* transport_info, bool32_t mgj,
                          LHMessageServer* message_server)
{
	if (transport_info != NULL && transport_info->type != LH_TRANSPORT_TYPE_TCP && message_server == NULL)
		return LH_ERROR;
	if (transport_info != NULL && transport_info->type == LH_TRANSPORT_TYPE_TCP && message_server != NULL)
		return LH_ERROR;

	LobbyChannel = lobby_channel;
	if (mgj)
		MGJInProgressFlag = true;
	if (OpenClientConnection(user, transport_info) != LH_OK)
		return LH_FAIL;
	if (transport_info->type != LH_TRANSPORT_TYPE_TCP && message_server->ConnectToConnection(this) != LH_OK)
	{
		Close();
		return LH_ERROR;
	}

	if (Mode == LH_OPERATING_MODE_SYNCHRONOUS)
	{
		OwnsGameEventQ = false;
		GameEventQ = &message_server->EventQueue;
	}
	else
	{
		OwnsGameEventQ = true;
		GameEventQ = new LHDynamicQueue<LHNetEvent*>;
	}
	GameLoopRunning = true;
	if (mgj)
		Read(INFINITE, LH_NETEVENT_TYPE_MSERVE_GAME_FILE);
	Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_CLIENT_REQUEST_PROTOCOL, GetUserID(),
	                          LHMessageServer::GetMServeProtocolVersion()));

	LHTransportInfo local;
	GetTransportInfo(&local, true);
	if (local.type == LH_TRANSPORT_TYPE_TCP)
	{
		if (strlen(local.GetIP()) != 0)
			Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_LOCAL_ADDRESS, GetUserID(), local.GetIP()));
	}
	return LH_OK;
}

LH_PACKET_SOURCE LHSession::GetPacketSource()
{
	return LobbyChannel->GetPacketSource();
}

void LHSession::SetPacketSource(LH_PACKET_SOURCE source)
{
	LobbyChannel->SetPacketSource(source);
	if (source == LH_PACKET_SOURCE_NETWORK)
	{
		if (GetMPPacketSave()->IsOpen())
		{
			GetMPPacketSave()->RestoreOriginalPlayerList(this);
			GetMPPacketSave()->Close();
		}
	}
}

LHMPPacketSave* LHSession::GetMPPacketSave()
{
	return &LobbyChannel->PacketSave;
}

LHMessageServer* LHSession::GetMessageServer()
{
	return LobbyChannel->InternalMessageServer;
}

bool32_t LHSession::MessageServerRunningHere()
{
	return (bool32_t)LobbyChannel->InternalMessageServer;
}

LHLobby* LHSession::GetLobby()
{
	if (LobbyChannel == NULL)
		return NULL;
	return LobbyChannel->GetLobby();
}

bool32_t LHSession::NextPacketIsSuperpacket()
{
	LHNetEvent* event = Peek(0);
	if (event != NULL)
		return event->GetType() == LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET;
	return false;
}

void LHSession::GetLastJoinChannelInfo(wchar_t** name, LH_PLAYER_EVENT* event, unsigned long* player_id)
{
	*name = LastJoinChannelPlayerName;
	*event = LastJoinChannelEvent;
	if (player_id != NULL)
		*player_id = LastJoinPlayerID;
}

void LHSession::GetLastJoinChannelInfo(wchar_t** name, LH_PLAYER_EVENT* event)
{
	GetLastJoinChannelInfo(name, event, NULL);
}

void* LHSession::GetUserData(LHPlayer* player)
{
	if (player == NULL)
		return NULL;
	if (player->GetUserID() == GetUserID())
		return LHLobby::UserData;
	return player->UserData;
}

unsigned long LHSession::GetUserDataLen(LHPlayer* player)
{
	if (player == NULL)
		return 0;
	if (player->GetUserID() == GetUserID())
		return LHLobby::UserDataLen;
	return player->UserDataLen;
}

void LHSession::EmptyEventQ()
{
	if (IsOpen())
		EmptyQueue(GameEventQ);
}

LHSession* LHSession::Create(bool host, LHNetUser* user, LHTransportInfo* transport_info, char* channel_name,
                             unsigned long num_players, unsigned long idle_time, void* game_data,
                             unsigned long game_data_length, wchar_t player_names[][LH_MAX_NAME_LENGTH],
                             LH_USER_ID player_ids[])
{
	LHMessageServer* server = NULL;
	LHTransportInfo  localTransportInfo;
	unsigned short   port = LH_MESSAGE_SERVER_PORT;

	LHLobby::MSAcceptorInfo.Set(LH_TRANSPORT_TYPE_UDP, sizeof(port), &port);
	LHLobby::TakeServerOffLan();
	if (host)
	{
		server = LHLobby::StartInternalMessageServer(user, channel_name, num_players, idle_time,
		                                             LH_OPERATING_MODE_ASYNCHRONOUS, 0, player_names, player_ids);
		if (server == NULL)
			return NULL;
	}

	LHSession* session = new LHSession;
	session->LobbyChannel = new LHLobbyChannel;
	session->LobbyChannel->InternalMessageServer = server;
	session->LobbyChannel->SetName(channel_name);
	session->LobbyChannel->SetGameData(game_data_length, game_data);
	session->LobbyChannel->Session = session;
	if (host)
	{
		localTransportInfo.type = LH_TRANSPORT_TYPE_ASYNC;
		session->Open(user, session->LobbyChannel, &localTransportInfo, false, server);
		server->ForceEventProcess();
	}
	else
	{
		session->Open(user, session->LobbyChannel, transport_info, false, NULL);
	}
	session->Fake = true;
	if (!session->IsOpen())
	{
		delete session;
		return NULL;
	}
	return session;
}

LH_RETURN LHSession::SetUserData(LH_USER_ID user_id, char* user_file, unsigned long length, void* data)
{
	for (LHLinkedNode<LHPlayer*>* node = Players.GetStart(); node != NULL; node = node->next.Get())
	{
		LHPlayer* player = node->payload;
		if (player != NULL && player->GetUserID() == user_id)
		{
			player->SetUserFile(user_file);
			player->SetUserData(data, length);
			return LH_OK;
		}
	}
	return LH_ERROR;
}

void LHSession::MigrateHost()
{
	if (IsOpen() && !IsDisconnected() && MessageServerRunningHere() && !IsDisconnected() && IsInternal() &&
	    !IsSinglePlayer())
	{
		Write(LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_MIGRATE_HOST, GetUserID(), 0, NULL));
		Flush(MIGRATE_HOST_FLUSH_TIMEOUT);
	}
}

LH_RETURN LHSession::ProcessMServeHostMigration(LHNetEvent* net_event)
{
	LH_USER_ID                  myID = GetUserID();
	LHDynamicQueue<LHNetEvent*> playerLists;

	if (GetMessageServer() != NULL && IsInternal() && net_event->GetUserID().Number == GetUserID().Number &&
	    LobbyChannel != NULL)
	{
		LobbyChannel->ClearInternalMessageServer();
		Disconnect();
		return LH_OK;
	}

	Disconnect();
	for (;;)
	{
		LH_USER_ID      hostID = GetHost()->GetUserID();
		LHTransportInfo transportInfo;
		if (MakeNextPlayerHost(&transportInfo) != LH_OK)
			return LH_FAIL;
		playerLists.Add(LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_PLAYER_LIST, myID, LobbyChannel->GetName(),
		                                    GetPlayer(hostID)->GetName(), hostID, LH_PLAYER_EVENT_LEFT, &Players));
		if (GetHost()->GetUserID() == GetUserID())
			break;
		if (ConnectToNewHost(&transportInfo) == LH_OK)
			goto wait;
	}
	if (HostSession(&playerLists) != LH_OK)
		return LH_FAIL;

wait:
	WaitForMigrationCompleted();
	if (IsOpen())
	{
		AddToIncomingEventQ(
			LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_HOST_MIGRATION_COMPLETE, LH_EVERYONE, 0, NULL));
		while (playerLists.Count != 0)
			AddToIncomingEventQ(RemoveFromQueue(&playerLists));
	}
	return LH_ERROR;
}

void LHSession::WaitForMigrationCompleted()
{
	LHTimer     timer;
	LHNetEvent* event;

	timer.Restart(0);
	do
	{
		event = RawPeek(0, LH_NETEVENT_TYPE_MSERVE_GAME_LOOP_STARTED);
		if (event != NULL)
			break;
		event = RawRead(0, LH_NETEVENT_TYPE_MSERVE_REQUEST_LAST_SUPERPACKET_DATA);
		if (event != NULL)
		{
			ProcessMServeRequestLastSuperpacketData(event);
			event = NULL;
		}
	} while ((unsigned long)timer.MSeconds() <= MIGRATION_TIMEOUT);
	if (event == NULL)
		Close();
}

LH_RETURN LHSession::ConnectToNewHost(LHTransportInfo* transport_info)
{
	LHNetUser* user = NetUser;
	LHConnection::Close();

	LHTimer timer;
	timer.Restart(0);
	transport_info->address.port = LH_MESSAGE_SERVER_PORT;
	do
	{
		Open(user, LobbyChannel, transport_info, false, NULL);
		if (IsOpen())
			break;
	} while ((unsigned long)timer.MSeconds() <= CONNECT_TO_NEW_HOST_TIMEOUT);
	if (!IsOpen())
		return LH_FAIL;
	Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_LAST_SUPER_PACKET, GetUserID(), SuperPacketNumber));
	return LH_OK;
}

LH_RETURN LHSession::HostSession(LHDynamicQueue<LHNetEvent*>* player_lists)
{
	memset(LastJoinChannelPlayerName, 0, sizeof(LastJoinChannelPlayerName));
	GameLoopRunning = false;
	SuperPacketReceived = false;
	GameFileReceived = false;

	LH_USER_ID playerIDs[LH_MAX_GAME_PLAYERS];
	wchar_t    playerNames[LH_MAX_GAME_PLAYERS][LH_MAX_NAME_LENGTH];
	memset(playerNames, 0, sizeof(playerNames));
	memset(playerIDs, 0, sizeof(playerIDs));

	int count = 0;
	for (LHLinkedListIterator<LHPlayer*> it = Players.GetStart(); it; it++)
	{
		LHPlayer* player = it.Get();
		wcscpy(playerNames[count], player->Name);
		playerIDs[count] = player->GetUserID();
		count++;
	}

	for (LHDynamicQueueNode<LHNetEvent*>* listNode = player_lists->Head; listNode != NULL; listNode = listNode->Next)
	{
		LHNetEvent*             event = listNode->Payload;
		char*                   channelName;
		wchar_t*                playerName;
		LH_USER_ID              user;
		LH_PLAYER_EVENT         playerEvent;
		LHLinkedList<LHPlayer*> playerList;

		event->VDecode(LH_NETEVENT_TYPE_MSERVE_PLAYER_LIST, &channelName, &playerName, &user, &playerEvent,
		               LHPlayer::Create, &playerList);
		for (int i = 0; i < count; i++)
		{
			if (playerIDs[i] == user)
			{
				playerIDs[i] = LH_USER_ID(0);
				break;
			}
		}
		playerList.DeleteAll();
	}

	LHNetUser*      user = NetUser;
	LHTransportInfo transportInfo;
	{
		unsigned short port = LH_MESSAGE_SERVER_PORT;
		LHLobby::MSAcceptorInfo.Set(LH_TRANSPORT_TYPE_UDP, sizeof(port), &port);
	}
	unsigned long    playerListCount = player_lists->Count;
	LHMessageServer* server = LHLobby::StartInternalMessageServer(
		user, LobbyChannel->GetName(), Players.count - playerListCount, GameTickInterval,
		LH_OPERATING_MODE_ASYNCHRONOUS, SuperPacketNumber + 1, playerNames, playerIDs);
	if (server == NULL)
		return LH_ERROR;
	LobbyChannel->InternalMessageServer = server;
	transportInfo.type = LH_TRANSPORT_TYPE_ASYNC;
	LHConnection::Close();
	Open(user, LobbyChannel, &transportInfo, false, server);
	server->ForceEventProcess();
	if (!IsOpen())
		return LH_ERROR;
	Write(LHNetEvent::VCreate(LH_NETEVENT_TYPE_MSERVE_CLIENT_LAST_SUPER_PACKET, GetUserID(), SuperPacketNumber));
	return LH_OK;
}

LH_RETURN LHSession::MakeNextPlayerHost(LHTransportInfo* transport_info)
{
	LHLinkedListIterator<LHPlayer*> it = Players.GetStart();
	LHPlayer*                       player;

	for (;; it++)
	{
		if (it.Node == NULL)
			return LH_OK;
		player = it.Get();
		if (player->TransportInfo.type == LH_TRANSPORT_TYPE_ASYNC)
			break;
	}
	player->SetTransportInfo(&LHTransportInfo(LH_TRANSPORT_TYPE_UNSPECIFIED));
	it++;
	LHPlayer* next = it.Get();
	if (next == NULL)
		return LH_ERROR;
	transport_info->Set(next->GetTransportInfo());
	next->SetTransportInfo(&LHTransportInfo(LH_TRANSPORT_TYPE_ASYNC));
	return LH_OK;
}

LHPlayer* LHSession::GetHost()
{
	for (LHLinkedNode<LHPlayer*>* node = Players.GetStart(); node != NULL; node = node->next.Get())
	{
		LHPlayer* player = node->payload;
		if (player->TransportInfo.type == LH_TRANSPORT_TYPE_ASYNC)
			return player;
	}
	return NULL;
}
