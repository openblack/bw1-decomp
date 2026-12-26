#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For NumDaysInYear, SecondsInDay, SecondsPerYear */
#include "LHNetBase.h"

#include <ctype.h>  /* For isprint */
#include <stdio.h>  /* For sprintf */
#include <string.h> /* For memcpy, memset, strcpy, strlen, strncmp, strncpy */
#include <wchar.h>  /* For wcscpy, wcslen */
#include <windows.h>

#include <chlasm/HelpTextEnums.h>                          /* For HELP_TEXT_* */
#include <GameSpy/src/GameSpy/Peer/peer.h>                 /* For peerShutdown */
#include <Lionhead/LH3DLib/development/LH3DText.h>         /* For CHAR2WCHAR */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHTimer.inl>               /* For LHTimer */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                   /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHConnection.h>    /* For LHConnection::IsDisconnected */
#include <Lionhead/LHMultiplayer/ver4.0/LHLobby.h>         /* For LHLobby */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetEvent.h>      /* For LHNetEvent */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUser.h>       /* For LHNetUser */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h>      /* For LHCheckForInternetConnection */
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>        /* For LHPlayer */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>       /* For LHSession */
#include <Lionhead/LHMultiplayer/ver4.0/LHTransport.h>     /* For LHTransport */
#include <Lionhead/LHMultiplayer/ver4.0/LHTransportInfo.h> /* For LHTransportInfo */

#include "alexmfc.h"       /* For SetupBox */
#include "ChannelBox.h"    /* For ChannelBox */
#include "DialogBoxBase.h" /* For DialogBoxBase::RestoreSetupBox */
#include "FrontEnd.h"      /* For WCHAR2CHAR */
#include "Game.h"          /* For GGame::g_game */
#include "GatheringBox.h"  /* For GatheringBox::SendIAmHereToFriends */
#include "HelpText.h"      /* For HelpTextDataBase */
#include "MPFEData.h"      /* For MPFEData::Data */
#include "Player.h"        /* For GPlayer */
#include "PlayerProfile.h" /* For PlayerProfile::Profile */
#include "PlayerSymbol.h"  /* For PlayerSymbol::RebuildLocalTattoo */
#include "WinCondition.h"  /* For WinCondition */

#undef MessageBox

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 200 ? 1 : 66))
#elif defined(VERSION_BW1W110) || defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 200 ? 1 : 53))
#endif

// BW1W120 005ea6b0 BW1M119 0137eab0
void __stdcall messagebox_generic_callback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 005ea6d0 BW1M119 0137ea10
void LHMessageBox(wchar_t* text, MSGBOXSTYLE style, void* callback);
// BW1W120 005eb860 BW1M119 0137d5d0
void __stdcall OKCLCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 005ebac0 BW1M119 0137d150
void StripOutUnprintable(char* text);

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
// BW1W120 inlined BW1M119 null
static inline GAME_LOBBY GetGameLobby(GGame* game)
{
	return game->Lobby;
}

// BW1W120 inlined BW1M119 null
static inline WinCondition& GetPlayerCondition(GPlayer* player, int type)
{
	return player->Conditions.find(type)->second;
}
#endif

static char* LHLogLibraryName = "MultiplayerLib";

static char* CreatureMindDirectory = LH_NET_BASE_CREATURE_MIND_PATH;

SetupBox* LHNetBase::MessageBox = NEW(16) SetupBox(0, 0);

void __stdcall messagebox_generic_callback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_CLICK)
	{
		DialogBoxBase::RestoreSetupBox();
		SetupBox::WantKey = false;
	}
}

void LHMessageBox(wchar_t* text, MSGBOXSTYLE style, void* callback)
{
	if (callback == NULL)
	{
		callback = messagebox_generic_callback;
	}
	LHNetBase::MessageBox->Callback =
		(void(__stdcall*)(int message, SetupBox* box, SetupControl* control, int data1, int data2))callback;
	SetupBox::SetCurrentActiveBox(LHNetBase::MessageBox);
	LHNetBase::MessageBox->MessageBoxA(text, style, 0);
}

LHNetBase LHNetBase::Instance;

void RunWebPage(const char* url)
{
	ShellExecuteA(LHSys.screen.MsWindowHandle, "open", url, NULL, NULL, SW_SHOWNORMAL);
}

void LHNetBase::ClearAllData()
{
	Session = NULL;
	Channel = NULL;
	CurrentLobby = NULL;
	User = NULL;
	memset(UserName, 0, sizeof(UserName));
	field_0x34 = field_0x38 = field_0xc = 0;
	Lobby = NULL;
	Peer = NULL;
	InternetLobby = NULL;
	RemoteLobby = NULL;
}

LHNetBase::LHNetBase()
{
	ClearAllData();
	DWORD size = sizeof(UserName);
	GetUserNameA(UserName, &size);
	User = NEW(88) LHNetUser;
	Lobby = NEW(89) LHLobby;
	InternetLobby = NEW(90) LHLobby;
	RemoteLobby = NEW(91) LHLobby;
	Transport = LHTransport::Create(LH_TRANSPORT_TYPE_UDP);
	LHTransportInfo info(LH_TRANSPORT_DEFAULT_PORT);
	Transport->Open(NULL, NULL, &info);
	LHNetEvent::UserFileDirectory = CreatureMindDirectory;
}

LHNetBase::~LHNetBase()
{
	delete User;
	delete Lobby;
	delete InternetLobby;
	delete RemoteLobby;
	LHTransport::Destroy(Transport);
}

void LHNetBase::Shutdown()
{
	if (Session)
	{
		Session->MigrateHost();
	}
	if (Session)
	{
		Session->Close();
	}
	if (Session && Session->Fake)
	{
		delete Session;
	}
	Session = NULL;
	LHLobby::ShutdownInternalLobbyServer();
	if (CurrentLobby)
	{
		CurrentLobby->Close();
	}
	delete Lobby;
	delete RemoteLobby;
	delete InternetLobby;
	User->Logout();
	delete User;
	User = NEW(119) LHNetUser;
	Channel = NULL;
	CurrentLobby = NULL;
	Lobby = NEW(122) LHLobby;
	InternetLobby = NEW(123) LHLobby;
	RemoteLobby = NEW(124) LHLobby;
	GGame::g_game->network.Close();
	if (Peer)
	{
		peerShutdown(Peer);
	}
	Peer = NULL;
	LHLobby::GameRunning = false;
}

void LHNetBase::SendSpecial(wchar_t* text)
{
	char* message = WCHAR2CHAR(text);
	if (message[0] == '!' && message[1] == 'S' && message[2] == 'G' && message[3] == 'R' && message[4] == 'B')
	{
		Chat(0, text, NULL);
	}
}

wchar_t* LHNetBase::AdjustMessage(wchar_t* text)
{
	if (text == NULL)
	{
		return text;
	}
	if (*text == '!')
	{
		text++;
	}
	if (*text == 'S')
	{
		text++;
	}
	if (*text == 'G')
	{
		text++;
	}
	if (*text == 'R')
	{
		text++;
	}
	if (*text == 'B')
	{
		text++;
	}
	if (*text == 'O')
	{
		text++;
	}
	if (*text == 'N')
	{
		text++;
		for (int i = 0; *text != '#' && i < 19 && *text != '\0'; i++)
		{
			text++;
		}
	}
	if (*text == '#')
	{
		text++;
	}
	return text;
}

void LHNetBase::Chat(LH_USER_ID user_id, wchar_t* text, LHTransportInfo* transport_info)
{
	if (Transport == NULL || !Transport->IsConnected())
	{
		return;
	}

	char message[300];
	memset(message, 0, sizeof(message));
	strncpy(message, WCHAR2CHAR(text), sizeof(message) - 1);
	char name[20];
	memset(name, 0, sizeof(name));
	wchar_t wideName[20];
	memset(wideName, 0, sizeof(wideName));
	bool     online = false;
	bool     broadcast = false;
	wchar_t* sender = User->Name;

	char* special = NULL;
	if (message[0] == '!' && message[1] == 'S' && message[2] == 'G' && message[3] == 'R')
	{
		special = message + 4;
	}
	if (special && *special == 'B')
	{
		broadcast = true;
		special++;
	}
	if (special && *special == 'O')
	{
		online = true;
		special++;
	}
	if (special && *special == 'N')
	{
		special++;
		int i;
		for (i = 0; special[i] != '#' && i < (int)sizeof(name) - 1; i++)
		{
			name[i] = special[i];
		}
		special += i + 1;
		wcscpy(wideName, CHAR2WCHAR(name));
		sender = wideName;
	}
	if (special)
	{
		text += special - message;
	}
	if (special && online)
	{
		if (transport_info)
		{
			SendToOtherList(text, &LHTransportInfo(transport_info->GetIP(), LH_TRANSPORT_DEFAULT_PORT));
		}
		else
		{
			SendToOtherList(text, &LHTransportInfo(LH_TRANSPORT_DEFAULT_PORT));
		}
		return;
	}

	LHNetEvent* event = LHNetEvent::VCreate(LH_NETEVENT_TYPE_LOBBY_BROADCAST_CHAT, User->GetID(), user_id, sender,
	                                        wcslen(text) * sizeof(wchar_t) + sizeof(wchar_t), text);
	if (broadcast)
	{
		UDPSend(event);
	}
	else if (transport_info)
	{
		event->SetUDPinfo(&LHTransportInfo(transport_info->GetIP(), LH_TRANSPORT_DEFAULT_PORT));
		UDPSend(event);
	}
}

void LHNetBase::SendToOtherList(wchar_t* text, LHTransportInfo* transport_info)
{
	static wchar_t buffer[15][15];
	int            word = 0;
	int            letter = 0;
	memset(buffer, 0, sizeof(buffer));
	wchar_t* character = text;
	while (word < (int)ARRAY_SIZE(buffer))
	{
		buffer[word][letter++] = *character;
		if (letter == ARRAY_SIZE(buffer[word]) - 1 || *character == ' ' || *character == '\0')
		{
			letter = 0;
			word++;
		}
		if (*character == '\0')
		{
			break;
		}
		character++;
	}
	for (int i = word - 1; i >= 0; i--)
	{
		LHNetEvent* event = LHNetEvent::VCreate(LH_NETEVENT_TYPE_CLIENT_BROADCAST_MESSAGE,
		                                        LH_NET_BASE_OTHER_LIST_USER_ID + i, buffer[i]);
		event->SetUDPinfo(transport_info);
		UDPSend(event);
	}
}

void LHNetBase::RequestOnlineStatus(unsigned long count, unsigned long* user_ids, LHTransportInfo* transport_info)
{
	if (Transport && Transport->IsConnected())
	{
		LHNetEvent*     event = LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_LOBBY_BROADCAST_REQUEST_ONLINE_STATUS,
		                                                 User->GetID(), count * sizeof(unsigned long), user_ids);
		LHTransportInfo info(transport_info->GetIP(), LH_TRANSPORT_DEFAULT_PORT);
		event->SetUDPinfo(&info);
		UDPSend(event);
	}
}

void LHNetBase::Ping(LHTransportInfo* transport_info)
{
	if (Transport && Transport->IsConnected())
	{
		LHNetEvent* event = LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_LOBBY_BROADCAST_PING, User->GetID(), 0, NULL);
		if (transport_info->type == LH_TRANSPORT_TYPE_TCP)
		{
			LHTransportInfo info(transport_info->GetIP(), LH_TRANSPORT_DEFAULT_PORT);
			event->SetUDPinfo(&info);
		}
#ifndef VERSION_BW1W100
		LHTransportInfo pingServer(event->GetUDPinfo());
#endif
		UDPSend(event);

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		if (GGame::g_game && GGame::g_game->IsMultiplayerGame() && Session->MessageServerRunningHere() &&
		    GetGameLobby(GGame::g_game) == GAME_LOBBY_INTERNET)
		{
			char* status = NEW(275) char[LH_MAX_TEAMS * LH_MAX_TEAM_MEMBERS * sizeof(unsigned long) +
			                             2 * sizeof(uint32_t) + WC_LAST * (1 + LH_MAX_TEAMS) * sizeof(uint32_t)];
			memcpy(status, Session->GamePlayerInfo, LH_MAX_TEAMS * LH_MAX_TEAM_MEMBERS * sizeof(unsigned long));
			uint32_t* data = (uint32_t*)status + LH_MAX_TEAMS * LH_MAX_TEAM_MEMBERS;
			if (GGame::g_game->GameOver)
			{
				*data = LH_NET_BASE_GAME_STATUS_GAME_OVER;
			}
			*data = GGame::g_game->GetGameTurn() == 1;
			data++;
			uint32_t* conditions = data;
			data++;
			for (int i = 0; i < WC_LAST; i++)
			{
				if (MPFEData::Data.ActiveDialog->ConditionEnabled[i])
				{
					*conditions |= 1 << i;
					int target = MPFEData::Data.Conditions[i].Target;
					*data = target;
					data++;
					for (int j = 0; j < LH_MAX_TEAMS; j++)
					{
						int  current = GetPlayerCondition(GGame::g_game->GetPlayer(j), i).Current;
						bool completed = GetPlayerCondition(GGame::g_game->GetPlayer(j), i).Completed;
						if (completed)
						{
							*data = target;
						}
						else
						{
							*data = current;
						}
						data++;
					}
				}
			}
			unsigned long length = (char*)data - status;
			LHNetEvent*   statusEvent =
				LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_GAME_STATUS, User->GetID(), length, status);
			statusEvent->SetUDPinfo(&pingServer);
			UDPSend(statusEvent);
			delete status;
		}
#elif !defined(VERSION_BW1W100)
		if (GGame::g_game && GGame::g_game->IsMultiplayerGame() && Session->IsHost())
		{
			LHNetEvent* statusEvent =
				LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_MSERVE_GAME_STATUS, User->GetID(),
			                             sizeof(Session->GamePlayerInfo), Session->GamePlayerInfo);
			statusEvent->SetUDPinfo(&pingServer);
			UDPSend(statusEvent);
		}
#endif
	}
}

void LHNetBase::BroadcastIAmHere()
{
	if (Transport && Transport->IsConnected())
	{
		UDPSend(LHNetEvent::VCreate(LH_NETEVENT_TYPE_CLIENT_BROADCAST_MESSAGE, User->GetID(), User->Name));
		GatheringBox::SendIAmHereToFriends();
	}
}

void LHNetBase::SendIAmHere(LHTransportInfo* transport_info)
{
	if (Transport && Transport->IsConnected())
	{
		LHNetEvent* event =
			LHNetEvent::VCreate(LH_NETEVENT_TYPE_CLIENT_BROADCAST_MESSAGE, User->GetID().Number, User->Name);
		event->SetUDPinfo(transport_info);
		UDPSend(event);
	}
}

void LHNetBase::UDPSend(LHNetEvent* event)
{
	if (Transport && Transport->IsConnected())
	{
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		if (GGame::g_game->IsMultiplayerGame() && GetGameLobby(GGame::g_game) == GAME_LOBBY_INTERNET)
		{
			GGame::InternetAvailable = true;
		}
#endif
		static LHTimer timer;
		if (!timer.Running())
		{
			timer.Restart(0);
		}
		if ((unsigned int)timer.MSeconds() > LH_NET_BASE_INTERNET_CHECK_INTERVAL)
		{
			timer.Restart(0);
			try
			{
				GGame::InternetAvailable = LHCheckForInternetConnection(CheckInternetConnectionOptions);
			}
			catch (...)
			{
				GGame::InternetAvailable = false;
			}
		}
		if (!GGame::InternetAvailable)
		{
			LHTransportInfo info(_LH_TRANSPORT_TYPE_COUNT);
			event->SetUDPinfo(&info);
			Transport->Write(event);
		}
		else
		{
			Transport->Write(event);
		}
	}
}

#ifndef VERSION_BW1W100
bool32_t LHNetBase::CheckForSuperPacket()
{
	if (Session && Session->IsOpen() && !Session->IsDisconnected())
	{
		return Session->CheckForEvent(LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET) != 0;
	}
	return false;
}
#endif

void __stdcall OKCLCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT && data1 == SETUP_MESSAGE_BOX_ID_OK)
	{
		SetupBox::WantKey = false;
		DialogBoxBase::RestoreSetupBox();
		GGame::g_game->QuitGameAndGoIntoNetworkLobby();
	}
}

LHNetEvent* LHNetBase::Read(unsigned long timeout)
{
	if (Session == NULL)
	{
		return NULL;
	}
	if (Session->GetPacketSource() == LH_PACKET_SOURCE_PLAYBACK &&
	    Session->GetMPPacketSave()->Info.NumberOfSuperPackets == 0)
	{
		LHMessageBox(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_54),
		             MSGBOXSTYLE_SINGLE_BUTTON, NULL);
		Session->GetMPPacketSave()->Info.NumberOfSuperPackets--;
	}
	LHNetEvent* event = Session->Read(timeout, LH_NETEVENT_TYPE_NONE);
	if (event)
	{
		return event;
	}
	if (!Session->IsOpen() || Session->IsDisconnected())
	{
		GGame::RequestorBox->Callback = OKCLCallback;
		SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
		GGame::RequestorBox->MessageBoxA(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_CONNECTION_LOST),
		                                 MSGBOXSTYLE_SINGLE_BUTTON, 0);
	}
	return NULL;
}

void LHNetBase::UpdateUserData()
{
	char          fileName[49];
	unsigned long length = sizeof(fileName) - 1;
	LHNetGetCurrentProfileString((char*)LH_NET_PROFILE_FILE_NAME, fileName, &length);
	strcpy(LHLobby::UserFile, fileName);
	if (LHLobby::UserData)
	{
		delete LHLobby::UserData;
	}
	PlayerSymbol::RebuildLocalTattoo(&PlayerProfile::Profile, NULL, GGame::g_game->MyPlayer()->GetPlayerNumber(), true,
	                                 NULL);
	PlayerProfile* data = PlayerProfile::Profile.CreateUserData();
	LHLobby::UserData = data;
	LHLobby::UserDataLen = sizeof(PlayerProfile) + data->GetPlayerSymbolSize();
}

void LHNetBase::ListenForChats()
{
	LHLobby::ShutdownInternalLobbyServer();
	if (CurrentLobby)
	{
		CurrentLobby->Close();
	}
}

void StripOutUnprintable(char* text)
{
	char* in = text;
	char* out = text;
	while (*in)
	{
		if (isprint(*in))
		{
			*out++ = *in;
		}
		in++;
	}
	*out = '\0';
}

void LHNetBase::StartAGame(LH_PACKET_SOURCE source)
{
	char password[256];
	strcpy(password, WCHAR2CHAR(PlayerProfile::Profile.LoginPassword));
	char name[256];
	strcpy(name, WCHAR2CHAR(PlayerProfile::Profile.LoginName));
	StripOutUnprintable(name);
	if (strlen(name) == 0)
	{
		strcpy(name, WCHAR2CHAR(PlayerProfile::Profile.CurrentProfile));
		StripOutUnprintable(name);
		if (strlen(name) == 0)
		{
			sprintf(name, "_%04d", GetTickCount() % 10000);
		}
	}
	User->Login(name, password);
	char          fileName[49];
	unsigned long length = sizeof(fileName) - 1;
	LHNetGetCurrentProfileString((char*)LH_NET_PROFILE_FILE_NAME, fileName, &length);
	UpdateUserData();
	State = LH_NET_STATE_STANDALONE;
	ListenForChats();
	Session = NEW(545) LHSession;
	Session->FakeOpen(User);
	Session->SetUserData(Session->GetNextPlayer(NULL)->GetUserID(), LHLobby::UserFile, LHLobby::UserDataLen,
	                     LHLobby::UserData);
}

int LHNetBase::WaitUntilGameLoopStarted()
{
	while (Session)
	{
		LHNetEvent* event = Session->Read(INFINITE, LH_NETEVENT_TYPE_NONE);
		if (event == NULL || Session->IsDisconnected())
		{
			break;
		}
		if (event->GetType() == LH_NETEVENT_TYPE_MSERVE_GAME_LOOP_STARTED)
		{
			Session->GetPacketSource();
		}
		if (event->GetType() == LH_NETEVENT_TYPE_MSERVE_GAME_LOOP_STARTED)
		{
			return 0;
		}
	}
	return -1;
}
