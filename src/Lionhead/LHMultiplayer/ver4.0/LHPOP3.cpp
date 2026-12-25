#define LH_MULTIPLAYER_EXPORTS
#include "LHPOP3.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <Lionhead/LHLib/ver5.0/LHLinkedListIterator.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include "LHNetUser.h"
#include "LHSocketTCP.h"
#include "LHTransportInfo.h"

struct LHPOP3Month
{
	char    Name[5];
	uint8_t Number;
};

// BW1W120 10062920 BW1M119 011d2d80 (LHCombined Release)
LHPOP3Month MonthAbbr[] = {
	{"Jan", 1}, {"Feb", 2}, {"Mar", 3}, {"Apr", 4},  {"May", 5},  {"Jun", 6},
	{"Jul", 7}, {"Aug", 8}, {"Sep", 9}, {"Oct", 10}, {"Nov", 11}, {"Dec", 12},
};

static time_t LastReceiveTime;

LH_RETURN lookforfirstchars(char* text, char* prefix)
{
	uint32_t i;
	uint32_t length;

	if (text == NULL)
		return LH_ERROR;

	length = strlen(prefix);
	for (i = 0; i < length; i++)
	{
		if (text[i] == '\0')
			break;
		if (tolower(text[i]) != tolower(prefix[i]))
			return LH_FAIL;
	}
	return LH_OK;
}

LH_RETURN qdec(char* text, char* output, long* length)
{
	char hex[3];
	int  value = 0;

	output += *length;

	while (*text != '\0')
	{
		if (*text == '?')
			break;
		if (*text == '_')
		{
			*output = ' ';
		}
		else if (*text == '=')
		{
			hex[0] = *++text;
			hex[1] = *++text;
			hex[2] = '\0';
			sscanf(hex, "%x", &value);
			*output = value;
		}
		else
		{
			*output = *text;
		}
		text++;
		output++;
		(*length)++;
	}
	return LH_OK;
}

LH_RETURN base64dec(char* text, char* output, long* length)
{
	int     count = 0;
	bool    done = false;
	long    position = *length;
	uint8_t in[4];
	uint8_t out[3];
	char    c;
	bool    skip;

	memset(in, 0, sizeof(in));
	while (*text != '\0' && *text != '?')
	{
		c = *text;
		skip = false;
		if (done == true)
			break;
		if (c >= '0' && c <= '9')
		{
			c = c - '0' + 52;
		}
		else if (c >= 'A' && c <= 'Z')
		{
			c = c - 'A';
		}
		else if (c >= 'a' && c <= 'z')
		{
			c = c - 'a' + 26;
		}
		else if (c == '=')
		{
			if (done == true)
				break;
			count--;
			done = true;
			if (count < 0)
				count = ARRAY_SIZE(in) - 1;
		}
		else if (c == '+' || c == '/')
		{
			c = c == '+' ? 62 : 63;
		}
		else
		{
			skip = true;
		}

		if (!skip)
		{
			if (!done)
			{
				in[count] = c;
				count = (count + 1) % ARRAY_SIZE(in);
			}
			if (count == 0 || done == true)
			{
				out[0] = (in[0] << 2) | ((in[1] >> 4) & 0x3);
				out[1] = (in[1] << 4) | ((in[2] >> 2) & 0xf);
				out[2] = (in[2] << 6) | (in[3] & 0x3f);
				switch (count)
				{
				case 2:
					output[position++] = out[0];
					output[position++] = out[1];
					break;
				case 1:
					output[position++] = out[0];
					break;
				default:
					output[position++] = out[0];
					output[position++] = out[1];
					output[position++] = out[2];
					break;
				}
				memset(in, 0, sizeof(in));
			}
		}
		text++;
	}
	*length = position;
	return LH_OK;
}

LH_RETURN lookfordecoding(char* text, char* output, long* length)
{
	char* start;
	char* encoded;
	char  encoding;

	if (lookforfirstchars(text, "Message-ID") != LH_OK && lookforfirstchars(text, "X-UIDL") != LH_OK)
	{
		start = strstr(text, "=?");
		if (start != NULL)
		{
			start += strlen("=?") + 1;
			encoded = strstr(start, "?");
			encoding = tolower(*++encoded);
			encoded += 2;
			switch (encoding)
			{
			case 'q':
				qdec(encoded, output, length);
				return LH_FAIL;
			case 'b':
				base64dec(encoded, output, length);
				return LH_FAIL;
			}
		}
	}
	return LH_ERROR;
}

LH_RETURN LHParseMailDate(char* line, long* date)
{
	struct tm time;
	char      buffer[200];
	long      i;
	char      month;
	long      zone;
	long      hour;
	char*     text;

	*date = 0;
	if (strncmp("date: ", line, strlen("date: ")) != 0)
		return LH_FAIL;

	text = line + strlen("date: ");
	while (*text != '\0' && *text != ',')
		text++;
	text++;
	while (*text != '\0' && *text == ' ')
		text++;
	if (*text == '\0')
		return LH_FAIL;

	for (i = 0; *text != ' ' && *text != '\0'; text++)
		buffer[i++] = *text;
	buffer[i] = '\0';
	time.tm_mday = atol(buffer);
	text++;

	for (i = 0; *text != ' ' && *text != '\0'; text++)
		buffer[i++] = *text;
	buffer[i] = '\0';
	for (month = 0; month < ARRAY_SIZE(MonthAbbr); month++)
	{
		if (strcmp(buffer, MonthAbbr[month].Name) == 0)
			time.tm_mon = MonthAbbr[month].Number - 1;
	}

	text++;
	for (i = 0; *text != ' ' && *text != '\0'; text++)
		buffer[i++] = *text;
	buffer[i] = '\0';
	time.tm_year = atol(buffer) - 1900;
	text++;

	for (i = 0; *text != ':' && *text != '\0'; text++)
		buffer[i++] = *text;
	buffer[i] = '\0';
	time.tm_hour = atol(buffer);
	text++;

	for (i = 0; *text != ':' && *text != '\0'; text++)
		buffer[i++] = *text;
	buffer[i] = '\0';
	time.tm_min = atol(buffer) - 1;
	text++;

	for (i = 0; *text != ' ' && *text != '\0'; text++)
		buffer[i++] = *text;
	buffer[i] = '\0';
	time.tm_sec = atol(buffer) - 1;
	text++;

	for (i = 0; *text != ' ' && *text != '\0'; text++)
		buffer[i++] = *text;
	buffer[i] = '\0';
	zone = atol(buffer) / 100;
	time.tm_isdst = -1;

	_putenv("TZ=GMT+0GDT");
	_tzset();

	if (zone > 0)
		hour = time.tm_hour - zone;
	else if (zone < 0)
		hour = time.tm_hour + zone;
	else
		hour = time.tm_hour;

	if (hour < 0)
	{
		if (time.tm_mday >= 2)
			time.tm_mday--;
		time.tm_mday += hour / 24;
		time.tm_hour = hour % 24 + 24;
		if (time.tm_mday < 1)
		{
			time.tm_mday = 30;
			if (--time.tm_mon < 1)
			{
				time.tm_mon = 12;
				time.tm_year--;
			}
		}
	}
	else if (hour > 24)
	{
		if (time.tm_mday < 31)
		{
			time.tm_mday += hour / 24;
			time.tm_hour += hour % 24;
		}
	}
	else
	{
		if (zone > 0)
			time.tm_hour -= zone;
		else if (zone < 0)
			time.tm_hour -= zone;
	}

	*date = mktime(&time);
	_putenv("TZ=");
	_tzset();
	return LH_OK;
}

LHPOP3Mail* GetLastMail(LHLinkedList<LHPOP3Mail*>& mails)
{
	long        highest = 0;
	LHPOP3Mail* last = NULL;
	LHPOP3Mail* mail;

	for (LHLinkedListIterator<LHPOP3Mail*> it = mails.GetStart(); it; it++)
	{
		mail = it.Get();
		if (mail != NULL && mail->Number > highest)
		{
			highest = mail->Number;
			last = mail;
		}
	}
	return last;
}

LHPOP3::LHPOP3()
{
	Port = 0;
	memset(Server, 0, sizeof(Server));
	memset(User, 0, sizeof(User));
	memset(User, 0, sizeof(User));
	memset(Received, 0, sizeof(Received));
	ReceivedLength = 0;
	NrOfNewMails = 0;
	SubjectStatus = LH_OK;
	Socket = NULL;
	Connected = false;
	CommandState = LH_POP3_STATE_IDLE;
	ConnectState = LH_POP3_STATE_IDLE;
	Response = NULL;
	FromLength = LH_POP3_FROM_LENGTH;
	SubjectLength = LH_POP3_SUBJECT_LENGTH;
	Timeout = LH_POP3_DEFAULT_TIMEOUT;
}

LHPOP3::~LHPOP3()
{
	Lines.DeleteAll();
	delete Socket;
}

LH_RETURN LHPOP3::SetLogin(char* user, char* password, char* server, long port)
{
	if (user == NULL || password == NULL || server == NULL || port == 0)
		return LH_ERROR;

	strcpy(User, user);
	strcpy(Password, password);
	Port = port;
	strcpy(Server, server);
	return LH_OK;
}

LH_RETURN LHPOP3::ParseLine(char* line, long length, char* output, long* output_length, LH_POP3_PARSE parse, long max)
{
	char*     text;
	long      i;
	LH_RETURN result;

	line[length - 1] = '\0';
	if (strstr(line, ": ") != NULL)
	{
		for (text = line; *text != '\0'; text++)
		{
			if (*text == ':')
				break;
			*text = tolower(*text);
		}
	}

	switch (parse)
	{
	case LH_POP3_PARSE_FROM:
		text = strstr(line, "from: ");
		if (text == NULL)
			break;
		text += strlen("from: ");
		result = lookfordecoding(text, output, output_length);
		if (result != LH_ERROR)
			return result;
		i = 0;
		while (*text != '<' && *text != '\0' && i < max)
		{
			if (*text != '"')
				*output = *text;
			else
				output--;
			text++;
			output++;
			i++;
		}
		while (*output == ' ')
			output--;
		output[-1] = '\0';
		*output_length = i;
		break;

	case LH_POP3_PARSE_SUBJECT:
		text = strstr(line, "subject: ");
		if (text == NULL && *output_length <= 0)
			break;
		if (*output_length == 0)
			text += strlen("subject: ");
		else
			text = line;
		result = lookfordecoding(text, output, output_length);
		if (result != LH_ERROR || text == line)
			return result;
		i = 0;
		while (*text != '\n' && *text != '\r' && *text != '\0' && i < max)
		{
			*output = *text;
			text++;
			output++;
			i++;
		}
		*output = '\0';
		*output_length = i;
		break;
	}
	return LH_OK;
}

LH_RETURN LHPOP3::ScanLines(char* data, long length, char* remainder, long* remainder_length, bool multi_line)
{
	char*       current = data;
	char*       out = remainder;
	char*       lineStart = data;
	long        lineLength = 0;
	long        i = 0;
	char*       text;
	LHPOP3Line* line;

	while (i < length)
	{
		if (current[0] == '\r' && current[1] == '\n' && i + LH_POP3_LINE_END_LENGTH != length - 1 && multi_line == true)
		{
			text = new char[lineLength + LH_POP3_LINE_SLACK];
			line = new LHPOP3Line;
			memcpy(text, lineStart, lineLength + LH_POP3_LINE_END_LENGTH);
			text[lineLength + LH_POP3_LINE_END_LENGTH] = '\0';
			line->Length = lineLength + LH_POP3_LINE_END_LENGTH;
			line->Data = text;
			Lines.Add(line);
			lineStart = current + LH_POP3_LINE_END_LENGTH;
			if (current[-1] == '.' && current[-2] == '\n' && current[-3] == '\r')
			{
				current[-1] = '.';
			}
			else
			{
				memset(remainder, 0, sizeof(Received));
				out = remainder - 1;
				lineLength = -1;
			}
			current++;
			i++;
		}
		else
		{
			*out = *current;
		}
		current++;
		i++;
		lineLength++;
		out++;
	}
	*out = '\0';
	*remainder_length = lineLength;
	return LH_OK;
}

LH_RETURN LHPOP3::SearchForSpecialChar(char* data, long length, char* line, char* remainder, long* line_length,
                                       long* remainder_length)
{
	char* out = line;
	long  count = 0;
	bool  found = false;
	long  i;

	for (i = 0; i != length; i++)
	{
		if (data[0] == '\r' && data[1] == '\n' && i + LH_POP3_LINE_END_LENGTH != length)
		{
			out[0] = '\r';
			out[1] = '\n';
			out[2] = '\0';
			found = true;
			*line_length = count;
			out = remainder;
			count = 0;
		}
		else
		{
			*out = *data;
		}
		data++;
		out++;
		count++;
	}
	*out = '\0';
	if (found == true)
	{
		*remainder_length = count;
		return LH_OK;
	}
	*line_length = count;
	return LH_OK;
}

LH_RETURN LHPOP3::SendCommandAsync(char* command, char** response, bool multi_line)
{
	char        buffer[0x800];
	char        previous[sizeof(buffer)];
	uint32_t    length = LH_POP3_RECEIVE_SIZE;
	time_t      now = 0;
	LH_RETURN   result;
	long        total;
	long        offset;
	char*       text;
	LHPOP3Line* line;

	switch (CommandState)
	{
	case LH_POP3_STATE_IDLE:
		if (Socket == NULL)
		{
			delete Socket;
			Socket = NULL;
			return LH_ERROR;
		}
		if (strcmp(command, "") != 0)
			Socket->Send(LHSPrintf("%s\r\n", command), strlen(LHSPrintf("%s\r\n", command)));
		CommandState = LH_POP3_STATE_WAITING;
		ReceivedLength = 0;
		memset(Received, 0, sizeof(Received));
		Lines.DeleteAll();
		time(&LastReceiveTime);
		return LH_FAIL;

	case LH_POP3_STATE_WAITING:
		if (Timeout + LastReceiveTime < now)
		{
			ReceivedLength = 0;
			delete Socket;
			Socket = NULL;
			return LH_ERROR;
		}
		if (Socket->IsReadData() != LH_OK)
			return LH_FAIL;
		result = Socket->ReceiveRaw(buffer, (long*)&length);
		if (result == LH_ERROR && length == LH_POP3_RECEIVE_SIZE)
		{
			ReceivedLength = 0;
			delete Socket;
			Socket = NULL;
			return LH_ERROR;
		}
		if (result == LH_OK)
		{
			if (length > 0)
			{
				time(&LastReceiveTime);

				if (ReceivedLength > 0)
				{
					memcpy(previous, buffer, sizeof(previous));
					memset(buffer, 0, sizeof(buffer));
					memcpy(buffer, Received, ReceivedLength);
					memcpy(buffer + ReceivedLength, previous, length);
				}
				memset(Received, 0, sizeof(Received));
				if (buffer[0] == '-' && tolower(buffer[1]) == 'e' && tolower(buffer[2]) == 'r' &&
				    tolower(buffer[3]) == 'r')
					multi_line = false;
				ScanLines(buffer, length + ReceivedLength, Received, (long*)&ReceivedLength, multi_line);

				if (Received[ReceivedLength - 1] == '\n' && Received[ReceivedLength - 2] == '\r' && !multi_line)
				{
					CommandState = LH_POP3_STATE_DONE;
					*response = new char[ReceivedLength + LH_POP3_LINE_SLACK];
					memset(*response, 0, ReceivedLength + LH_POP3_LINE_SLACK);
					memcpy(*response, Received, ReceivedLength);
					ReceivedLength = 0;
					return LH_OK;
				}
				if (Received[0] == '.' && Received[1] == '\0' && multi_line == true)
				{
					ReceivedLength = 0;
					CommandState = LH_POP3_STATE_DONE;
					total = 0;
					offset = 0;
					for (LHLinkedListIterator<LHPOP3Line*> it = Lines.GetStart(); it; it++)
					{
						line = it.Get();
						if (line != NULL && line->Length != 0 && line->Data != NULL)
							total += line->Length;
					}
					text = new char[total + LH_POP3_MULTI_LINE_SLACK];
					*response = text;
					for (LHLinkedListIterator<LHPOP3Line*> it2 = Lines.GetStart(); it2; it2++)
					{
						line = it2.Get();
						if (line != NULL)
						{
							memcpy(text + offset, line->Data, line->Length);
							offset += line->Length;
						}
					}
					return LH_OK;
				}
			}
			else
			{
				time(&now);
			}
		}
		break;

	case LH_POP3_STATE_DONE:
		CommandState = LH_POP3_STATE_IDLE;
		return LH_FAIL;

	default:
		return LH_FAIL;
	}
	return LH_FAIL;
}

LH_RETURN LHPOP3::OpenConnectionAsync()
{
	char      reply[200];
	char*     response = reply;
	LH_RETURN result;

	switch (ConnectState)
	{
	case LH_POP3_STATE_IDLE: {
		if (Socket != NULL)
		{
			delete Socket;
			Socket = NULL;
		}
		Socket = new LHSocketTCP;
		LHTransportInfo transportInfo(Server, Port);
		if (Socket->Connect(&transportInfo) != LH_OK)
		{
			delete Socket;
			Socket = NULL;
			ConnectState = LH_POP3_STATE_IDLE;
			return LH_ERROR;
		}
		Socket->SetBlockingMode(false);
		ConnectState = LH_POP3_STATE_WAITING;
		return LH_FAIL;
	}

	case LH_POP3_STATE_WAITING:
		result = SendCommandAsync("", &response, false);
		if (result == LH_OK)
		{
			ConnectState = LH_POP3_STATE_DONE;
			break;
		}
		if (result == LH_ERROR)
			return LH_ERROR;
		break;

	case LH_POP3_STATE_DONE:
		ConnectState = LH_POP3_STATE_IDLE;
		return LH_OK;
	}
	return LH_FAIL;
}

LH_RETURN LHPOP3::LoginAsync(LH_POP3_ACTION* action)
{
	LH_RETURN result;

	if (Socket == NULL)
		return LH_ERROR;

	switch (*action)
	{
	case LH_POP3_ACTION_START:
		if (Response != NULL)
		{
			delete Response;
			Response = NULL;
		}
	case LH_POP3_ACTION_RECEIVED:
		result = SendCommandAsync(LHSPrintf("USER %s", User), &Response, false);
		if (result == LH_OK)
		{
			*action = LH_POP3_ACTION_SEND_NEXT;
			break;
		}
		if (result == LH_FAIL)
		{
			*action = LH_POP3_ACTION_RECEIVED;
			break;
		}
		return LH_ERROR;

	case LH_POP3_ACTION_SEND_NEXT:
		result = SendCommandAsync(LHSPrintf("PASS %s", Password), &Response, false);
		if (result == LH_OK)
		{
			*action = LH_POP3_ACTION_RECEIVED_NEXT;
			break;
		}
		if (result == LH_ERROR)
			return LH_ERROR;
		break;

	case LH_POP3_ACTION_RECEIVED_NEXT:
		if (strncmp(_strlwr(Response), "+ok", sizeof("+ok") - 1) == 0)
		{
			*action = LH_POP3_ACTION_DONE;
			return LH_OK;
		}
		delete Socket;
		Socket = NULL;
		return LH_ERROR;

	default:
		delete Socket;
		Socket = NULL;
		return LH_ERROR;
	}
	return LH_FAIL;
}

LH_RETURN LHPOP3::GetMsgListAsync(LHLinkedList<LHPOP3Mail*>& mails, LH_POP3_ACTION* action)
{
	LH_RETURN   result;
	LHPOP3Mail* last;
	LHPOP3Mail* mail;
	LHPOP3Line* line;
	long        number;
	long        size;

	if (Socket == NULL)
		return LH_ERROR;

	switch (*action)
	{
	case LH_POP3_ACTION_START:
		if (Response != NULL)
		{
			delete Response;
			Response = NULL;
		}
		*action = LH_POP3_ACTION_SEND;
		break;

	case LH_POP3_ACTION_SEND:
		result = SendCommandAsync("LIST", &Response, true);
		if (result == LH_OK)
			*action = LH_POP3_ACTION_RECEIVED;
		else if (result == LH_ERROR)
			return LH_ERROR;
		return LH_FAIL;

	case LH_POP3_ACTION_DONE:
		*action = LH_POP3_ACTION_START;
		return LH_FAIL;

	case LH_POP3_ACTION_RECEIVED: {
		last = GetLastMail(mails);
		if (last == NULL)
		{
			last = new LHPOP3Mail;
			last->Number = 0;
			NrOfAllMails = 0;
		}
		NrOfNewMails = 0;
		for (LHLinkedListIterator<LHPOP3Mail*> it = mails.GetStart(); it; it++)
		{
			if (it.Get() != NULL)
				it.Get()->New = false;
		}
		for (LHLinkedListIterator<LHPOP3Line*> it2 = Lines.GetStart(); it2; it2++)
		{
			line = it2.Get();
			if (line != NULL && strncmp(_strlwr(line->Data), "+ok", sizeof("+ok") - 1) != 0 &&
			    strncmp(_strlwr(line->Data), ".", sizeof(".") - 1) != 0)
			{
				sscanf(line->Data, "%ld %ld\r\n", &number, &size);
				if (number > last->Number)
				{
					mail = new LHPOP3Mail;
					mail->Number = number;
					mail->Size = size;
					mail->New = true;
					mails.Add(mail);
					NrOfNewMails++;
				}
			}
		}
		if (last->Number == 0)
			delete last;
		NrOfAllMails = mails.count;
		*action = LH_POP3_ACTION_START;
		return LH_OK;
	}

	case LH_POP3_ACTION_SEND_NEXT:
		if (SendCommandAsync("UIDL", &Response, true) == LH_OK)
			*action = LH_POP3_ACTION_RECEIVED_NEXT;
		return LH_FAIL;

	case LH_POP3_ACTION_RECEIVED_NEXT:
		if (strncmp(_strlwr(Response), "+ok", sizeof("+ok") - 1) == 0)
		{
		}
		*action = LH_POP3_ACTION_DONE;
		return LH_OK;

	default:
		delete Socket;
		Socket = NULL;
		return LH_ERROR;
	}
	return LH_FAIL;
}

LH_RETURN LHPOP3::LogoutAsync(LH_POP3_ACTION* action)
{
	LH_RETURN result;

	if (Socket == NULL)
		return LH_ERROR;

	switch (*action)
	{
	case LH_POP3_ACTION_START:
		if (Response != NULL)
		{
			delete Response;
			Response = NULL;
		}
		*action = LH_POP3_ACTION_SEND;
	case LH_POP3_ACTION_SEND:
		result = SendCommandAsync("QUIT", &Response, false);
		if (result == LH_OK)
		{
			*action = LH_POP3_ACTION_DONE;
			return LH_OK;
		}
		if (result == LH_ERROR)
			return LH_ERROR;
		break;

	case LH_POP3_ACTION_DONE:
		*action = LH_POP3_ACTION_START;
		break;

	default:
		delete Socket;
		Socket = NULL;
		return LH_ERROR;
	}
	return LH_FAIL;
}

LH_RETURN LHPOP3::GetMailNameSubject(long number, LHPOP3Mail& mail, LH_POP3_ACTION* action)
{
	LH_RETURN   result;
	LHPOP3Line* line;
	long        date;

	if (Socket == NULL)
		return LH_ERROR;

	switch (*action)
	{
	case LH_POP3_ACTION_START:
		if (Response != NULL)
		{
			delete Response;
			Response = NULL;
		}
		*action = LH_POP3_ACTION_SEND;
	case LH_POP3_ACTION_SEND:
		result = SendCommandAsync(LHSPrintf("TOP %ld 15", number), &Response, true);
		if (result == LH_OK)
		{
			*action = LH_POP3_ACTION_RECEIVED;
			break;
		}
		if (result == LH_ERROR)
			return LH_ERROR;
		break;

	case LH_POP3_ACTION_RECEIVED: {
		memset(From, 0, sizeof(From));
		memset(Subject, 0, sizeof(Subject));
		SubjectLength = 0;
		FromLength = 0;

		LHLinkedList<LHPOP3Line*> lines;
		date = 0;
		for (LHLinkedListIterator<LHPOP3Line*> it = Lines.GetStart(); it; it++)
			lines.Add(it.Get());
		Lines.RemoveAll();

		for (LHLinkedListIterator<LHPOP3Line*> it2 = lines.GetStart(); it2; it2++)
		{
			line = it2.Get();
			if (line != NULL && strncmp(line->Data, "+OK", sizeof("+OK") - 1) != 0 &&
			    strncmp(line->Data, "+Ok", sizeof("+Ok") - 1) != 0 &&
			    strncmp(line->Data, "+ok", sizeof("+ok") - 1) != 0 && strncmp(line->Data, ".", sizeof(".") - 1) != 0)
			{
				ParseLine(line->Data, line->Length, From, &FromLength, LH_POP3_PARSE_FROM, sizeof(From));
				SubjectStatus = ParseLine(line->Data, line->Length, Subject, &SubjectLength, LH_POP3_PARSE_SUBJECT,
				                          sizeof(Subject));
				if (LHParseMailDate(line->Data, &date) == LH_OK)
					mail.Date = date;
			}
		}
		lines.DeleteAll();

		strcpy(mail.From, From);
		strcpy(mail.Subject, Subject);
		*action = LH_POP3_ACTION_START;
		return LH_OK;
	}

	case LH_POP3_ACTION_DONE:
		if (Response != NULL)
		{
			delete Response;
			Response = NULL;
		}
		*action = LH_POP3_ACTION_START;
		break;

	default:
		delete Socket;
		Socket = NULL;
		return LH_ERROR;
	}
	return LH_FAIL;
}
