#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include <windows.h>

#include <Lionhead/LHLib/ver5.0/LHRand.h>

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */

#include <re_common.h> /* For bool32_t */

#include <math.h>    /* For atan2 */
#include <process.h> /* For _getpid */
#include <stdlib.h>  /* For calloc, free */
#include <string.h>  /* For strncpy */

#define MAX_COMMAND_LINE_ARGS   20
#define MAX_MEM_PROFILE_ENTRIES 300
#define INT_ARC_TAN_TABLE_SIZE  256
#define INT_ANGLE_FULL_TURN     0x800
#define INT_ANGLE_MASK          (INT_ANGLE_FULL_TURN - 1)
#define INT_ANGLE_QUARTER_TURN  (INT_ANGLE_FULL_TURN / 4)
#define INT_ANGLE_HALF_TURN     (INT_ANGLE_FULL_TURN / 2)
#define LH_RAND_MULTIPLIER      9377
#define LH_RAND_INCREMENT       9439
#define LH_RAND_ROTATION        13

typedef struct _PROCESS_MEMORY_COUNTERS
{
	DWORD cb;
	DWORD PageFaultCount;
	DWORD PeakWorkingSetSize;
	DWORD WorkingSetSize;
	DWORD QuotaPeakPagedPoolUsage;
	DWORD QuotaPagedPoolUsage;
	DWORD QuotaPeakNonPagedPoolUsage;
	DWORD QuotaNonPagedPoolUsage;
	DWORD PagefileUsage;
	DWORD PeakPagefileUsage;
} PROCESS_MEMORY_COUNTERS;

struct MemProfileEntry
{
	const char* Name;
	DWORD       Memory;
};

// BW1W120 007db410 BW1M119 01160890 (LHCombined Release)
void getargs(int* argc, char*** argv);
// BW1W120 007db4d0 BW1M119 01160750 (LHCombined Release)
DWORD LHGetCurrentMemoryUsage();
// BW1W120 007db5a0 BW1M119 011606d0 (LHCombined Release)
void LHSnapshotMemoryUsage(char* name);
// BW1W120 007db5d0 BW1M119 01160640 (LHCombined Release)
void LHEndMemorySnap();
// BW1W120 007db640 BW1M119 null
uint16_t IntArcTan2_2048(long x, long y);

// BW1W120 00c30f6c BW1M119 011c2a64 (LHCombined Release)
static uint32_t gMemProfileCount = 1;
// BW1W120 00c30f70 BW1M119 011c2a78 (LHCombined Release)
static bool32_t gFirstMemoryQuery = true;
// BW1W120 00c30f74 BW1M119 null
static uint16_t gIntArcTanTable[INT_ARC_TAN_TABLE_SIZE + 1] = {
	0,   1,   2,   3,   5,   6,   7,   8,   10,  11,  12,  13,  15,  16,  17,  19,  20,  21,  22,  24,  25,  26,
	27,  29,  30,  31,  32,  34,  35,  36,  38,  39,  40,  41,  43,  44,  45,  46,  48,  49,  50,  51,  53,  54,
	55,  56,  57,  59,  60,  61,  62,  64,  65,  66,  67,  68,  70,  71,  72,  73,  75,  76,  77,  78,  79,  81,
	82,  83,  84,  85,  87,  88,  89,  90,  91,  92,  94,  95,  96,  97,  98,  99,  101, 102, 103, 104, 105, 106,
	107, 109, 110, 111, 112, 113, 114, 115, 116, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 129, 130, 131,
	132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 147, 148, 149, 150, 151, 152, 153, 154,
	155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 167, 168, 169, 170, 171, 172, 173, 174, 175,
	176, 177, 178, 179, 180, 181, 182, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 191, 192, 193, 194, 195,
	196, 197, 198, 198, 199, 200, 201, 202, 203, 203, 204, 205, 206, 207, 208, 208, 209, 210, 211, 212, 212, 213,
	214, 215, 216, 216, 217, 218, 219, 220, 220, 221, 222, 223, 223, 224, 225, 226, 226, 227, 228, 229, 229, 230,
	231, 232, 232, 233, 234, 235, 235, 236, 237, 237, 238, 239, 239, 240, 241, 242, 242, 243, 244, 244, 245, 246,
	246, 247, 248, 248, 249, 250, 250, 251, 252, 252, 253, 254, 254, 255, 256,
};

// BW1W120 00e84578 BW1M119 011c2a7c (LHCombined Release)
static HANDLE gProcess = NULL;
// BW1W120 00e8457c BW1M119 011c2a68 (LHCombined Release)
static FARPROC gGetProcessMemoryInfo = NULL;
// BW1W120 00e84580 BW1M119 011c2a6c (LHCombined Release)
static HMODULE gPsapi = NULL;
// BW1W120 00e84584 BW1M119 011c2a70 (LHCombined Release)
static int gProcessId = 0;
// BW1W120 00e84588 BW1M119 0138805c (LHCombined Release)
static MemProfileEntry LHMemSnapshots[MAX_MEM_PROFILE_ENTRIES] = {0};
// BW1W120 00e84ee8 BW1M119 013889bc (LHCombined Release)
static char gCommandLine[MAX_PATH] = {0};
// BW1W120 00e84fec BW1M119 01388dbc (LHCombined Release)
static char* gArgv[MAX_COMMAND_LINE_ARGS] = {0};

void getargs(int* argc, char*** argv)
{
	*argv = gArgv;
	strncpy(gCommandLine, GetCommandLineA(), sizeof(gCommandLine) - 1);
	*argc = 0;

	char* p = gCommandLine;
	if (*gCommandLine)
	{
		do
		{
			while (*p == '\t' || *p == ' ')
				p++;

			if (*p)
			{
				if (*p == '"')
				{
					p++;
					gArgv[*argc] = p;
					(*argc)++;
					while (*p && *p != '"')
						p++;
					if (*p == '"')
					{
						*p = '\0';
						p++;
					}
				}
				else
				{
					gArgv[*argc] = p;
					(*argc)++;
					while (*p && *p != '\t' && *p != ' ')
						p++;
					if (*p)
					{
						*p = '\0';
						p++;
					}
				}
			}
		} while (*p);
	}
}

DWORD LHGetCurrentMemoryUsage()
{
	PROCESS_MEMORY_COUNTERS  counters;
	DWORD                    countersSize;
	PROCESS_MEMORY_COUNTERS* countersPtr;

	if (gFirstMemoryQuery)
	{
		gProcessId = _getpid();
		gPsapi = LoadLibraryA("psapi");
		if (gPsapi == NULL)
			return 0;
		gGetProcessMemoryInfo = GetProcAddress(gPsapi, "GetProcessMemoryInfo");
		if (gGetProcessMemoryInfo == NULL)
			return 0;
		gProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, false, gProcessId);
		if (gProcess == NULL)
			return 0;
	}

	if (gGetProcessMemoryInfo == NULL)
		return 0;

	countersSize = sizeof(counters);
	countersPtr = &counters;
	__asm {
		push  countersSize
		push  countersPtr
		push  gProcess
		call  gGetProcessMemoryInfo
	}

	if (gFirstMemoryQuery)
	{
		LHMemSnapshots[0].Memory = counters.WorkingSetSize;
		LHMemSnapshots[0].Name = "Code Image";
		gFirstMemoryQuery = false;
	}
	return counters.WorkingSetSize;
}

void LHSnapshotMemoryUsage(char* name)
{
	LHMemSnapshots[gMemProfileCount].Name = name;
	LHMemSnapshots[gMemProfileCount].Memory = LHGetCurrentMemoryUsage();
}

void LHEndMemorySnap()
{
	MemProfileEntry* entry = &LHMemSnapshots[gMemProfileCount];
	entry->Memory = LHGetCurrentMemoryUsage() - entry->Memory;
	if (++gMemProfileCount >= MAX_MEM_PROFILE_ENTRIES - 1)
		gMemProfileCount--;
}

unsigned long LHRand(long max, unsigned long& seed)
{
	seed *= LH_RAND_MULTIPLIER;
	seed += LH_RAND_INCREMENT;
	unsigned long value = seed;
	__asm {
		ror   value, LH_RAND_ROTATION
	}
	seed = value;
	return seed % max;
}

uint16_t IntArcTan2_2048(long x, long y)
{
	uint16_t angle;

	__asm {
		mov   eax, x
		or    eax, eax
		jne   l_nonzero
		mov   ebx, y
		or    ebx, ebx
		jne   l_dispatch
		xor   ax, ax
		mov   angle, ax
		jmp   l_done
	l_nonzero:
		mov   ebx, y
	l_dispatch:
		or    eax, eax
		js    l_negative_x
		or    ebx, ebx
		js    l_negative_y
		cmp   eax, ebx
		jl    l_octant_1
		xchg  ebx, eax
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		add   ax, INT_ANGLE_QUARTER_TURN
		mov   angle, ax
		jmp   l_done
	l_octant_1:
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		neg   ax
		add   ax, INT_ANGLE_HALF_TURN
		mov   angle, ax
		jmp   l_done
	l_negative_y:
		neg   ebx
		cmp   eax, ebx
		jl    l_octant_2
		xchg  ebx, eax
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		neg   ax
		add   ax, INT_ANGLE_QUARTER_TURN
		mov   angle, ax
		jmp   l_done
	l_octant_2:
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		mov   angle, ax
		jmp   l_done
	l_negative_x:
		neg   eax
		or    ebx, ebx
		js    l_negative_both
		cmp   eax, ebx
		jl    l_octant_3
		xchg  ebx, eax
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		neg   ax
		add   ax, INT_ANGLE_FULL_TURN - INT_ANGLE_QUARTER_TURN
		mov   angle, ax
		jmp   l_done
	l_octant_3:
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		add   ax, INT_ANGLE_HALF_TURN
		mov   angle, ax
		jmp   l_done
	l_negative_both:
		neg   ebx
		cmp   eax, ebx
		jl    l_octant_4
		xchg  ebx, eax
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		add   ax, INT_ANGLE_FULL_TURN - INT_ANGLE_QUARTER_TURN
		mov   angle, ax
		jmp   l_done
	l_octant_4:
		shl   eax, 8
		xor   edx, edx
		div   ebx
		mov   ax, word ptr gIntArcTanTable[eax*2]
		neg   ax
		add   ax, INT_ANGLE_FULL_TURN
		mov   angle, ax
	l_done:
		and   angle, INT_ANGLE_MASK
		mov   ax, angle
	}
}

extern "C" float __cdecl Atan2Positive(float x, float y)
{
	float angle = atan2(y, x);
	if (angle < 0.0f)
		angle += TWO_PI;
	return angle;
}

void* operator new(size_t size, const char* file_name, uint32_t line)
{
	return calloc(size, 1);
}

void operator delete(void* block, const char* file_name, uint32_t line)
{
	free(block);
}
