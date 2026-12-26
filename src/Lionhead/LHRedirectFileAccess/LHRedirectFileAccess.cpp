#include "LHRedirectFileAccess.h"

#include <stdint.h>
#include <windows.h>

// BW1WCI 00caf7f4 BW1MCI119 null
static char GetFileAttributesRedirectedPath[MAX_PATH] = REDIRECTED_DIRECTORY_PATH;
// BW1WCI 00caf8f8 BW1MCI119 null
static char CreateFileRedirectedPath[MAX_PATH] = REDIRECTED_DIRECTORY_PATH;

// BW1WCI 010312a4 BW1MCI119 01395f54 (LHCombined Release)
static FARPROC CreateFileFunctionAddress = NULL;
// BW1WCI 010312a8 BW1MCI119 01395f50 (LHCombined Release)
static FARPROC* CreateFileTableEntryAddress = NULL;
// BW1WCI 010312ac BW1MCI119 01395f4c (LHCombined Release)
static FARPROC GetFileAttributesFunctionAddress = NULL;
// BW1WCI 010312b0 BW1MCI119 01395f48 (LHCombined Release)
static FARPROC* GetFileAttributesTableEntryAddress = NULL;
// BW1WCI 010312b4 BW1MCI119 01395f44 (LHCombined Release)
static bool UseRemappedFunctions = false;
// BW1WCI 010312b5 BW1MCI119 null
static bool RedirectInstalled = false;

// BW1WCI 010312b8 BW1MCI119 null
static LPCSTR* GetFileAttributesPath = NULL;
// BW1WCI 010312bc BW1MCI119 null
static FARPROC GetFileAttributesTarget = NULL;
// BW1WCI 010312c0 BW1MCI119 null
static uint32_t GetFileAttributesEDI = 0;
// BW1WCI 010312c4 BW1MCI119 null
static uint32_t GetFileAttributesESI = 0;
// BW1WCI 010312c8 BW1MCI119 null
static uint32_t UnusedStatic[33] = {0};

// BW1WCI 0103134c BW1MCI119 null
static uint32_t CreateFileReturnAddress = 0;
// BW1WCI 01031350 BW1MCI119 null
static uint32_t CreateFileEDI = 0;
// BW1WCI 01031354 BW1MCI119 null
static uint32_t UnusedStatic2 = 0;
// BW1WCI 01031358 BW1MCI119 null
static uint32_t CreateFileESI = 0;
// BW1WCI 0103135c BW1MCI119 null
static uint32_t CreateFileESP = 0;
// BW1WCI 01031360 BW1MCI119 null
static uint32_t UnusedStatic3 = 0;

// BW1WCI 008cd260 BW1MCI119 01178cb0 (LHCombined Release)
extern "C" DWORD WINAPI LHFAR_GetFileAttributes(LPCSTR file_name);
// BW1WCI 008cd2f0 BW1MCI119 01178c70 (LHCombined Release)
extern "C" DWORD WINAPI LHFAR_RealGetFileAttributes(LPCSTR file_name);
// BW1WCI 008cd300 BW1MCI119 01178c40 (LHCombined Release)
extern "C" HANDLE WINAPI LHFAR_CreateFile(LPCSTR file_name, DWORD desired_access, DWORD share_mode,
                                          LPSECURITY_ATTRIBUTES security_attributes, DWORD creation_disposition,
                                          DWORD flags_and_attributes, HANDLE template_file);

void LHFAR_InitialiseForModule()
{
	if (RedirectInstalled)
	{
		return;
	}
	RedirectInstalled = true;
	__asm {
	create_file:
		mov edx, CreateFileA
		mov ebx, offset create_file
		mov eax, [ebx + 2]
		mov CreateFileTableEntryAddress, eax
	get_file_attributes:
		mov edx, GetFileAttributesA
		mov ebx, offset get_file_attributes
		mov eax, [ebx + 2]
		mov GetFileAttributesTableEntryAddress, eax
	}
	CreateFileFunctionAddress = *CreateFileTableEntryAddress;
	GetFileAttributesFunctionAddress = *GetFileAttributesTableEntryAddress;

	DWORD createProtection;
	DWORD attributesProtection;
	VirtualProtect(CreateFileTableEntryAddress, sizeof(*CreateFileTableEntryAddress), PAGE_EXECUTE_READWRITE,
	               &createProtection);
	VirtualProtect(GetFileAttributesTableEntryAddress, sizeof(*GetFileAttributesTableEntryAddress),
	               PAGE_EXECUTE_READWRITE, &attributesProtection);
	*CreateFileTableEntryAddress = (FARPROC)LHFAR_CreateFile;
	*GetFileAttributesTableEntryAddress = (FARPROC)LHFAR_GetFileAttributes;
	VirtualProtect(CreateFileTableEntryAddress, sizeof(*CreateFileTableEntryAddress), createProtection,
	               &createProtection);
	VirtualProtect(GetFileAttributesTableEntryAddress, sizeof(*GetFileAttributesTableEntryAddress),
	               attributesProtection, &attributesProtection);
	FlushInstructionCache(GetCurrentProcess(), NULL, 0);
	UseRemappedFunctions = true;
}

void LHFAR_ShutdownForModule()
{
	DWORD protection;
	VirtualProtect(CreateFileTableEntryAddress, sizeof(*CreateFileTableEntryAddress), PAGE_EXECUTE_READWRITE,
	               &protection);
	*CreateFileTableEntryAddress = CreateFileFunctionAddress;
	VirtualProtect(CreateFileTableEntryAddress, sizeof(*CreateFileTableEntryAddress), protection, &protection);
	FlushInstructionCache(GetCurrentProcess(), NULL, 0);
	VirtualProtect(GetFileAttributesTableEntryAddress, sizeof(*GetFileAttributesTableEntryAddress),
	               PAGE_EXECUTE_READWRITE, &protection);
	*GetFileAttributesTableEntryAddress = GetFileAttributesFunctionAddress;
	VirtualProtect(GetFileAttributesTableEntryAddress, sizeof(*GetFileAttributesTableEntryAddress), protection,
	               &protection);
	FlushInstructionCache(GetCurrentProcess(), NULL, 0);
	UseRemappedFunctions = false;
	RedirectInstalled = false;
}

__declspec(naked) DWORD WINAPI LHFAR_GetFileAttributes(LPCSTR file_name)
{
	__asm {
		mov GetFileAttributesESI, esi
		mov GetFileAttributesEDI, edi
	}
	if (!UseRemappedFunctions)
	{
		__asm {
			mov ecx, GetFileAttributesFunctionAddress
			jmp ecx
		}
	}
	__asm {
		push ebp
		mov ebp, esp
	}
	GetFileAttributesPath = &file_name;
	GetFileAttributesTarget = GetFileAttributesFunctionAddress;
	__asm {
		mov GetFileAttributesESI, esi
		mov GetFileAttributesEDI, edi
		lea edi, GetFileAttributesRedirectedPath
		add edi, 3
		mov esi, GetFileAttributesPath
		mov esi, [esi]
	copy_path:
		lodsb
		stosb
		cmp al, 0
		jne copy_path
		pop ebp
		mov esi, GetFileAttributesESI
		mov edi, GetFileAttributesEDI
		mov ecx, GetFileAttributesTarget
		push dword ptr [esp + 4]
		call ecx
		cmp eax, -1
		je redirect
		ret 4
	redirect:
		lea edx, GetFileAttributesRedirectedPath
		push edx
		mov ecx, GetFileAttributesFunctionAddress
		call ecx
		ret 4
	}
}

__declspec(naked) DWORD WINAPI LHFAR_RealGetFileAttributes(LPCSTR file_name)
{
	__asm {
		mov ecx, GetFileAttributesFunctionAddress
		jmp ecx
	}
}

__declspec(naked) HANDLE WINAPI LHFAR_CreateFile(LPCSTR file_name, DWORD desired_access, DWORD share_mode,
                                                 LPSECURITY_ATTRIBUTES security_attributes, DWORD creation_disposition,
                                                 DWORD flags_and_attributes, HANDLE template_file)
{
	__asm {
		mov CreateFileESI, esi
		mov CreateFileEDI, edi
		mov CreateFileESP, esp
		mov eax, [esp]
		mov CreateFileReturnAddress, eax
		mov al, UseRemappedFunctions
		or al, al
		jne redirect
	call_original:
		add esp, 4
		call CreateFileFunctionAddress
		mov esi, CreateFileESI
		mov edi, CreateFileEDI
		mov edx, CreateFileReturnAddress
		jmp edx
	redirect:
		lea edi, CreateFileRedirectedPath
		add edi, 3
		mov esi, [esp + 4]
	copy_path:
		lodsb
		stosb
		cmp al, 0
		jne copy_path
		mov eax, [esp + 0x14]
		cmp eax, CREATE_NEW
		je call_original
		cmp eax, CREATE_ALWAYS
		je call_original
		cmp eax, OPEN_EXISTING
		je open_existing
		cmp eax, OPEN_ALWAYS
		je call_original
		cmp eax, TRUNCATE_EXISTING
		je truncate_existing
	open_existing:
		mov edx, [esp + 4]
		push edx
		call LHFAR_RealGetFileAttributes
		cmp eax, -1
		jne call_original
		lea edx, CreateFileRedirectedPath
		mov [esp + 4], edx
		jmp call_original
	truncate_existing:
		mov edx, [esp + 4]
		push edx
		call LHFAR_RealGetFileAttributes
		cmp eax, -1
		jne call_original
		mov eax, CREATE_ALWAYS
		mov [esp + 0x14], eax
		jmp call_original
	}
}
