#define LH_MULTIPLAYER_EXPORTS
#include "LHNetEvent.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "LHDynamicQueue.h"
#include "LHNetLog.h"
#include "LHNetUtils.h"
#include "LHPacketisableObject.h"

LHNetMessageFormatDescriptor LHNetEvent::MessageDescriptors[] = {
	{LH_NETEVENT_TYPE_LOBBY_SESSION_READY, "S"},
	{LH_NETEVENT_TYPE_INTERNAL_LOBBY_NEW_LOCAL_LOBBY_LIST, "BP"},
	{LH_NETEVENT_TYPE_SERVER_REQUEST_CHALLENGE, "US"},
	{LH_NETEVENT_TYPE_SERVER_CONNECTION_VALIDATED, "UU"},
	{LH_NETEVENT_TYPE_SERVER_CONNECTION_REFUSED, "US"},
	{LH_NETEVENT_TYPE_SERVER_GREETING, "SSSUSU"},
	{LH_NETEVENT_TYPE_SERVER_ERROR, "US"},
	{LH_NETEVENT_TYPE_SERVER_NEW_IDLE_TIME, "US"},
	{LH_NETEVENT_TYPE_CLIENT_JOIN, "WU"},
	{LH_NETEVENT_TYPE_CLIENT_CHALLENGE_RESPONSE, "U"},
	{LH_NETEVENT_TYPE_CLIENT_REQUEST_PROTOCOL, "U"},
	{LH_NETEVENT_TYPE_CLIENT_NEW_IDLE_TIME, "U"},
	{LH_NETEVENT_TYPE_CLIENT_BROADCAST_MESSAGE, "W"},
	{LH_NETEVENT_TYPE_BROADCAST_LOBBY_ADDRESS_REQUEST, "P"},
	{LH_NETEVENT_TYPE_BROADCAST_LOBBY_ADDRESS, "P"},
	{LH_NETEVENT_TYPE_BROADCAST_LOBBY_SHUTDOWN, "P"},
	{LH_NETEVENT_TYPE_LOBBY_CHANNEL_LIST_INFO, "L*"},
	{LH_NETEVENT_TYPE_LOBBY_PLAYER_LIST, "SIULB"},
	{LH_NETEVENT_TYPE_LOBBY_CHANNEL_USERS, "SL"},
	{LH_NETEVENT_TYPE_LOBBY_CHAT_ON_CHANNEL, "SIDBB"},
	{LH_NETEVENT_TYPE_LOBBY_MGJ_REQUEST, "SIS"},
	{LH_NETEVENT_TYPE_LOBBY_MGJ_REQUEST_REFUSED, "S"},
	{LH_NETEVENT_TYPE_LOBBY_MGJ_STATUS, "SIUS"},
	{LH_NETEVENT_TYPE_LOBBY_USER_FILE, "SXD"},
	{LH_NETEVENT_TYPE_LOBBY_EJECTED_FROM_CHANNEL, "S"},
	{LH_NETEVENT_TYPE_LOBBY_START_MSERVE, "SUU"},
	{LH_NETEVENT_TYPE_LOBBY_VERIFY_CODE_CHECKSUMS, "SS"},
	{LH_NETEVENT_TYPE_LOBBY_CONNECT_TO_MSERVE, "SUPSUD"},
	{LH_NETEVENT_TYPE_LOBBY_USER_FILES_TRANSFER_COMPLETE, "S"},
	{LH_NETEVENT_TYPE_LOBBY_GREETING, "SUUU"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_SEND_CODE_CHECKSUM, "US"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_REQUEST_CHANNEL_LIST, "S"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_JOIN_CHANNEL, "SBWSUS"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_LEAVE_CHANNEL, "S"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_CHAT_ON_CHANNEL, "SIDIB"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_START_GAME, "SIUD"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_MGJ_REQUEST, "SU"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_MGJ_RESPONSE, "SIBS"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_USER_FILE, "SXD"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_START_MSERVE_RESULT, "SUPSU"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_REQUEST_CHANNEL_USERS, "S"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_MGJ_COMPLETE, "S"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_ERROR, "SUS"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_BOOT_OTHER_USERS, "S"},
	{LH_NETEVENT_TYPE_LOBBY_BROADCAST_CHAT, "IWD"},
	{LH_NETEVENT_TYPE_LOBBY_CLIENT_EVENT_BROADCAST, "EP"},
	{LH_NETEVENT_TYPE_MSERVE_CHECKSUM_FAILURE, "UUUID"},
	{LH_NETEVENT_TYPE_MSERVE_CHECKSUM_SYNC, "UUI"},
	{LH_NETEVENT_TYPE_MSERVE_CHECKSUM_DATA, "ID"},
	{LH_NETEVENT_TYPE_MSERVE_GREETING, "SUUU"},
	{LH_NETEVENT_TYPE_MSERVE_PLAYER_LIST, "SWIUL"},
	{LH_NETEVENT_TYPE_MSERVE_MGJ, "I"},
	{LH_NETEVENT_TYPE_MSERVE_GAME_LOOP_STARTED, "U"},
	{LH_NETEVENT_TYPE_MSERVE_GAME_FILE, "XU"},
	{LH_NETEVENT_TYPE_MSERVE_REQUEST_LAST_SUPERPACKET_DATA, "U"},
	{LH_NETEVENT_TYPE_MSERVE_CLIENT_CHECKSUM, "UUID"},
	{LH_NETEVENT_TYPE_MSERVE_CLIENT_FULL_CHECKSUM, "UUI"},
	{LH_NETEVENT_TYPE_MSERVE_CLIENT_CHECKSUM_DATA, "D"},
	{LH_NETEVENT_TYPE_MSERVE_CLIENT_LAST_SUPER_PACKET, "U"},
	{LH_NETEVENT_TYPE_MSERVE_CLIENT_LOCAL_ADDRESS, "S"},
	{LH_NETEVENT_TYPE_MSERVE_CLIENT_DATA_PACKET, "UD"},
	{0, NULL},
};

char* LHNetEvent::UserFileDirectory;

typedef LHLinkedList<LHPacketisableObject*> LHPacketisableObjectList;
typedef LHPacketisableObject* (*LHPacketisableObjectFactory)();

inline LHPacket* LHNetCreatePacket(unsigned long length)
{
	LHPacket* packet = (LHPacket*)calloc(length + LH_PACKET_ALLOCATION_PADDING, 1);
	packet->SetDataLen(length);
	return packet;
}

inline unsigned long LHNetGetEncodedStringLength(char* string)
{
	if (string != NULL)
		return strlen(string) + 2;
	return 1;
}

inline unsigned long LHNetGetEncodedWideStringLength(wchar_t* string)
{
	if (string != NULL)
		return (wcslen(string) + 1) * sizeof(wchar_t) + 1;
	return 1;
}

inline unsigned char* LHNetEncodeUCHAR(unsigned char* buffer, unsigned char value)
{
	*buffer = value;
	return buffer + 1;
}

inline unsigned char* LHNetEncodeULONG(unsigned char* buffer, unsigned long value)
{
	memcpy(buffer, &value, sizeof(value));
	return buffer + sizeof(value);
}

inline unsigned char* LHNetEncodeDouble(unsigned char* buffer, double value)
{
	memcpy(buffer, &value, sizeof(value));
	return buffer + sizeof(value);
}

inline unsigned char* LHNetEncodeUserID(unsigned char* buffer, LH_USER_ID user_id)
{
	memcpy(buffer, &user_id, sizeof(user_id));
	return buffer + sizeof(user_id);
}

inline unsigned char* LHNetEncodeString(unsigned char* buffer, char* string)
{
	if (string != NULL)
	{
		*buffer++ = 1;
		strcpy((char*)buffer, string);
		buffer += strlen(string) + 1;
	}
	else
	{
		*buffer++ = 0;
	}
	return buffer;
}

inline unsigned char* LHNetEncodeWideString(unsigned char* buffer, wchar_t* string)
{
	if (string != NULL)
	{
		*buffer++ = 1;
		wcscpy((wchar_t*)buffer, string);
		buffer += (wcslen(string) + 1) * sizeof(wchar_t);
	}
	else
	{
		*buffer++ = 0;
	}
	return buffer;
}

inline unsigned char* LHNetEncodeData(unsigned char* buffer, unsigned long length, void* data)
{
	memcpy(buffer, &length, sizeof(length));
	buffer += sizeof(length);
	if (length != 0)
	{
		if (data == NULL)
			return NULL;
		memcpy(buffer, data, length);
		buffer += length;
	}
	return buffer;
}

inline unsigned char* LHNetEncodeShortData(unsigned char* buffer, unsigned short length, void* data)
{
	memcpy(buffer, &length, sizeof(length));
	buffer += sizeof(length);
	if (length != 0)
	{
		if (data == NULL)
			return NULL;
		memcpy(buffer, data, length);
		buffer += length;
	}
	return buffer;
}

inline unsigned char* LHNetDecodeUCHAR(unsigned char* buffer, unsigned char* value)
{
	*value = *buffer;
	return buffer + 1;
}

inline unsigned char* LHNetDecodeULONG(unsigned char* buffer, unsigned long* value)
{
	memcpy(value, buffer, sizeof(*value));
	return buffer + sizeof(*value);
}

inline unsigned char* LHNetDecodeDouble(unsigned char* buffer, double* value)
{
	memcpy(value, buffer, sizeof(*value));
	return buffer + sizeof(*value);
}

inline unsigned char* LHNetDecodeUserID(unsigned char* buffer, LH_USER_ID* user_id)
{
	memcpy(user_id, buffer, sizeof(*user_id));
	return buffer + sizeof(*user_id);
}

inline unsigned char* LHNetDecodeString(unsigned char* buffer, char** string)
{
	if (*buffer == 0)
	{
		buffer++;
		*string = NULL;
	}
	else
	{
		buffer++;
		*string = (char*)buffer;
		buffer += strlen((char*)buffer) + 1;
	}
	return buffer;
}

inline unsigned char* LHNetDecodeWideString(unsigned char* buffer, wchar_t** string)
{
	if (*buffer == 0)
	{
		buffer++;
		*string = NULL;
	}
	else if (*buffer != 1)
	{
		return NULL;
	}
	else
	{
		buffer++;
		*string = (wchar_t*)buffer;
		buffer += (wcslen((wchar_t*)buffer) + 1) * sizeof(wchar_t);
	}
	return buffer;
}

inline unsigned char* LHNetDecodeData(unsigned char* buffer, unsigned long* length, void** data)
{
	memcpy(length, buffer, sizeof(*length));
	buffer += sizeof(*length);
	if (*length != 0)
	{
		*data = buffer;
		buffer += *length;
	}
	else
	{
		*data = NULL;
	}
	return buffer;
}

inline unsigned char* LHNetDecodeShortData(unsigned char* buffer, unsigned short* length, void** data)
{
	memcpy(length, buffer, sizeof(*length));
	buffer += sizeof(*length);
	if (*length != 0)
	{
		*data = buffer;
		buffer += *length;
	}
	else
	{
		*data = NULL;
	}
	return buffer;
}

LH_RETURN LHNetEvent::SetPacketHeader(LH_NETEVENT_TYPE type, LH_USER_ID user_id)
{
	unsigned short netEventType = type;
	unsigned char* data = Packet->GetDataPtr();
	memcpy(data, &netEventType, sizeof(netEventType));
	memcpy(data + sizeof(netEventType), &user_id, sizeof(user_id));
	return LH_OK;
}

LHNetEvent::~LHNetEvent()
{
	if (Packet != NULL)
		free(Packet);
}

LHNetEvent* LHNetEvent::CreateFromPacket(LHPacket* packet)
{
	if (packet == NULL)
		return NULL;

	LHNetEvent* event = new LHNetEvent;
	event->Packet = LHNetCreatePacket(packet->GetDataLen());
	if (event->Packet == NULL)
		return NULL;

	memcpy(event->Packet->GetDataPtr(), packet->GetDataPtr(), packet->GetDataLen());
	return event;
}

LHNetEvent* LHNetEvent::CreateFromEvent(LHNetEvent* net_event)
{
	if (net_event == NULL)
		return NULL;

	LHNetEvent* event = new LHNetEvent;
	event->Packet = LHNetCreatePacket(net_event->Packet->GetDataLen());
	if (event->Packet == NULL)
		return NULL;

	memcpy(event->Packet->GetDataPtr(), net_event->Packet->GetDataPtr(), net_event->Packet->GetDataLen());
	event->SetTickCount(net_event->GetTickCount());
	return event;
}

LHNetEvent* LHNetEvent::CreateSimple(LH_NETEVENT_TYPE type, LH_USER_ID user_id, unsigned long length, void* data)
{
	LHNetEvent* event = new LHNetEvent;
	event->Packet = LHNetCreatePacket(length + LH_NETEVENT_HEADER_SIZE);
	if (event->Packet == NULL)
	{
		delete event;
		return NULL;
	}

	if (length != 0 && data != NULL)
		memcpy(event->Packet->GetDataPtr() + LH_NETEVENT_HEADER_SIZE, data, length);
	event->SetPacketHeader(type, user_id);
	return event;
}

LHNetEvent* __cdecl LHNetEvent::VCreate(LH_NETEVENT_TYPE type, LH_USER_ID user_id, ...)
{
	char* format = LHNetGetFormatDescriptor(type, MessageDescriptors);
	if (format == NULL)
		return NULL;

	va_list args;
	va_start(args, user_id);
	return RawCreate(user_id, type, format, args);
}

LHNetEvent* __cdecl LHNetEvent::VCreate(long type, LHNetMessageFormatDescriptor* descriptors, ...)
{
	char* format = LHNetGetFormatDescriptor(type, descriptors);
	if (format == NULL)
		return NULL;

	va_list args;
	va_start(args, descriptors);
	return RawCreate(LH_EVERYONE, (LH_NETEVENT_TYPE)type, format, args);
}

LH_RETURN __cdecl LHNetEvent::VDecode(LH_NETEVENT_TYPE type, ...)
{
	if (GetType() != type)
		return LH_ERROR;

	char* format = LHNetGetFormatDescriptor(type, MessageDescriptors);
	if (format == NULL)
		return LH_ERROR;

	va_list args;
	va_start(args, type);
	return RawDecode(format, args);
}

LH_RETURN __cdecl LHNetEvent::VDecode(long type, LHNetMessageFormatDescriptor* descriptors, ...)
{
	char* format = LHNetGetFormatDescriptor(type, descriptors);
	if (format == NULL)
		return LH_ERROR;

	va_list args;
	va_start(args, descriptors);
	return RawDecode(format, args);
}

LHNetEvent* LHNetEvent::RawCreate(LH_USER_ID user_id, LH_NETEVENT_TYPE type, char* format, va_list args)
{
	LH_USER_ID     user;
	LHNetEvent*    event = new LHNetEvent;
	va_list        start = args;
	unsigned long  length = 0;
	unsigned short i;

	for (i = 0; format[i] != '\0'; i++)
	{
		switch (format[i])
		{
		case 'I':
			user = va_arg(args, LH_USER_ID);
			length += sizeof(LH_USER_ID);
			break;
		case 'U':
			va_arg(args, unsigned long);
			length += sizeof(unsigned long);
			break;
		case 'S':
			length += LHNetGetEncodedStringLength(va_arg(args, char*));
			break;
		case 'W':
			length += LHNetGetEncodedWideStringLength(va_arg(args, wchar_t*));
			break;
		case 'F':
			va_arg(args, double);
			length += sizeof(double);
			break;
		case 'D': {
			unsigned long dataLength = va_arg(args, unsigned long);
			va_arg(args, void*);
			length += dataLength + sizeof(unsigned long);
			break;
		}
		case 'E': {
			LHNetEvent* netEvent = va_arg(args, LHNetEvent*);
			length += LHNetGetNetEventLength(netEvent);
			break;
		}
		case 'P': {
			LHPacketisableObject* object = va_arg(args, LHPacketisableObject*);
			if (format[i + 1] == '*')
			{
				i++;
				unsigned long options = va_arg(args, unsigned long);
				void*         context = va_arg(args, void*);
				length += object->NULLGetEncodedLength(options, context);
			}
			else
			{
				length += object->NULLGetEncodedLength(0, NULL);
			}
			break;
		}
		case 'L': {
			LHPacketisableObjectList* list = va_arg(args, LHPacketisableObjectList*);
			if (format[i + 1] == '*')
			{
				i++;
				unsigned long options = va_arg(args, unsigned long);
				void*         context = va_arg(args, void*);
				length += LHPacketisableObject::GetEncodedListLength(list, options, context);
			}
			else
			{
				length += LHPacketisableObject::GetEncodedListLength(list, 0, NULL);
			}
			break;
		}
		case 'Z': {
			LHLinkedList<char*>* strings = va_arg(args, LHLinkedList<char*>*);
			length += LHNetGetEncodedStringListLength(strings);
			break;
		}
		case 'B':
			va_arg(args, unsigned char);
			length++;
			break;
		case 'X': {
			char* fileName = va_arg(args, char*);
			user = va_arg(args, LH_USER_ID);
			length += LHNetGetEncodedFileLength(fileName);
			break;
		}
		default:
			return NULL;
		}
	}

	event->Packet = LHNetCreatePacket(length + LH_NETEVENT_HEADER_SIZE);
	if (event->Packet == NULL)
	{
		delete event;
		return NULL;
	}

	event->SetPacketHeader(LH_NETEVENT_TYPE_NONE, LH_ALL_USERS_ID);
	unsigned char* buffer = event->Packet->GetDataPtr() + LH_NETEVENT_HEADER_SIZE;

	args = start;
	for (i = 0; format[i] != '\0'; i++)
	{
		switch (format[i])
		{
		case 'I':
			user = va_arg(args, LH_USER_ID);
			buffer = LHNetEncodeUserID(buffer, user);
			break;
		case 'U':
			buffer = LHNetEncodeULONG(buffer, va_arg(args, unsigned long));
			break;
		case 'F':
			buffer = LHNetEncodeDouble(buffer, va_arg(args, double));
			break;
		case 'S':
			buffer = LHNetEncodeString(buffer, va_arg(args, char*));
			break;
		case 'W':
			buffer = LHNetEncodeWideString(buffer, va_arg(args, wchar_t*));
			break;
		case 'D': {
			unsigned long dataLength = va_arg(args, unsigned long);
			void*         data = va_arg(args, void*);
			buffer = LHNetEncodeData(buffer, dataLength, data);
			break;
		}
		case 'E': {
			LHNetEvent* netEvent = va_arg(args, LHNetEvent*);
			buffer = LHNetEncodeNetEvent(buffer, netEvent);
			break;
		}
		case 'P': {
			LHPacketisableObject* object = va_arg(args, LHPacketisableObject*);
			if (format[i + 1] == '*')
			{
				i++;
				unsigned long options = va_arg(args, unsigned long);
				void*         context = va_arg(args, void*);
				buffer = object->NULLEncodeToBuffer(buffer, options, context);
			}
			else
			{
				buffer = object->NULLEncodeToBuffer(buffer, 0, NULL);
			}
			break;
		}
		case 'L': {
			LHPacketisableObjectList* list = va_arg(args, LHPacketisableObjectList*);
			if (format[i + 1] == '*')
			{
				i++;
				unsigned long options = va_arg(args, unsigned long);
				void*         context = va_arg(args, void*);
				buffer = LHPacketisableObject::EncodeListToBuffer(buffer, list, options, context);
			}
			else
			{
				buffer = LHPacketisableObject::EncodeListToBuffer(buffer, list, 0, NULL);
			}
			break;
		}
		case 'Z': {
			LHLinkedList<char*>* strings = va_arg(args, LHLinkedList<char*>*);
			buffer = LHNetEncodeStringList(buffer, strings);
			break;
		}
		case 'B':
			buffer = LHNetEncodeUCHAR(buffer, va_arg(args, unsigned char));
			break;
		case 'X': {
			char* fileName = va_arg(args, char*);
			user = va_arg(args, LH_USER_ID);
			buffer = LHNetEncodeFile(buffer, user, fileName);
			break;
		}
		default:
			return NULL;
		}
	}

	event->SetPacketHeader(type, user_id);
	return event;
}

LH_RETURN LHNetEvent::RawDecode(char* format, va_list args)
{
	unsigned char* buffer = Packet->GetDataPtr() + LH_NETEVENT_HEADER_SIZE;
	unsigned short i;

	for (i = 0; format[i] != '\0'; i++)
	{
		switch (format[i])
		{
		case '*':
			break;
		case 'I':
			buffer = LHNetDecodeUserID(buffer, va_arg(args, LH_USER_ID*));
			break;
		case 'U':
			buffer = LHNetDecodeULONG(buffer, va_arg(args, unsigned long*));
			break;
		case 'F':
			buffer = LHNetDecodeDouble(buffer, va_arg(args, double*));
			break;
		case 'S':
			buffer = LHNetDecodeString(buffer, va_arg(args, char**));
			break;
		case 'W':
			buffer = LHNetDecodeWideString(buffer, va_arg(args, wchar_t**));
			if (buffer == NULL)
				return LH_ERROR;
			break;
		case 'D': {
			unsigned long* dataLength = va_arg(args, unsigned long*);
			void**         data = va_arg(args, void**);
			buffer = LHNetDecodeData(buffer, dataLength, data);
			break;
		}
		case 'E': {
			LHNetEvent** netEvent = va_arg(args, LHNetEvent**);
			buffer = LHNetDecodeNetEvent(buffer, netEvent);
			break;
		}
		case 'L': {
			LHPacketisableObjectFactory create = va_arg(args, LHPacketisableObjectFactory);
			LHPacketisableObjectList*   list = va_arg(args, LHPacketisableObjectList*);
			buffer = LHPacketisableObject::DecodeListFromBuffer(create, buffer, list);
			break;
		}
		case 'P':
			buffer = va_arg(args, LHPacketisableObject*)->NULLDecodeFromBuffer(buffer);
			break;
		case 'Z': {
			LHLinkedList<char*>* strings = va_arg(args, LHLinkedList<char*>*);
			buffer = LHNetDecodeStringList(buffer, strings);
			break;
		}
		case 'B':
			buffer = LHNetDecodeUCHAR(buffer, va_arg(args, unsigned char*));
			break;
		case 'X': {
			char**      fileName = va_arg(args, char**);
			LH_USER_ID* user = va_arg(args, LH_USER_ID*);
			buffer = LHNetDecodeFile(buffer, fileName, user);
			break;
		}
		default:
			return LH_ERROR;
		}
	}

	if (buffer - (Packet->GetDataPtr() + LH_NETEVENT_HEADER_SIZE) == Packet->GetDataLen() - LH_NETEVENT_HEADER_SIZE)
		return LH_OK;
	return LH_ERROR;
}

LHNetEvent* LHNetEvent::CreateMServeSuperPacket(LH_USER_ID user_id, long game_turn, LHDynamicQueue<LHNetEvent*>* queue,
                                                bool32_t remove_events)
{
	unsigned long                    length = 0;
	LHNetEvent*                      event = new LHNetEvent;
	LHDynamicQueueNode<LHNetEvent*>* node;

	for (node = queue->GetHead(); node != NULL; node = node->Next)
		length += LH_SUPER_PACKET_EVENT_HEADER_SIZE + node->Payload->GetDataLen();

	event->Packet = LHNetCreatePacket(length + LH_NETEVENT_HEADER_SIZE + LH_SUPER_PACKET_HEADER_SIZE);
	if (event->Packet == NULL)
	{
		delete event;
		return NULL;
	}

	unsigned char* buffer = event->Packet->GetDataPtr() + LH_NETEVENT_HEADER_SIZE;
	buffer = LHNetEncodeUCHAR(buffer, game_turn);
	buffer = LHNetEncodeUCHAR(buffer, queue->GetCount());

	if (remove_events)
	{
		while (queue->GetCount() != 0)
		{
			LHNetEvent* playerEvent = queue->RemoveFromFront();
			if (playerEvent->GetType() != LH_NETEVENT_TYPE_MSERVE_CLIENT_GAME_PACKET)
				return NULL;
			buffer = LHNetEncodeUCHAR(buffer, playerEvent->GetUserID());
			buffer = LHNetEncodeShortData(buffer, playerEvent->GetDataLen(), playerEvent->GetDataPtr());
			delete playerEvent;
		}
	}
	else
	{
		for (node = queue->GetHead(); node != NULL; node = node->Next)
		{
			LHNetEvent* playerEvent = node->Payload;
			if (playerEvent->GetType() != LH_NETEVENT_TYPE_MSERVE_CLIENT_GAME_PACKET)
				return NULL;
			buffer = LHNetEncodeUCHAR(buffer, playerEvent->GetUserID());
			buffer = LHNetEncodeShortData(buffer, playerEvent->GetDataLen(), playerEvent->GetDataPtr());
		}
	}

	event->SetPacketHeader(LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET, user_id);
	return event;
}

LHNetEvent* LHNetEvent::CreateEmptyMServeSuperPacket(LH_USER_ID user_id, long game_turn)
{
	LHNetEvent* event = new LHNetEvent;
	event->Packet = LHNetCreatePacket(LH_EMPTY_SUPER_PACKET_LENGTH);
	if (event->GetPacket() == NULL)
	{
		delete event;
		return NULL;
	}

	unsigned char* buffer = event->GetPacket()->GetDataPtr() + LH_NETEVENT_HEADER_SIZE;
	buffer[0] = (unsigned char)game_turn;
	buffer[1] = 0;
	event->SetPacketHeader(LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET, user_id);
	return event;
}

LH_RETURN LHNetEvent::DecodeMServeSuperPacket(LHDynamicQueue<LHNetEvent*>* queue, long* game_turn)
{
	LH_USER_ID     user_id;
	LHNetEvent*    playerEvent;
	unsigned char  value;
	unsigned short dataLength;
	void*          data;
	unsigned short i;

	if (GetType() != LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET)
		return LH_ERROR;

	if (queue->GetCount() != 0)
		queue->DeleteAll();

	unsigned char* buffer = Packet->GetDataPtr() + LH_NETEVENT_HEADER_SIZE;
	buffer = LHNetDecodeUCHAR(buffer, &value);
	*game_turn = value;
	buffer = LHNetDecodeUCHAR(buffer, &value);
	unsigned long count = value;

	for (i = 0; i < count; i++)
	{
		buffer = LHNetDecodeUCHAR(buffer, &value);
		user_id = LH_USER_ID(0);
		user_id.Number = value;
		buffer = LHNetDecodeShortData(buffer, &dataLength, &data);
		playerEvent = CreateSimple(LH_NETEVENT_TYPE_MSERVE_CLIENT_GAME_PACKET, user_id, dataLength, data);
		queue->Add(playerEvent);
	}

	if (buffer - (Packet->GetDataPtr() + LH_NETEVENT_HEADER_SIZE) == Packet->GetDataLen() - LH_NETEVENT_HEADER_SIZE)
		return LH_OK;
	return LH_ERROR;
}

long LHNetEvent::GetNetGameTurn()
{
	if (GetType() != LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET)
		return LH_ERROR;
	return Packet->GetDataPtr()[LH_NETEVENT_HEADER_SIZE];
}

unsigned long LHNetEvent::GetNumberOfPlayerEvents()
{
	if (GetType() != LH_NETEVENT_TYPE_MSERVE_SUPER_PACKET)
		return LH_ERROR;
	return Packet->GetDataPtr()[LH_NETEVENT_HEADER_SIZE + 1];
}

void LHNetEvent::SetUDPinfo(LHTransportInfo* transport_info)
{
	if (transport_info != NULL)
		UDPInfo.Set(transport_info);
}

LH_RETURN LHNetEvent::DecodeDataPacket(LHNetEvent* net_event, unsigned long* data_type, void** data, int* data_length)
{
	bool32_t isDataPacket = net_event != NULL && net_event->GetType() == LH_NETEVENT_TYPE_MSERVE_CLIENT_DATA_PACKET;
	if (!isDataPacket)
		return LH_ERROR;
	return net_event->VDecode(LH_NETEVENT_TYPE_MSERVE_CLIENT_DATA_PACKET, data_type, data_length, data);
}
