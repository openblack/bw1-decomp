#ifndef BW1_DECOMP_TB_IME_IMPL_INCLUDED_H
#define BW1_DECOMP_TB_IME_IMPL_INCLUDED_H

#include <windows.h> /* For HWND, HRESULT */
#include <imm.h>     /* For HIMC */

#include <string> /* For std::wstring */
#include <vector> /* For std::vector */

#include <assert.h>    /* For static_assert */
#include <re_common.h> /* For bool32_t */
#include <stdint.h>    /* For uint8_t, uint32_t */

#define TB_IME_STRING_LENGTH        0x100
#define TB_IME_CANDIDATE_LIST_COUNT 32
#define TB_IME_NO_CANDIDATE_LIST    (-1)
#define TB_IME_WM_CHAR              (WM_USER + 0x10)

namespace slim
{
struct TbIMECandidateList
{
	unsigned int              UpdateCount; /* 0x0 */
	unsigned int              PageSize;    /* 0x4 */
	unsigned int              PageStart;   /* 0x8 */
	unsigned int              Selection;   /* 0xc */
	std::vector<std::wstring> Items;       /* 0x10 */
	unsigned int              Checksum;    /* 0x20 */

	// Inliner IL size: 57
	// BW1W120 inlined BW1M119 null
	TbIMECandidateList() : UpdateCount(0) {}
};
static_assert(sizeof(TbIMECandidateList) == 0x24, "Data type is of wrong size");

class TbIMEContext;

enum TB_IME_CANDIDATE_STATE
{
	TB_IME_CANDIDATE_STATE_CLOSED = 1,
	TB_IME_CANDIDATE_STATE_OPEN = 2,
};

enum TB_IME_FLAGS
{
	TB_IME_FLAGS_SET_CANDIDATE_SELECTION = 1 << 0,
	TB_IME_FLAGS_ALL = ~0,
};

class TbIMEImpl
{
public:
	TB_IME_CANDIDATE_STATE          CandidateState;                    /* 0x4 */
	wchar_t                         Composition[TB_IME_STRING_LENGTH]; /* 0x8 */
	wchar_t                         Result[TB_IME_STRING_LENGTH];      /* 0x208 */
	wchar_t                         Reading[TB_IME_STRING_LENGTH];     /* 0x408 */
	wchar_t                         Description[TB_IME_STRING_LENGTH]; /* 0x608 */
	std::vector<TbIMECandidateList> CandidateLists;                    /* 0x808 */
	bool                            Composing;                         /* 0x818 */
	uint32_t                        Flags;                             /* 0x81c */
	HWND                            Window;                            /* 0x820 */
	bool                            Active;                            /* 0x824 */
	HIMC                            Context;                           /* 0x828 */
	int                             CurrentCandidateList;              /* 0x82c */
	unsigned int                    CompositionMaxLength;              /* 0x830 */
	uint8_t                         field_0x834[0x100];

	// BW1W120 007f4810 BW1M119 null
	TbIMEImpl();
	// BW1W120 007f48a0 BW1M119 null
	virtual ~TbIMEImpl();

	// BW1W120 007f4980 BW1M119 null
	void StartComposition();
	// BW1W120 007f4990 BW1M119 null
	void EndComposition();
	// BW1W120 007f49a0 BW1M119 null
	wchar_t* GetComposition();
	// BW1W120 007f49b0 BW1M119 null
	void ReadComposition(HWND wnd);
	// BW1W120 007f4a00 BW1M119 null
	void ReadResult(HWND wnd);
	// BW1W120 007f4a50 BW1M119 null
	void ReadReading(HWND wnd);
	// BW1W120 007f4aa0 BW1M119 null
	void OnComposition(HWND wnd, WPARAM w, LPARAM l);
	// BW1W120 007f4c10 BW1M119 null
	void ClearCandidateLists();
	// BW1W120 007f4c90 BW1M119 null
	void ResetComposition();
	// BW1W120 007f4cf0 BW1M119 null
	LRESULT OnImeRequest(WPARAM request);
	// BW1W120 007f4d00 BW1M119 null
	bool32_t OnImeChar(HWND wnd, UINT character, LPARAM l);
	// BW1W120 007f4d90 BW1M119 null
	bool32_t OnChar(HWND wnd, UINT character, LPARAM l);
	// BW1W120 007f4e80 BW1M119 null
	void OnSetOpenStatus(HWND wnd);
	// BW1W120 007f4f40 BW1M119 null
	bool OnNotify(HWND wnd, WPARAM command, LPARAM l);
	// BW1W120 007f5040 BW1M119 null
	static HKL FindImeKeyboardLayout(HKL current);
	// BW1W120 007f5450 BW1M119 null
	void OnOpenCandidate(HWND wnd, LPARAM lists);
	// BW1W120 007f5670 BW1M119 null
	void OnCloseCandidate(HWND wnd, LPARAM lists);
	// BW1W120 007f57b0 BW1M119 null
	void OnChangeCandidate(HWND wnd, LPARAM lists);
	// BW1W120 007f5930 BW1M119 null
	bool32_t BuildCandidateList(TbIMEContext& context, DWORD index);
	// BW1W120 007f5e80 BW1M119 null
	wchar_t* Result_Get();
	// BW1W120 007f5ef0 BW1M119 null
	DWORD SetActiveKeyboardLayout(HKL layout);

	// BW1W120 007f5c10 BW1M119 null
	HRESULT Activate(HWND window);
	// BW1W120 007f5cc0 BW1M119 null
	void UnActivate();
	// BW1W120 007f51e0 BW1M119 null
	bool ProcessMessage(HWND wnd, UINT& msg, WPARAM& w, LPARAM& l, LRESULT& result);
	// BW1W120 007f5e70 BW1M119 null
	wchar_t* Composition_Get();
	// BW1W120 007f5e40 BW1M119 null
	void Composition_SetMaxLength(unsigned int length);
	// BW1W120 007f5d20 BW1M119 null
	void CandidateList_SetViewWindow(unsigned int first, unsigned int last, unsigned int selected);
	// BW1W120 007f5db0 BW1M119 null
	void CandidateList_SelectCandidate(unsigned int index);
	// BW1W120 007f5e20 BW1M119 null
	const TbIMECandidateList* CandidateList_Get() const;
	// BW1W120 007f5e90 BW1M119 null
	wchar_t* GetIMEDescription() const;
};
static_assert(sizeof(TbIMEImpl) == 0x934, "Data type is of wrong size");

struct TbIMEData
{
	TbIMEImpl          Impl;               /* 0x0 */
	TbIMECandidateList CandidateList;      /* 0x934 */
	bool               CandidateListValid; /* 0x958 */
	unsigned int       LastChecksum;       /* 0x95c */
};
static_assert(sizeof(TbIMEData) == 0x960, "Data type is of wrong size");
} // namespace slim

#endif /* BW1_DECOMP_TB_IME_IMPL_INCLUDED_H */
