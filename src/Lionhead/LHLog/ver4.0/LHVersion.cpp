#include <windows.h>
#include <ctype.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "LHVersion.h"
#include "LHLogMacros.h"
#include "LHRegistry.h"
#include "LHTemplate.h"

#define IDD_VERSION          103
#define IDD_COPYRIGHT        104
#define IDC_RESTORE          1016
#define IDC_VERSION_LIST     1027
#define IDC_VERSION_CHANGES  1029
#define IDC_VERSION_ALL      1031
#define IDC_PASSWORD         1033
#define IDC_RECIPIENT        1035
#define IDC_PASSWORD_PROMPT  1036
#define IDC_COPYRIGHT_OK     1037
#define IDC_COPYRIGHT_CANCEL 1038
#define IDC_VERSION_OK       1039
#define IDC_COPYRIGHT_NAME   1039
#define IDC_PASSWORD_NAME    1041

enum LH_VERSION_LIST
{
	LH_VERSION_LIST_CHANGES = 0,
	LH_VERSION_LIST_ALL = 1,
	LH_VERSION_LIST_COUNT = 2,
};

#define LH_VERSION_CRYPT_SEED              0x913
#define LH_VERSION_INVALID_CHECKSUM        (-1)
#define LH_VERSION_REGISTRY_NAME_LENGTH    128
#define LH_VERSION_REGISTRY_DATA_LENGTH    100
#define LH_VERSION_PASSWORD_INPUT_LENGTH   128
#define LH_VERSION_MAJOR_MINOR_TEXT_LENGTH 12
#define LH_VERSION_EXPIRY_FIELDS           3
#define LH_VERSION_EXPIRY_CENTURY_PIVOT    45
#define LH_VERSION_EXPIRY_TWO_DIGIT_LIMIT  100
#define LH_VERSION_EXPIRY_YEAR_1900        1900
#define LH_VERSION_EXPIRY_YEAR_2000        2000
#define LH_VERSION_MAJOR_SHIFT             16

#define LH_VERSION_ENCRYPTED_TAG    "31415927"
#define LH_VERSION_AUTHOR_KEYWORD   "$Author: "
#define LH_VERSION_REVISION_KEYWORD "$Revision: "
#define LH_VERSION_DATE_KEYWORD     "$Date: "
#define LH_VERSION_KEYWORD_END      '$'

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
int                       LHVersion::VersionDialogRunning = false;
unsigned long             LHVersion::CurrentListState = 0;
LHLinkedList<LHVersion*>* LHVersion::VersionInfo = NULL;
#endif
unsigned long LHVersion::ModuleChecksum = 0;
char*         LHVersion::ModuleChecksumString = NULL;

LH_VERSION_INFO("LHLog", "4", "$Revision: 9 $", "$Author: Ddeptford $", "$Date: 1/16/01 7:39p $", "9/1/99",
                "defaults to HK_LOCAL_MACHINE on registry changes");

#if !defined(VERSION_BW1W120) && !defined(VERSION_BW1W130)
LHLinkedList<LHVersion*>* LHVersion::VersionInfo;
unsigned long             LHVersion::CurrentListState;
int                       LHVersion::VersionDialogRunning;
#endif

static char* RegistryPath = "Software\\Lionhead Studios Ltd\\Black & White\\LHVersion";
static char* LHLogLibraryName = NULL;
#if !defined(VERSION_BW1W120) && !defined(VERSION_BW1W130)
static LHErrorCode* LHLogErrorCodes = NULL;
#endif

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
// BW1W120 10006300 BW1M119 011707b0 (LHCombined Release)
static bool32_t CheckForSameVersion(LHVersionBlock* currentVersion, LHVersionBlock* registeredVersion);
#else
// BW1W120 10006300 BW1M119 011707b0 (LHCombined Release)
static bool32_t CheckForSameVersion(LHVersionBlock* registeredVersion, LHVersionBlock* currentVersion);
#endif
// BW1W120 100081b0 BW1M119 null
static BOOL CALLBACK CopyrightDialogCallback(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
// BW1W120 10008c50 BW1M119 null
static BOOL CALLBACK VersionDialogCallback(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
// BW1W120 10008c70 BW1M119 null
static void VersionDialogThread(void* argument);

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static bool32_t CheckForSameVersion(LHVersionBlock* currentVersion, LHVersionBlock* registeredVersion)
#else
static bool32_t CheckForSameVersion(LHVersionBlock* registeredVersion, LHVersionBlock* currentVersion)
#endif
{
	char    valueName[LH_VERSION_REGISTRY_NAME_LENGTH];
	uint8_t valueData[LH_VERSION_REGISTRY_DATA_LENGTH];
	DWORD   valueNameSize;
	DWORD   valueSize;
	DWORD   valueType;

	HKEY  registryKey = OpenRegistryKey(LHSPrintf("%s\\%s", RegistryPath, currentVersion->Name));
	DWORD valueIndex = 0;
	if (registryKey == NULL)
	{
		return false;
	}

	memcpy(registeredVersion, currentVersion, sizeof(LHVersionBlock));
	registeredVersion->Comments[0] = '\0';
	registeredVersion->Date[0] = '\0';
	registeredVersion->Author[0] = '\0';
	registeredVersion->Minor[0] = '\0';
	registeredVersion->Major[0] = '\0';

	valueNameSize = sizeof(valueName);
	valueSize = sizeof(valueData);
	while (RegEnumValue(registryKey, valueIndex, valueName, &valueNameSize, NULL, &valueType, valueData, &valueSize) ==
	       ERROR_SUCCESS)
	{
		if (valueType == REG_SZ)
		{
			if (!_stricmp(valueName, "MajorVersionNumber") && valueData[0])
			{
				strcpy(registeredVersion->Major, (char*)valueData);
			}
			if (!_stricmp(valueName, "MinorVersionNumber") && valueData[0])
			{
				strcpy(registeredVersion->Minor, (char*)valueData);
			}
			if (!_stricmp(valueName, "Author") && valueData[0])
			{
				strcpy(registeredVersion->Author, (char*)valueData);
			}
			if (!_stricmp(valueName, "Date") && valueData[0])
			{
				strcpy(registeredVersion->Date, (char*)valueData);
			}
			if (!_stricmp(valueName, "Comments") && valueData[0])
			{
				strcpy(registeredVersion->Comments, (char*)valueData);
			}
		}
		valueIndex++;
		valueNameSize = sizeof(valueName);
		valueSize = sizeof(valueData);
	}

	return atol(registeredVersion->Major) == atol(currentVersion->Major) &&
	       atol(registeredVersion->Minor) == atol(currentVersion->Minor);
}

bool32_t LHVersion::CheckForNewerVersion(LHVersionBlock* registeredVersion)
{
	char    valueName[LH_VERSION_REGISTRY_NAME_LENGTH];
	uint8_t valueData[LH_VERSION_REGISTRY_DATA_LENGTH];
	DWORD   valueNameSize;
	DWORD   valueSize;
	DWORD   valueType;

	HKEY  registryKey = OpenRegistryKey(LHSPrintf("%s\\%s", RegistryPath, Block->Name));
	DWORD valueIndex = 0;
	if (registryKey == NULL)
	{
		return true;
	}

	memcpy(registeredVersion, Block, sizeof(LHVersionBlock));
	registeredVersion->Comments[0] = '\0';
	registeredVersion->Date[0] = '\0';
	registeredVersion->Author[0] = '\0';
	registeredVersion->Minor[0] = '\0';
	registeredVersion->Major[0] = '\0';

	valueNameSize = sizeof(valueName);
	valueSize = sizeof(valueData);
	while (RegEnumValue(registryKey, valueIndex, valueName, &valueNameSize, NULL, &valueType, valueData, &valueSize) ==
	       ERROR_SUCCESS)
	{
		if (valueType == REG_SZ)
		{
			if (!_stricmp(valueName, "MajorVersionNumber") && valueData[0])
			{
				strcpy(registeredVersion->Major, (char*)valueData);
			}
			if (!_stricmp(valueName, "MinorVersionNumber") && valueData[0])
			{
				strcpy(registeredVersion->Minor, (char*)valueData);
			}
			if (!_stricmp(valueName, "Author") && valueData[0])
			{
				strcpy(registeredVersion->Author, (char*)valueData);
			}
			if (!_stricmp(valueName, "Date") && valueData[0])
			{
				strcpy(registeredVersion->Date, (char*)valueData);
			}
			if (!_stricmp(valueName, "Comments") && valueData[0])
			{
				strcpy(registeredVersion->Comments, (char*)valueData);
			}
		}
		valueIndex++;
		valueNameSize = sizeof(valueName);
		valueSize = sizeof(valueData);
	}

	return atol(registeredVersion->Major) == atol(Block->Major) ? atol(registeredVersion->Minor) < atol(Block->Minor)
	                                                            : atol(registeredVersion->Major) < atol(Block->Major);
}

LH_RETURN LHVersion::UpdateRegistry(LHVersionBlock*)
{
	HKEY registryKey = OpenRegistryKey(LHSPrintf("%s\\%s", RegistryPath, Block->Name));
	if (registryKey == NULL)
	{
		registryKey = CreateRegistryKey(LHSPrintf("%s\\%s", RegistryPath, Block->Name));
		if (registryKey == NULL)
		{
			return LH_FAIL;
		}
	}

	if (RegSetValueEx(registryKey, "MajorVersionNumber", 0, REG_SZ, (BYTE*)Block->Major, strlen(Block->Major)) !=
	    ERROR_SUCCESS)
		LH_LOG_WIN32_ERROR(154);
	if (RegSetValueEx(registryKey, "MinorVersionNumber", 0, REG_SZ, (BYTE*)Block->Minor, strlen(Block->Minor)) !=
	    ERROR_SUCCESS)
		LH_LOG_WIN32_ERROR(155);
	if (RegSetValueEx(registryKey, "Author", 0, REG_SZ, (BYTE*)Block->Author, strlen(Block->Author)) != ERROR_SUCCESS)
		LH_LOG_WIN32_ERROR(156);
	if (RegSetValueEx(registryKey, "Date", 0, REG_SZ, (BYTE*)Block->Date, strlen(Block->Date)) != ERROR_SUCCESS)
		LH_LOG_WIN32_ERROR(157);
	if (RegSetValueEx(registryKey, "Comments", 0, REG_SZ, (BYTE*)Block->Comments, strlen(Block->Comments)) !=
	    ERROR_SUCCESS)
		LH_LOG_WIN32_ERROR(158);
	if (RegSetValueEx(registryKey, "MajorVersionNumber", 0, REG_SZ, (BYTE*)Block->Major, strlen(Block->Major)) !=
	    ERROR_SUCCESS)
		LH_LOG_WIN32_ERROR(159);

	RegCloseKey(registryKey);
	return LH_OK;
}

LH_RETURN LHVersion::ProcessFields()
{
	char* cursor = Block->Author;
	char* keyword = LH_VERSION_AUTHOR_KEYWORD;
	if (strstr(cursor, keyword))
	{
		for (; cursor[strlen(keyword)]; cursor++)
		{
			*cursor = cursor[strlen(keyword)];
		}
		for (cursor--; isspace(*cursor) || *cursor == LH_VERSION_KEYWORD_END; cursor--)
		{
			*cursor = '\0';
		}
	}

	cursor = Block->Minor;
	keyword = LH_VERSION_REVISION_KEYWORD;
	if (strstr(cursor, keyword))
	{
		for (; cursor[strlen(keyword)]; cursor++)
		{
			*cursor = cursor[strlen(keyword)];
		}
		for (cursor--; isspace(*cursor) || *cursor == LH_VERSION_KEYWORD_END; cursor--)
		{
			*cursor = '\0';
		}
	}

	cursor = Block->Date;
	keyword = LH_VERSION_DATE_KEYWORD;
	if (strstr(cursor, keyword))
	{
		for (; cursor[strlen(keyword)]; cursor++)
		{
			*cursor = cursor[strlen(keyword)];
		}
		for (cursor--; isspace(*cursor) || *cursor == LH_VERSION_KEYWORD_END; cursor--)
		{
			*cursor = '\0';
		}
	}

	char trailingCharacter;
	if (sscanf(Block->Major, "%u%c", &MajorVersion, &trailingCharacter) != 1)
	{
		LH_ASSERT_FAIL(194, "Tim: Major version number is not a valid integer");
		return LH_FAIL;
	}
	if (sscanf(Block->Minor, "%u%c", &MinorVersion, &trailingCharacter) != 1)
	{
		LH_ASSERT_FAIL(199, "Tim: Minor version number is not a valid integer");
		return LH_FAIL;
	}
	return LH_OK;
}

LHVersion::LHVersion(LHVersionBlock* block)
{
	CurrentListState = IDC_VERSION_CHANGES;
	if (VersionInfo == NULL)
	{
		VersionInfo = new LHLinkedList<LHVersion*>[LH_VERSION_LIST_COUNT];
	}

	Block = block;
	if (LHLogger::DLLHModule == NULL)
	{
		LHLogger::DLLHModule = GetModuleHandle("LHLogR.dll");
	}

	VALIDATION validation = ValidateBlock();
	if (validation == VALIDATION_INVALID)
	{
		LH_ASSERT_FAIL(224, LHSPrintf("Tim: Invalid version block <%s>", block->Name));
		exit(0);
	}

	if (ProcessFields() != LH_OK || FindKey(block->Name) != NULL)
	{
		return;
	}

	if (!_stricmp(LH_VERSION_NONE, block->Recipient))
	{
		block->Recipient[0] = '\0';
	}

	bool32_t hasPassword;
	if (!_stricmp(LH_VERSION_NONE, block->Password))
	{
		hasPassword = false;
		block->Password[0] = '\0';
	}
	else
	{
		hasPassword = true;
	}

	if (!_stricmp(LH_VERSION_NONE, block->Expiry))
	{
		block->Expiry[0] = '\0';
	}

	bool32_t isNewer;
	if (CheckForNewerVersion(&RegistryBlock))
	{
		VersionInfo[LH_VERSION_LIST_CHANGES].Add(this);
		isNewer = true;
	}
	else
	{
		isNewer = false;
	}

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	if (CheckForSameVersion(Block, &RegistryBlock))
#else
	if (CheckForSameVersion(&RegistryBlock, Block))
#endif
	{
		Block->Password[0] = '\0';
	}

	if (validation == VALIDATION_PLAIN && Block->Password[0])
	{
		LH_ASSERT_FORCED(272, 0, "Tim: ***Warning: Unencrypted password block found");
	}

	VersionInfo[LH_VERSION_LIST_ALL].Add(this);

	if (Block->Expiry[0] && !CheckExpiry() && hasPassword)
	{
		ShowCopyrightDialog();
		exit(0);
	}

	if (Block->Password[0] || strlen(Block->Recipient))
	{
		ShowCopyrightDialog();
		if (Declined == true)
		{
			exit(0);
		}
	}

	if (isNewer || hasPassword)
	{
		UpdateRegistry(Block);
	}

	if (ModuleChecksum == 0)
	{
		ComputeModuleChecksum();
	}
}

bool32_t LHVersion::CheckExpiry()
{
	int expiryDay;
	int expiryMonth;
	int expiryYear;
	if (sscanf(Block->Expiry, "%d/%d/%d", &expiryDay, &expiryMonth, &expiryYear) != LH_VERSION_EXPIRY_FIELDS)
	{
		LH_ASSERT_FAIL(305, "Tim: Invalid expiry date specified use dd/mm/yy");
	}

	if (expiryYear < LH_VERSION_EXPIRY_CENTURY_PIVOT)
	{
		expiryYear += LH_VERSION_EXPIRY_YEAR_2000;
	}
	else if (expiryYear < LH_VERSION_EXPIRY_TWO_DIGIT_LIMIT)
	{
		expiryYear += LH_VERSION_EXPIRY_YEAR_1900;
	}

	SYSTEMTIME currentDate;
	GetSystemTime(&currentDate);
	if (currentDate.wYear == expiryYear)
	{
		if (currentDate.wMonth == expiryMonth)
		{
			if (currentDate.wDay > expiryDay)
			{
				return false;
			}
		}
		else if (currentDate.wMonth > expiryMonth)
		{
			return false;
		}
	}
	else if (currentDate.wYear > expiryYear)
	{
		return false;
	}
	return true;
}

void LHVersion::SetModuleChecksumError()
{
	LH_LOG_ERROR(334, LH_LOG_CODE_ERROR, "Could not compute module checksum");
	SetModuleChecksumString("Could not compute module checksum");
	ModuleChecksum = LH_VERSION_INVALID_CHECKSUM;
}

void LHVersion::SetModuleChecksumString(char* checksumText)
{
	ModuleChecksumString = (char*)malloc(strlen(checksumText) + 1);
	if (ModuleChecksumString)
	{
		strcpy(ModuleChecksumString, checksumText);
	}
	else
	{
		LH_LOG_ERROR(348, LH_LOG_CODE_NO_MEMORY, LH_LOG_NO_MEMORY_TEXT);
		ModuleChecksum = LH_VERSION_INVALID_CHECKSUM;
	}
}

void LHVersion::ComputeModuleChecksum()
{
	char filename[MAX_PATH];
	if (!GetModuleFileName(NULL, filename, MAX_PATH))
	{
		SetModuleChecksumError();
		LH_LOG_WIN32_ERROR(367);
		return;
	}

	HANDLE moduleFile =
		CreateFile(filename, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	if (moduleFile == INVALID_HANDLE_VALUE)
	{
		LH_LOG_WIN32_ERROR(373);
		SetModuleChecksumError();
		return;
	}

	BY_HANDLE_FILE_INFORMATION fileInfo;
	if (!GetFileInformationByHandle(moduleFile, &fileInfo))
	{
		SetModuleChecksumError();
		return;
	}

	DWORD    moduleSize = GetFileSize(moduleFile, NULL);
	uint8_t* moduleBytes = (uint8_t*)malloc(moduleSize);
	DWORD    bytesRead;
	if (!ReadFile(moduleFile, moduleBytes, moduleSize, &bytesRead, NULL) || bytesRead != moduleSize)
	{
		SetModuleChecksumError();
		free(moduleBytes);
		CloseHandle(moduleFile);
		return;
	}

	ModuleChecksum = 0;
	for (DWORD i = 0; i < moduleSize; i++)
	{
		ModuleChecksum += moduleBytes[i];
	}
	free(moduleBytes);

	FILETIME   localTime;
	SYSTEMTIME systemTime;
	if (!FileTimeToLocalFileTime(&fileInfo.ftLastWriteTime, &localTime) ||
	    !FileTimeToSystemTime(&localTime, &systemTime))
	{
		LH_LOG_WIN32_ERROR(402);
		SetModuleChecksumError();
		return;
	}

	SetModuleChecksumString(LHSPrintf("Module:%s Length:%d Date:%d/%d/%d %d:%d:%d Checksum:%08X",
	                                  LHLogger::GetFileName(filename), moduleSize, systemTime.wDay, systemTime.wMonth,
	                                  systemTime.wYear, systemTime.wHour, systemTime.wMinute, systemTime.wSecond,
	                                  ModuleChecksum));

	if (!CloseHandle(moduleFile))
	{
		LH_LOG_WIN32_ERROR(421);
	}
}

static BOOL CALLBACK CopyrightDialogCallback(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	static LHVersion* version = NULL;
#else
	static LHVersion* version;
#endif
	if (version == NULL)
	{
		version = (LHVersion*)lparam;
	}
	return version->CopyrightDialogProc(hwnd, msg, wparam, lparam);
}

void LHVersion::ShowCopyrightDialog()
{
	if (DialogBoxParam((HINSTANCE)LHLogger::DLLHModule, MAKEINTRESOURCE(IDD_COPYRIGHT), NULL, CopyrightDialogCallback,
	                   (LPARAM)this) == -1)
	{
		LH_LOG_WIN32_ERROR(437);
	}
}

int LHVersion::CopyrightDialogProc(HWND__* hwnd, uint32_t msg, uint32_t wparam, long lparam)
{
	switch (msg)
	{
	case WM_INITDIALOG:
		SetDlgItemText(hwnd, IDC_COPYRIGHT_NAME, LHSPrintf("%s %s.%s", Block->Name, Block->Major, Block->Minor));
		if (!CheckExpiry())
		{
			ShowWindow(GetDlgItem(hwnd, IDC_COPYRIGHT_CANCEL), SW_HIDE);
			ShowWindow(GetDlgItem(hwnd, IDC_PASSWORD), SW_HIDE);
			ShowWindow(GetDlgItem(hwnd, IDC_PASSWORD_PROMPT), SW_HIDE);
			ShowWindow(GetDlgItem(hwnd, IDC_PASSWORD_NAME), SW_HIDE);
			SetDlgItemText(hwnd, IDC_RECIPIENT, "*** VERSION EXPIRED ***");
			return false;
		}

		if (strlen(Block->Password) == 0)
		{
			ShowWindow(GetDlgItem(hwnd, IDC_PASSWORD_PROMPT), SW_HIDE);
			ShowWindow(GetDlgItem(hwnd, IDC_COPYRIGHT_CANCEL), SW_HIDE);
			ShowWindow(GetDlgItem(hwnd, IDC_PASSWORD), SW_HIDE);
			ShowWindow(GetDlgItem(hwnd, IDC_PASSWORD_NAME), SW_HIDE);
		}
		else
		{
			SetDlgItemText(hwnd, IDC_PASSWORD_NAME, LHSPrintf("%s %s.%s", Block->Name, Block->Major, Block->Minor));
		}

		if (strlen(Block->Recipient) != 0)
		{
			if (strlen(Block->Expiry) != 0)
			{
				SetDlgItemText(hwnd, IDC_RECIPIENT, LHSPrintf("%s (expires %s)", Block->Recipient, Block->Expiry));
			}
			else
			{
				SetDlgItemText(hwnd, IDC_RECIPIENT, Block->Recipient);
			}
		}
		return false;

	case WM_COMMAND:
		switch (LOWORD(wparam))
		{
		case IDCANCEL:
			return false;

		case IDC_COPYRIGHT_OK:
			if (strlen(Block->Password) == 0)
			{
				Declined = false;
				EndDialog(hwnd, true);
			}
			else
			{
				char password[LH_VERSION_PASSWORD_INPUT_LENGTH];
				GetDlgItemText(hwnd, IDC_PASSWORD, password, sizeof(password));
				if (strcmp(password, Block->Password))
				{
					MessageBox(hwnd, "Please Re-enter Password", "Password", MB_OK);
					return false;
				}
				Declined = false;
				EndDialog(hwnd, true);
			}
			break;

		case IDC_COPYRIGHT_CANCEL:
			Declined = true;
			EndDialog(hwnd, true);
			break;
		}
		break;
	}
	return false;
}

unsigned long LHVersion::ChecksumBlock(uint8_t* block, uint16_t length)
{
	srand(LH_VERSION_CRYPT_SEED);
	unsigned long checksum = 0;
	for (uint16_t i = 0; i < length; i++)
	{
		checksum += block[i] + rand();
		srand(checksum);
	}
	return checksum;
}

LHVersion::VALIDATION LHVersion::ValidateBlock()
{
	VALIDATION validation;
	if (!strcmp(LH_VERSION_START_TAG, Block->StartTag))
	{
		validation = VALIDATION_PLAIN;
	}
	else if (!strcmp(LH_VERSION_ENCRYPTED_TAG, Block->StartTag))
	{
		validation = VALIDATION_ENCRYPTED;
		DecryptBlock((uint8_t*)Block->Build, sizeof(LHVersionBlock) - sizeof(Block->StartTag));
		strcpy(Block->StartTag, LH_VERSION_START_TAG);
		unsigned long checksum = ChecksumBlock((uint8_t*)Block, Block->Checksum - Block->StartTag);
		unsigned long stored;
		memcpy(&stored, Block->Checksum, sizeof(stored));
		if (stored != checksum)
		{
			validation = VALIDATION_INVALID;
		}
	}
	else
	{
		validation = VALIDATION_INVALID;
	}

	if (strcmp(LH_VERSION_END_TAG, Block->EndTag))
	{
		validation = VALIDATION_INVALID;
	}
	return validation;
}

void LHVersion::DecryptBlock(uint8_t* block, uint16_t length)
{
	srand(LH_VERSION_CRYPT_SEED);
	uint8_t* cursor = block;
	for (uint16_t i = 0; i < length; i++)
	{
		uint8_t randomByte = rand();
		*cursor++ -= randomByte;
	}
}

void LHVersion::EncryptBlock(uint8_t* block, uint16_t length)
{
	srand(LH_VERSION_CRYPT_SEED);
	uint8_t* cursor = block;
	for (uint16_t i = 0; i < length; i++)
	{
		uint8_t randomByte = rand();
		*cursor++ += randomByte;
	}
}

LHVersion::~LHVersion()
{
	if (VersionInfo)
	{
		for (uint16_t i = 0; i < LH_VERSION_LIST_COUNT; i++)
		{
			VersionInfo[i].RemoveAll();
		}
		delete[] VersionInfo;
		VersionInfo = NULL;
	}

	if (ModuleChecksumString)
	{
		free(ModuleChecksumString);
		ModuleChecksumString = NULL;
	}
}

LHVersion* LHVersion::FindKey(char* name)
{
	for (LHLinkedNode<LHVersion*>* node = VersionInfo[LH_VERSION_LIST_ALL].GetStart(); node; node = node->Next.Get())
	{
		LHVersion* version = node->Data;
		if (!_stricmp(version->Block->Name, name))
		{
			return version;
		}
	}
	return NULL;
}

static BOOL CALLBACK VersionDialogCallback(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	return LHVersion::VersionDialogProc(hwnd, msg, wparam, lparam);
}

static void VersionDialogThread(void* argument)
{
	DialogBoxParam((HINSTANCE)LHLogger::DLLHModule, MAKEINTRESOURCE(IDD_VERSION), NULL, VersionDialogCallback, 0);
	LHVersion::VersionDialogRunning = false;
}

void LHVersion::ShowVersionDialog(bool32_t show_all)
{
	if ((show_all || VersionInfo[LH_VERSION_LIST_CHANGES].Count) && !VersionDialogRunning)
	{
		VersionDialogRunning = true;
		if (show_all)
		{
			CurrentListState = IDC_VERSION_ALL;
			_beginthread(VersionDialogThread, 0, NULL);
		}
		else
		{
			VersionDialogThread(NULL);
		}
	}
}

void LHVersion::RepopulateList(HWND__* hwnd, unsigned long listSelection)
{
	LHSPrintf                 rowText;
	LHLinkedNode<LHVersion*>* node;
	if (listSelection == IDC_VERSION_CHANGES)
	{
		node = VersionInfo[LH_VERSION_LIST_CHANGES].GetStart();
	}
	else
	{
		node = VersionInfo[LH_VERSION_LIST_ALL].GetStart();
	}

	SendDlgItemMessage(hwnd, IDC_VERSION_LIST, LB_RESETCONTENT, 0, 0);
	for (; node; node = node->Next.Get())
	{
		LHVersion* version = node->Data;
		rowText.SetString("%s (", version->Block->Name);
		if (listSelection == IDC_VERSION_CHANGES && version->RegistryBlock.Major[0])
		{
			rowText.AppendString("%s.%s->", version->RegistryBlock.Major, version->RegistryBlock.Minor);
		}
		rowText.AppendString("%s.%s-%s)", version->Block->Major, version->Block->Minor, version->Block->Build);
		SendDlgItemMessage(hwnd, IDC_VERSION_LIST, LB_ADDSTRING, 0, (LPARAM)rowText);
	}
}

int LHVersion::VersionDialogProc(HWND__* hwnd, uint32_t msg, uint32_t wparam, long lparam)
{
	LHSPrintf text;
	switch (msg)
	{
	case WM_INITDIALOG:
		if (CurrentListState == IDC_VERSION_CHANGES)
		{
			SetWindowText(hwnd, "New Version Information");
			CheckDlgButton(hwnd, IDC_VERSION_CHANGES, BST_CHECKED);
			CheckDlgButton(hwnd, IDC_VERSION_ALL, BST_UNCHECKED);
		}
		else
		{
			SetWindowText(hwnd, "Current Version Information");
			CheckDlgButton(hwnd, IDC_VERSION_CHANGES, BST_UNCHECKED);
			CheckDlgButton(hwnd, IDC_VERSION_ALL, BST_CHECKED);
		}
		RepopulateList(hwnd, CurrentListState);
		break;

	case WM_COMMAND:
		switch (LOWORD(wparam))
		{
		case IDC_VERSION_CHANGES:
			SetWindowText(hwnd, "New Version Information");
			CurrentListState = IDC_VERSION_CHANGES;
			RepopulateList(hwnd, IDC_VERSION_CHANGES);
			break;

		case IDC_VERSION_ALL:
			SetWindowText(hwnd, "Current Version Information");
			CurrentListState = IDC_VERSION_ALL;
			RepopulateList(hwnd, IDC_VERSION_ALL);
			break;

		case IDCANCEL:
		case IDC_RESTORE:
		case IDC_VERSION_OK:
			EndDialog(hwnd, true);
			break;

		case IDC_VERSION_LIST:
			if (HIWORD(wparam) == LBN_DBLCLK)
			{
				short index = (short)SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0);
				if (index != LB_ERR)
				{
					LHVersion* version = VersionInfo[CurrentListState == IDC_VERSION_CHANGES ? LH_VERSION_LIST_CHANGES
					                                                                         : LH_VERSION_LIST_ALL]
					                         .GetAtPosition(index);
					if (CurrentListState == IDC_VERSION_CHANGES && version->RegistryBlock.Major[0])
					{
						text.AppendString("---OLD VERSION %s.%s---\nAuthor:%s\nDate:%s\nComments:%s\n\n",
						                  version->RegistryBlock.Major, version->RegistryBlock.Minor,
						                  version->RegistryBlock.Author, version->RegistryBlock.Date,
						                  version->RegistryBlock.Comments);
					}
					text.AppendString("---CURRENT VERSION %s.%s---\nAuthor:%s\nDate:%s\nComments:%s\n\n",
					                  version->Block->Major, version->Block->Minor, version->Block->Author,
					                  version->Block->Date, version->Block->Comments);
					MessageBox(hwnd, text, LHSPrintf("%s version information", version->Block->Name), MB_OK);
				}
			}
			break;
		}
		break;
	}
	return false;
}

LH_RETURN LHVersion::GetMajorMinor(char* module, unsigned long* major, unsigned long* minor)
{
	LHVersion* version = FindKey(module);
	if (version == NULL)
	{
		return LH_FAIL;
	}
	*major = version->MajorVersion;
	*minor = version->MinorVersion;
	return LH_OK;
}

LH_RETURN LHVersion::GetMajorMinorText(char* module, char** text)
{
	static char majorMinorText[LH_VERSION_MAJOR_MINOR_TEXT_LENGTH];

#if defined(VERSION_BW1W100)
	char key[] = "Xbed6d040xTbl_\xfd=\\d\xad\xc8\xbb\xeePL\xda\xd9\x9f\xa7~(Ff9>Z/Ptw]l{$S2ze39+bg^#t,*j6uKBMx";
#else
	char key[] = "Xbed6d040xTbW&N4xxls%1m9c$Rr~(Ff9>Z/Ptw]l{$S2ze39+bg^#t,*j6uKBMx";
#endif
	for (uint32_t i = 0; i < strlen(key); i++)
	{
		key[i]++;
	}

	unsigned long major;
	unsigned long minor;
	if (GetMajorMinor(module, &major, &minor) != LH_OK)
	{
		return LH_FAIL;
	}
	sprintf(majorMinorText, "%d.%d", major, minor);
	*text = majorMinorText;
	return LH_OK;
}

LH_RETURN LHVersion::GetMajorMinorULONG(char* module, unsigned long* version)
{
	unsigned long major;
	unsigned long minor;
	if (GetMajorMinor(module, &major, &minor) != LH_OK)
	{
		return LH_FAIL;
	}
	*version = (major << LH_VERSION_MAJOR_SHIFT) + minor;
	return LH_OK;
}
