#include "LoaderAnon.h"

#include <stdio.h>  /* For sprintf, sscanf */
#include <string.h> /* For strcpy */

#include <windows.h> /* For HINSTANCE */

#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>     /* For operator new(size_t, const char*, uint32_t) */

#define LOADER_ANON_DEFAULT_LOAD_ID "DMPJGR"
#define LOADER_ANON_END_OF_FILE     ((char)0xff)

static uint32_t UnusedStatic = 0;

#ifdef VERSION_BW1WCI
LoaderAnon::LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id, char* version_prefix, long num_versions,
                       char** version_names)
{
	strcpy(DetailPrefix, detail_prefix);
	strcpy(EnumPrefix, enum_prefix);
	strcpy(VersionPrefix, version_prefix);
	if (load_id != NULL)
	{
		strcpy(LoadId, load_id);
	}
	else
	{
		strcpy(LoadId, LOADER_ANON_DEFAULT_LOAD_ID);
	}
	Cursor = TextBuffer;
	Groups = NULL;
	CurrentGroup = NULL;
	ErrorCount = 0;
	NumTruncatedStrings = 0;
	NumVersions = num_versions;
	UseLoadId = true;
	VersionNames = version_names;
}

AnonGroup* LoaderAnon::AddGroup(char* name)
{
	AnonGroup* group = NEW(64) AnonGroup;
	strcpy(group->Name, name);
	group->Next = Groups;
	group->Fields = NULL;
	Groups = group;
	return group;
}

AnonField* LoaderAnon::AddField(char* group_name, char* field_name, unsigned long index, unsigned long size,
                                char* detail)
{
	AnonField* field = NULL;
	AnonGroup* group = FindGroup(group_name);
	if (group != NULL)
	{
		field = NEW(83) AnonField(NumVersions);
		strcpy(field->Name, field_name);
		field->TypeName[0] = '\0';
		field->NumInstances = 0;
		field->Size = size;
		field->Index = index;
		field->InitInstances();
		field->Next = NULL;
		field->HasDetail = false;
		if (detail != NULL && *detail != '\0')
		{
			field->HasDetail = true;
			strcpy(field->Detail, detail);
		}
		group->AddField(field);
	}
	else
	{
		ErrorCount++;
	}
	return field;
}

AnonGroup* LoaderAnon::FindGroup(char* name)
{
	if (name != NULL)
	{
		for (AnonGroup* group = Groups; group != NULL; group = group->Next)
		{
			if (_stricmp(group->Name, name) == 0)
			{
				return group;
			}
		}
	}
	return NULL;
}

void AnonGroup::AddField(AnonField* field)
{
	if (Fields != NULL)
	{
		AnonField* last = Fields;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = field;
	}
	else
	{
		Fields = field;
	}
}

AnonInstance* AnonField::AddInstance(char* name, unsigned long value, long version)
{
	AnonInstance* instance = NEW(164) AnonInstance;
	strcpy(instance->Name, name);
	instance->TypeInstance[0] = '\0';
	instance->Value.ULong = value;
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances[version] != NULL)
	{
		AnonInstance* last = Instances[version];
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances[version] = instance;
	}
	return instance;
}

AnonInstance* AnonField::AddInstance(char* name, float value, long version)
{
	AnonInstance* instance = NEW(205) AnonInstance;
	strcpy(instance->Name, name);
	instance->TypeInstance[0] = '\0';
	instance->Value.Float = value;
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances[version] != NULL)
	{
		AnonInstance* last = Instances[version];
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances[version] = instance;
	}
	return instance;
}

AnonInstance* AnonField::AddInstance(char* name, char* value, long version)
{
	AnonInstance* instance = NEW(239) AnonInstance;
	strcpy(instance->Name, name);
	instance->TypeInstance[0] = '\0';
	strcpy(instance->Value.String, value);
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances[version] != NULL)
	{
		AnonInstance* last = Instances[version];
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances[version] = instance;
	}
	return instance;
}

void AnonField::InitInstances()
{
	for (long i = 0; i < NumVersions; i++)
	{
		Instances[i] = NULL;
	}
}

AnonField::~AnonField()
{
	delete[] Instances;
	delete Next;
}

unsigned long LoaderAnon::LoadData(char* info_str, char* id, unsigned long* buffer, long& version)
{
	unsigned long total = 0;
	bool32_t      found = false;
	AnonGroup*    group = FindGroup(info_str);
	if (group != NULL)
	{
		for (AnonField* field = group->Fields; field != NULL; field = field->Next)
		{
			for (long i = 0; i < NumVersions; i++)
			{
				for (AnonInstance* instance = field->Instances[i]; instance != NULL; instance = instance->Next)
				{
					if (_stricmp(instance->Name, id) == 0)
					{
						found = true;
						if (IsDetailIncluded(field))
						{
							if (instance->TypeInstance[0] != '\0')
							{
								if (strlen(field->TypeName) == 0)
								{
									SetValue(buffer, field->Size, 0ul);
									buffer = (unsigned long*)((char*)buffer + field->Size);
									ErrorCount++;
								}
								else
								{
									unsigned long size =
										LoadData(field->TypeName, instance->TypeInstance, buffer, version);
									if (size != 0)
									{
										buffer = (unsigned long*)((char*)buffer + size);
										total += size;
										version = i;
									}
								}
							}
							else
							{
								if (field->Size > sizeof(unsigned long))
								{
									SetValue(buffer, field->Size, instance->Value.String);
								}
								else
								{
									SetValue(buffer, field->Size, instance->Value.ULong);
								}
								buffer = (unsigned long*)((char*)buffer + field->Size);
								total += field->Size;
								version = i;
							}
						}
						break;
					}
				}
			}
			if (!found)
			{
				SetValue(buffer, field->Size, 0ul);
				buffer = (unsigned long*)((char*)buffer + field->Size);
				ErrorCount++;
			}
		}
	}
	else
	{
		ErrorCount++;
	}
	return total;
}

unsigned long LoaderAnon::LoadData(char* info_str, unsigned long index, unsigned long* buffer, long& version)
{
	char* id = IdFromPos(info_str, index);
	if (id != NULL)
	{
		return LoadData(info_str, id, buffer, version);
	}
	return 0;
}

bool32_t LoaderAnon::IsDetailIncluded(AnonField* field)
{
	if (field->HasDetail)
	{
		if (UseLoadId)
		{
			for (unsigned long i = 0; i < strlen(LoadId); i++)
			{
				for (unsigned long j = 0; j < strlen(field->Detail); j++)
				{
					if (LoadId[i] == field->Detail[j])
					{
						return true;
					}
				}
			}
		}
		return false;
	}
	return true;
}

char* LoaderAnon::IdFromPos(char* info_str, unsigned long index)
{
	unsigned long pos = 0;
	AnonGroup*    group = FindGroup(info_str);
	if (group != NULL && group->Fields != NULL)
	{
		for (long i = 0; i < NumVersions; i++)
		{
			for (AnonInstance* instance = group->Fields->Instances[i]; instance != NULL; instance = instance->Next)
			{
				if (index == pos)
				{
					return instance->Name;
				}
				pos++;
			}
		}
	}
	return NULL;
}

void LoaderAnon::SetValue(void* dest, unsigned long size, unsigned long value)
{
	if (size == sizeof(uint8_t))
	{
		*(uint8_t*)dest = value;
	}
	else if (size == sizeof(uint16_t))
	{
		*(uint16_t*)dest = value;
	}
	else if (size == sizeof(uint32_t))
	{
		*(uint32_t*)dest = value;
	}
}

void LoaderAnon::SetValue(void* dest, unsigned long size, char* value)
{
	if (strlen(value) > size)
	{
		NumTruncatedStrings++;
	}
	for (unsigned long i = 0; i < size; i++)
	{
		((char*)dest)[i] = value[i];
	}
	((char*)dest)[size - 1] = '\0';
}

void LoaderAnon::ReadVariableFile(char* file_name)
{
	uint32_t length;
	if (LHFileLength(file_name, &length) != LH_FILE_RESULT_OK || length <= 0)
	{
		ErrorCount++;
		return;
	}
	char* data = (char*)LHSys::TheSystem.mem.Alloc(length + 1);
	if (data == NULL)
	{
		ErrorCount++;
		return;
	}
	if (LHLoadData(file_name, data, length + 1, NULL) != 0)
	{
		LHSys::TheSystem.mem.Free(data);
		ErrorCount++;
		return;
	}
	data[length] = LOADER_ANON_END_OF_FILE;
	memset(TextBuffer, 0, sizeof(TextBuffer));
	ReadLineFromBuffer(NULL, 0, data);
	long version = 0;
	while (ReadLineFromBuffer((char*)TextBuffer, sizeof(TextBuffer), data) != NULL)
	{
		for (Cursor = TextBuffer; *Cursor == '\t' || *Cursor == ' '; Cursor++)
		{
		}
		if (strnicmp((char*)Cursor, "#", 1) == 0 || strnicmp((char*)Cursor, "//", 2) == 0 || strlen((char*)Cursor) == 0)
		{
			continue;
		}
		char detailEnd[100];
		char enumEnd[100];
		sprintf(detailEnd, "%sEND", DetailPrefix);
		sprintf(enumEnd, "%sEND", EnumPrefix);
		if (strnicmp((char*)Cursor, detailEnd, strlen(detailEnd)) == 0 ||
		    strnicmp((char*)Cursor, enumEnd, strlen(enumEnd)) == 0)
		{
			CurrentGroup = NULL;
			version = 0;
			continue;
		}
		strcpy(detailEnd, DetailPrefix);
		strcpy(enumEnd, EnumPrefix);
		if (strnicmp((char*)Cursor, detailEnd, strlen(detailEnd)) == 0 ||
		    strnicmp((char*)Cursor, enumEnd, strlen(enumEnd)) == 0)
		{
			StoreFieldNames((char*)Cursor);
			version = 0;
		}
		else
		{
			strcpy(detailEnd, VersionPrefix);
			if (strnicmp((char*)Cursor, detailEnd, strlen(detailEnd)) == 0)
			{
				strcpy(enumEnd, (char*)Cursor + strlen(VersionPrefix));
				version = VersionFromName(enumEnd);
			}
			else if (strlen((char*)Cursor) != 0)
			{
				StoreInstances((char*)Cursor, version);
			}
		}
	}
	LHSys::TheSystem.mem.Free(data);
}

long LoaderAnon::VersionFromName(char* version_name)
{
	for (long i = 0; i < NumVersions; i++)
	{
		if (strnicmp(version_name, VersionNames[i], strlen(VersionNames[i])) == 0)
		{
			return i;
		}
	}
	return 0;
}

char* LoaderAnon::ReadLineFromBuffer(char* line, long max_length, char* source)
{
	static char*    s_position;
	static bool32_t s_finished;
	long            length = 0;
	if (s_finished)
	{
		s_finished = false;
		if (line != NULL)
		{
			return NULL;
		}
	}
	if (line == NULL)
	{
		if (max_length != 0)
		{
			s_finished = true;
			return NULL;
		}
		s_position = source;
		return NULL;
	}
	*line = '\0';
	while (*s_position != '\n' && length < max_length && *s_position != LOADER_ANON_END_OF_FILE)
	{
		*line++ = *s_position++;
		length++;
	}
	if (length != 0)
	{
		if (*s_position != LOADER_ANON_END_OF_FILE)
		{
			line[-1] = '\0';
			s_position++;
			return s_position;
		}
		if (length == max_length)
		{
			*line = '\0';
		}
		else
		{
			line[-1] = '\0';
		}
		return s_position;
	}
	return NULL;
}

void LoaderAnon::StoreFieldNames(char* line)
{
	unsigned long index = 0;
	unsigned long size;
	CurrentGroup = AddGroup(strtok(line, "\t"));
	for (char* token = strtok(NULL, "\t"); token != NULL; token = strtok(NULL, "\t"))
	{
		size = sizeof(unsigned long);
		int  mode = 0;
		char name[100];
		char typeName[100];
		char detail[100];
		memset(name, 0, sizeof(name));
		memset(typeName, 0, sizeof(typeName));
		memset(detail, 0, sizeof(detail));
		unsigned long i = 0;
		unsigned long nameLength = 0;
		unsigned long typeNameLength = 0;
		unsigned long detailLength = 0;
		for (; i < strlen(token); i++)
		{
			char c = token[i];
			if (c == ':')
			{
				char* p = &token[i + 1];
				if (strnicmp(p, DetailPrefix, strlen(DetailPrefix)) == 0)
				{
					mode = 2;
				}
				else if (strnicmp(p, EnumPrefix, strlen(EnumPrefix)) == 0)
				{
					mode = 2;
				}
				else if (sscanf(p, "%d", &size) > 0)
				{
					mode = 1;
				}
				else
				{
					mode = *p == '$' ? 3 : 0;
				}
			}
			else if (c != ' ')
			{
				switch (mode)
				{
				case 0:
					name[nameLength++] = c;
					break;
				case 2:
					typeName[typeNameLength++] = c;
					break;
				case 3:
					detail[detailLength++] = c;
					break;
				}
			}
		}
		if (typeName[0] == '\0')
		{
			strcpy(typeName, name);
		}
		index++;
		if (size > ANON_INSTANCE_STRING_SIZE)
		{
			size = ANON_INSTANCE_STRING_SIZE;
			NumTruncatedStrings++;
		}
		AnonField* field = AddField(CurrentGroup->Name, name, index, size, detail);
		for (AnonGroup* group = Groups; group != NULL; group = group->Next)
		{
			if (group != CurrentGroup && _stricmp(group->Name, typeName) == 0)
			{
				strcpy(field->TypeName, typeName);
				break;
			}
		}
		if (field->TypeName[0] == '\0')
		{
			if (strnicmp(typeName, DetailPrefix, strlen(DetailPrefix)) == 0 ||
			    strnicmp(typeName, EnumPrefix, strlen(EnumPrefix)) == 0 || strcmp(typeName, name) != 0)
			{
				ErrorCount++;
			}
		}
	}
}

void LoaderAnon::StoreInstances(char* line, long version)
{
	unsigned long column = 0;
	if (CurrentGroup != NULL)
	{
		char  name[100];
		char* token = strtok(line, "\t");
		RemoveChar(name, token, ' ');
		for (token = strtok(NULL, "\t"); token != NULL; token = strtok(NULL, "\t"))
		{
			column++;
			AnonField* field = FindField(CurrentGroup, column);
			if (field == NULL)
			{
				continue;
			}
			unsigned long intValue;
			float         floatValue;
			if (sscanf(token, "%d.%d", &intValue, &intValue) > 1)
			{
				if (sscanf(token, "%f", &floatValue) > 0)
				{
					field->AddInstance(name, floatValue, version);
				}
			}
			else if (sscanf(token, "%d", &intValue) > 0)
			{
				field->AddInstance(name, intValue, version);
			}
			else if (*token == '*')
			{
				token++;
				bool found = false;
				for (long i = 0; i < NumVersions && !found; i++)
				{
					for (AnonInstance* instance = field->Instances[i]; instance != NULL; instance = instance->Next)
					{
						if (_stricmp(instance->Name, token) == 0)
						{
							AnonInstance* copy = field->AddInstance(name, 0ul, version);
							copy->Value.ULong = instance->Value.ULong;
							strcpy(copy->TypeInstance, instance->TypeInstance);
							found = true;
							break;
						}
					}
				}
			}
			else if (*token == '"')
			{
				char string[ANON_INSTANCE_STRING_SIZE];
				RemoveChar(string, token, '"');
				field->AddInstance(name, string, version);
			}
			else
			{
				AnonInstance* instance = field->AddInstance(name, 0ul, version);
				char          typeInstance[100];
				RemoveChar(typeInstance, token, ' ');
				strcpy(instance->TypeInstance, typeInstance);
			}
		}
	}
	else
	{
		ErrorCount++;
	}
}

AnonField* LoaderAnon::FindField(AnonGroup* group, uint8_t index)
{
	for (AnonField* field = group->Fields; field != NULL; field = field->Next)
	{
		if (field->Index == index)
		{
			return field;
		}
	}
	return NULL;
}

void LoaderAnon::RemoveChar(char* dest, char* src, char c)
{
	unsigned long i;
	unsigned long j;
	for (i = 0, j = 0; i < strlen(src); i++)
	{
		if (src[i] != c)
		{
			dest[j++] = src[i];
		}
	}
	dest[j] = '\0';
}
#else
LoaderAnon::LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id)
{
	strcpy(DetailPrefix, detail_prefix);
	strcpy(EnumPrefix, enum_prefix);
	if (load_id != NULL)
	{
		strcpy(LoadId, load_id);
	}
	else
	{
		strcpy(LoadId, LOADER_ANON_DEFAULT_LOAD_ID);
	}
	Groups = NULL;
	CurrentGroup = NULL;
	ErrorCount = 0;
	NumTruncatedStrings = 0;
	UseLoadId = true;
	Cursor = TextBuffer;
}

AnonGroup* LoaderAnon::AddGroup(char* name)
{
	AnonGroup* group = NEW(55) AnonGroup;
	strcpy(group->Name, name);
	group->Next = Groups;
	group->Fields = NULL;
	Groups = group;
	return group;
}

AnonField* LoaderAnon::AddField(char* group_name, char* field_name, unsigned long index, unsigned long size,
                                char* detail)
{
	AnonField* field = NULL;
	AnonGroup* group = FindGroup(group_name);
	if (group != NULL)
	{
		field = NEW(74) AnonField;
		strcpy(field->Name, field_name);
		field->TypeName[0] = '\0';
		field->NumInstances = 0;
		field->Size = size;
		field->Index = index;
		field->Instances = NULL;
		field->Next = NULL;
		field->HasDetail = false;
		if (detail != NULL && *detail != '\0')
		{
			field->HasDetail = true;
			strcpy(field->Detail, detail);
		}
		group->AddField(field);
	}
	else
	{
		ErrorCount++;
	}
	return field;
}

AnonGroup* LoaderAnon::FindGroup(char* name)
{
	if (name != NULL)
	{
		for (AnonGroup* group = Groups; group != NULL; group = group->Next)
		{
			if (_stricmp(group->Name, name) == 0)
			{
				return group;
			}
		}
	}
	return NULL;
}

void AnonGroup::AddField(AnonField* field)
{
	if (Fields != NULL)
	{
		AnonField* last = Fields;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = field;
	}
	else
	{
		Fields = field;
	}
}

AnonInstance* AnonField::AddInstance(char* name, unsigned long value)
{
	AnonInstance* instance = NEW(155) AnonInstance;
	strcpy(instance->Name, name);
	instance->Value.ULong = value;
	instance->TypeInstance[0] = '\0';
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances != NULL)
	{
		AnonInstance* last = Instances;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances = instance;
	}
	return instance;
}

AnonInstance* AnonField::AddInstance(char* name, float value)
{
	AnonInstance* instance = NEW(196) AnonInstance;
	strcpy(instance->Name, name);
	instance->Value.Float = value;
	instance->TypeInstance[0] = '\0';
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances != NULL)
	{
		AnonInstance* last = Instances;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances = instance;
	}
	return instance;
}

AnonInstance* AnonField::AddInstance(char* name, char* value)
{
	AnonInstance* instance = NEW(230) AnonInstance;
	strcpy(instance->Name, name);
	instance->TypeInstance[0] = '\0';
	strcpy(instance->Value.String, value);
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances != NULL)
	{
		AnonInstance* last = Instances;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances = instance;
	}
	return instance;
}

unsigned long LoaderAnon::LoadData(char* info_str, char* id, unsigned long* buffer)
{
	unsigned long total = 0;
	bool32_t      found = false;
	AnonGroup*    group = FindGroup(info_str);
	if (group != NULL)
	{
		for (AnonField* field = group->Fields; field != NULL; field = field->Next)
		{
			for (AnonInstance* instance = field->Instances; instance != NULL; instance = instance->Next)
			{
				if (_stricmp(instance->Name, id) == 0)
				{
					found = true;
					if (IsDetailIncluded(field))
					{
						if (instance->TypeInstance[0] != '\0')
						{
							if (strlen(field->TypeName) == 0)
							{
								SetValue(buffer, field->Size, 0ul);
								buffer = (unsigned long*)((char*)buffer + field->Size);
								ErrorCount++;
							}
							else
							{
								unsigned long size = LoadData(field->TypeName, instance->TypeInstance, buffer);
								if (size != 0)
								{
									buffer = (unsigned long*)((char*)buffer + size);
									total += size;
								}
							}
						}
						else
						{
							if (field->Size > sizeof(unsigned long))
							{
								SetValue(buffer, field->Size, instance->Value.String);
							}
							else
							{
								SetValue(buffer, field->Size, instance->Value.ULong);
							}
							buffer = (unsigned long*)((char*)buffer + field->Size);
							total += field->Size;
						}
					}
					break;
				}
			}
			if (!found)
			{
				SetValue(buffer, field->Size, 0ul);
				buffer = (unsigned long*)((char*)buffer + field->Size);
				ErrorCount++;
			}
		}
	}
	else
	{
		ErrorCount++;
	}
	return total;
}

unsigned long LoaderAnon::LoadData(char* info_str, unsigned long index, unsigned long* buffer)
{
	char* id = IdFromPos(info_str, index);
	if (id != NULL)
	{
		return LoadData(info_str, id, buffer);
	}
	return 0;
}

bool32_t LoaderAnon::IsDetailIncluded(AnonField* field)
{
	if (field->HasDetail)
	{
		if (UseLoadId)
		{
			for (unsigned long i = 0; i < strlen(LoadId); i++)
			{
				for (unsigned long j = 0; j < strlen(field->Detail); j++)
				{
					if (LoadId[i] == field->Detail[j])
					{
						return true;
					}
				}
			}
		}
		return false;
	}
	return true;
}

char* LoaderAnon::IdFromPos(char* info_str, unsigned long index)
{
	unsigned long pos = 0;
	AnonGroup*    group = FindGroup(info_str);
	if (group != NULL && group->Fields != NULL)
	{
		for (AnonInstance* instance = group->Fields->Instances; instance != NULL; instance = instance->Next)
		{
			if (index == pos)
			{
				return instance->Name;
			}
			pos++;
		}
	}
	return NULL;
}

void LoaderAnon::SetValue(void* dest, unsigned long size, unsigned long value)
{
	if (size == sizeof(uint8_t))
	{
		*(uint8_t*)dest = value;
	}
	else if (size == sizeof(uint16_t))
	{
		*(uint16_t*)dest = value;
	}
	else if (size == sizeof(uint32_t))
	{
		*(uint32_t*)dest = value;
	}
}

void LoaderAnon::SetValue(void* dest, unsigned long size, char* value)
{
	if (strlen(value) > size)
	{
		NumTruncatedStrings++;
	}
	for (unsigned long i = 0; i < size; i++)
	{
		((char*)dest)[i] = value[i];
	}
	((char*)dest)[size - 1] = '\0';
}

void LoaderAnon::ReadVariableFile(char* file_name)
{
	uint32_t length;
	if (LHFileLength(file_name, &length) != LH_FILE_RESULT_OK || length <= 0)
	{
		ErrorCount++;
		return;
	}
	char* data = (char*)LHSys::TheSystem.mem.Alloc(length + 1);
	if (data == NULL)
	{
		ErrorCount++;
		return;
	}
	if (LHLoadData(file_name, data, length + 1, NULL) != 0)
	{
		LHSys::TheSystem.mem.Free(data);
		ErrorCount++;
		return;
	}
	data[length] = LOADER_ANON_END_OF_FILE;
	memset(TextBuffer, 0, sizeof(TextBuffer));
	ReadLineFromBuffer(NULL, 0, data);
	while (ReadLineFromBuffer((char*)TextBuffer, sizeof(TextBuffer), data) != NULL)
	{
		for (Cursor = TextBuffer; *Cursor == '\t' || *Cursor == ' '; Cursor++)
		{
		}
		if (strnicmp((char*)Cursor, "#", 1) == 0 || strnicmp((char*)Cursor, "//", 2) == 0 || strlen((char*)Cursor) == 0)
		{
			continue;
		}
		char detailEnd[100];
		char enumEnd[100];
		sprintf(detailEnd, "%sEND", DetailPrefix);
		sprintf(enumEnd, "%sEND", EnumPrefix);
		if (strnicmp((char*)Cursor, detailEnd, strlen(detailEnd)) == 0 ||
		    strnicmp((char*)Cursor, enumEnd, strlen(enumEnd)) == 0)
		{
			CurrentGroup = NULL;
			continue;
		}
		strcpy(detailEnd, DetailPrefix);
		strcpy(enumEnd, EnumPrefix);
		if (strnicmp((char*)Cursor, detailEnd, strlen(detailEnd)) == 0 ||
		    strnicmp((char*)Cursor, enumEnd, strlen(enumEnd)) == 0)
		{
			StoreFieldNames((char*)Cursor);
		}
		else if (strlen((char*)Cursor) != 0)
		{
			StoreInstances((char*)Cursor);
		}
	}
	LHSys::TheSystem.mem.Free(data);
}

char* LoaderAnon::ReadLineFromBuffer(char* line, long max_length, char* source)
{
	static char*    s_position;
	static bool32_t s_finished;
	long            length = 0;
	if (s_finished)
	{
		s_finished = false;
		if (line != NULL)
		{
			return NULL;
		}
	}
	if (line == NULL)
	{
		if (max_length != 0)
		{
			s_finished = true;
			return NULL;
		}
		s_position = source;
		return NULL;
	}
	*line = '\0';
	while (*s_position != '\n' && length < max_length && *s_position != LOADER_ANON_END_OF_FILE)
	{
		*line++ = *s_position++;
		length++;
	}
	if (length != 0)
	{
		if (*s_position != LOADER_ANON_END_OF_FILE)
		{
			line[-1] = '\0';
			s_position++;
			return s_position;
		}
		if (length == max_length)
		{
			*line = '\0';
		}
		else
		{
			line[-1] = '\0';
		}
		return s_position;
	}
	return NULL;
}

void LoaderAnon::StoreFieldNames(char* line)
{
	unsigned long index = 0;
	unsigned long size;
	CurrentGroup = AddGroup(strtok(line, "\t"));
	for (char* token = strtok(NULL, "\t"); token != NULL; token = strtok(NULL, "\t"))
	{
		size = sizeof(unsigned long);
		int  mode = 0;
		char name[100];
		char typeName[100];
		char detail[100];
		memset(name, 0, sizeof(name));
		memset(typeName, 0, sizeof(typeName));
		memset(detail, 0, sizeof(detail));
		unsigned long i = 0;
		unsigned long nameLength = 0;
		unsigned long typeNameLength = 0;
		unsigned long detailLength = 0;
		for (; i < strlen(token); i++)
		{
			char c = token[i];
			if (c == ':')
			{
				char* p = &token[i + 1];
				if (strnicmp(p, DetailPrefix, strlen(DetailPrefix)) == 0)
				{
					mode = 2;
				}
				else if (strnicmp(p, EnumPrefix, strlen(EnumPrefix)) == 0)
				{
					mode = 2;
				}
				else if (sscanf(p, "%d", &size) > 0)
				{
					mode = 1;
				}
				else
				{
					mode = *p == '$' ? 3 : 0;
				}
			}
			else if (c != ' ')
			{
				switch (mode)
				{
				case 0:
					name[nameLength++] = c;
					break;
				case 2:
					typeName[typeNameLength++] = c;
					break;
				case 3:
					detail[detailLength++] = c;
					break;
				}
			}
		}
		if (typeName[0] == '\0')
		{
			strcpy(typeName, name);
		}
		index++;
		if (size > ANON_INSTANCE_STRING_SIZE)
		{
			size = ANON_INSTANCE_STRING_SIZE;
			NumTruncatedStrings++;
		}
		AnonField* field = AddField(CurrentGroup->Name, name, index, size, detail);
		for (AnonGroup* group = Groups; group != NULL; group = group->Next)
		{
			if (group != CurrentGroup && _stricmp(group->Name, typeName) == 0)
			{
				strcpy(field->TypeName, typeName);
				break;
			}
		}
		if (field->TypeName[0] == '\0')
		{
			if (strnicmp(typeName, DetailPrefix, strlen(DetailPrefix)) == 0 ||
			    strnicmp(typeName, EnumPrefix, strlen(EnumPrefix)) == 0 || strcmp(typeName, name) != 0)
			{
				ErrorCount++;
			}
		}
	}
}

void LoaderAnon::StoreInstances(char* line)
{
	unsigned long column = 0;
	if (CurrentGroup != NULL)
	{
		char  name[100];
		char* token = strtok(line, "\t");
		RemoveChar(name, token, ' ');
		for (token = strtok(NULL, "\t"); token != NULL; token = strtok(NULL, "\t"))
		{
			column++;
			AnonField* field = FindField(CurrentGroup, column);
			if (field == NULL)
			{
				continue;
			}
			unsigned long intValue;
			float         floatValue;
			if (sscanf(token, "%d.%d", &intValue, &intValue) > 1)
			{
				if (sscanf(token, "%f", &floatValue) > 0)
				{
					field->AddInstance(name, floatValue);
				}
			}
			else if (sscanf(token, "%d", &intValue) > 0)
			{
				field->AddInstance(name, intValue);
			}
			else if (*token == '*')
			{
				token++;
				for (AnonInstance* instance = field->Instances; instance != NULL; instance = instance->Next)
				{
					if (_stricmp(instance->Name, token) == 0)
					{
						AnonInstance* copy = field->AddInstance(name, 0ul);
						copy->Value.ULong = instance->Value.ULong;
						strcpy(copy->TypeInstance, instance->TypeInstance);
						break;
					}
				}
			}
			else if (*token == '"')
			{
				char string[ANON_INSTANCE_STRING_SIZE];
				RemoveChar(string, token, '"');
				field->AddInstance(name, string);
			}
			else
			{
				AnonInstance* instance = field->AddInstance(name, 0ul);
				char          typeInstance[100];
				RemoveChar(typeInstance, token, ' ');
				strcpy(instance->TypeInstance, typeInstance);
			}
		}
	}
	else
	{
		ErrorCount++;
	}
}

AnonField* LoaderAnon::FindField(AnonGroup* group, uint8_t index)
{
	for (AnonField* field = group->Fields; field != NULL; field = field->Next)
	{
		if (field->Index == index)
		{
			return field;
		}
	}
	return NULL;
}

void LoaderAnon::RemoveChar(char* dest, char* src, char c)
{
	unsigned long i;
	unsigned long j;
	for (i = 0, j = 0; i < strlen(src); i++)
	{
		if (src[i] != c)
		{
			dest[j++] = src[i];
		}
	}
	dest[j] = '\0';
}
#endif
