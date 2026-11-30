#include "TbIMEImpl.h"

#include <algorithm> /* For std::find, std::rotate */
#include <memory>    /* For std::auto_ptr */

namespace slim
{
struct TbIMECompositionStringName
{
	DWORD       Index;
	const char* Name;
};

#define TB_IME_COMPOSITION_STRING_COUNT 6
#define TB_IME_TRAIL_BYTE_TRIES         10
#define TB_IME_MESSAGE_PUMP_LIMIT       200

struct TbIMECompositionString
{
	DWORD Index;
	char  Buffer[TB_IME_STRING_LENGTH];
	LONG  Length;
};

class TbIMEContext
{
public:
	HWND Window;
	HIMC Context;

	// BW1W120 007f45d0 BW1M119 null
	TbIMEContext(HWND window);
	// BW1W120 007f45f0 BW1M119 null
	~TbIMEContext();

	// BW1W120 007f4610 BW1M119 null
	LONG GetCompositionString(DWORD index, wchar_t* buffer, int length);
	// BW1W120 007f4660 BW1M119 null
	bool32_t SetCompositionString(DWORD index, const wchar_t* composition, int composition_length,
	                              const wchar_t* reading, int reading_length);
	// BW1W120 007f4710 BW1M119 null
	void SetCandidatePageView(DWORD index, DWORD first, DWORD last);
	// BW1W120 007f4740 BW1M119 null
	void SetCandidateSelection(DWORD index, DWORD selection);
	// BW1W120 007f4750 BW1M119 null
	void SelectCandidate(DWORD index, DWORD selection);
	// BW1W120 007f4780 BW1M119 null
	BOOL NotifyIME(DWORD action, DWORD index, DWORD value);
	// BW1W120 007f47a0 BW1M119 null
	BOOL GetOpenStatus();
	// BW1W120 007f47b0 BW1M119 null
	BOOL SetOpenStatus(bool32_t open);
	// BW1W120 007f47d0 BW1M119 null
	BOOL SetCompositionWindow(COMPOSITIONFORM* form);
	// BW1W120 007f47f0 BW1M119 null
	DWORD GetCandidateList(DWORD index, CANDIDATELIST* list, DWORD length);
};

// BW1W120 007f4570 BW1M119 null
int MultiByteToWide(wchar_t* dst, const char* src, int length);
// BW1W120 007f45a0 BW1M119 null
int WideToMultiByte(char* dst, const wchar_t* src, int length);

// BW1W120 00c36a50 BW1M119 null
TbIMECompositionStringName CompositionStringNames[] = {
	{GCS_COMPSTR, "GCS_COMPSTR"},                   //
	{GCS_CURSORPOS, "GCS_SETCURSORPOS"},            //
	{GCS_COMPATTR, "GCS_COMPATTR"},                 //
	{GCS_RESULTSTR, "GCS_RESULTSTR"},               //
	{GCS_COMPCLAUSE, "GCS_COMPCLAUSE"},             //
	{GCS_RESULTCLAUSE, "GCS_RESULTCLAUSE"},         //
	{GCS_COMPREADSTR, "GCS_COMPREADSTR"},           //
	{GCS_RESULTREADSTR, "GCS_RESULTREADSTR"},       //
	{GCS_COMPREADATTR, "GCS_COMPREADATTR"},         //
	{GCS_RESULTREADCLAUSE, "GCS_RESULTREADCLAUSE"}, //
	{GCS_COMPREADCLAUSE, "GCS_COMPREADCLAUSE"},     //
	{0, ""},                                        //
};

// BW1W120 00c36ab0 BW1M119 null
TbIMECompositionString CompositionStrings[TB_IME_COMPOSITION_STRING_COUNT] = {
	{GCS_COMPSTR},        //
	{GCS_COMPCLAUSE},     //
	{GCS_COMPATTR},       //
	{GCS_COMPREADSTR},    //
	{GCS_COMPREADCLAUSE}, //
	{GCS_COMPREADATTR},   //
};

// BW1W120 009a22bc BW1M119 null
static const unsigned int MaxCompositionLength = TB_IME_STRING_LENGTH;
// BW1W120 009a22c0 BW1M119 null
static const wchar_t PhoneticIMEDescription[] = L"\x6ce8\x97f3\x8f38\x5165\x6cd5 4.1 \x7248";

int MultiByteToWide(wchar_t* dst, const char* src, int length)
{
	int result = MultiByteToWideChar(CP_ACP, 0, src, -1, dst, length - 1);
	dst[TB_IME_STRING_LENGTH - 1] = 0;
	return result;
}

int WideToMultiByte(char* dst, const wchar_t* src, int length)
{
	int result = WideCharToMultiByte(CP_ACP, 0, src, -1, dst, length - 1, NULL, NULL);
	dst[TB_IME_STRING_LENGTH - 1] = 0;
	return result;
}

TbIMEContext::TbIMEContext(HWND window) : Window(window), Context(ImmGetContext(window)) {}

TbIMEContext::~TbIMEContext()
{
	if (Context != NULL)
		ImmReleaseContext(Window, Context);
}

LONG TbIMEContext::GetCompositionString(DWORD index, wchar_t* buffer, int length)
{
	char multiByte[TB_IME_STRING_LENGTH * 2];
	LONG result = ImmGetCompositionStringA(Context, index, multiByte, sizeof(multiByte));
	if (result < 0)
		return result;
	multiByte[result] = '\0';
	return MultiByteToWide(buffer, multiByte, length);
}

bool32_t TbIMEContext::SetCompositionString(DWORD index, const wchar_t* composition, int composition_length,
                                            const wchar_t* reading, int reading_length)
{
	char  compositionBuffer[TB_IME_STRING_LENGTH];
	char  readingBuffer[TB_IME_STRING_LENGTH];
	char* readingString = NULL;
	char* compositionString = NULL;
	DWORD compositionLength = 0;
	DWORD readingLength = 0;
	if (composition != NULL)
	{
		int converted = WideToMultiByte(compositionBuffer, composition, sizeof(compositionBuffer));
		if (converted < 0)
			return false;
		compositionString = compositionBuffer;
		compositionLength = converted;
	}
	if (reading != NULL)
	{
		int converted = WideToMultiByte(readingBuffer, reading, sizeof(readingBuffer));
		if (converted < 0)
			return false;
		readingString = readingBuffer;
		readingLength = converted;
	}
	return ImmSetCompositionStringA(Context, index, compositionString, compositionLength, readingString, readingLength);
}

void TbIMEContext::SetCandidatePageView(DWORD index, DWORD first, DWORD last)
{
	NotifyIME(NI_SETCANDIDATE_PAGESIZE, index, last - first);
	NotifyIME(NI_SETCANDIDATE_PAGESTART, index, first);
}

void TbIMEContext::SetCandidateSelection(DWORD index, DWORD selection) {}

void TbIMEContext::SelectCandidate(DWORD index, DWORD selection)
{
	NotifyIME(NI_SELECTCANDIDATESTR, index, selection);
	NotifyIME(NI_CLOSECANDIDATE, index, 0);
}

BOOL TbIMEContext::NotifyIME(DWORD action, DWORD index, DWORD value)
{
	return ImmNotifyIME(Context, action, index, value);
}

BOOL TbIMEContext::GetOpenStatus()
{
	return ImmGetOpenStatus(Context);
}

BOOL TbIMEContext::SetOpenStatus(bool32_t open)
{
	return ImmSetOpenStatus(Context, open);
}

BOOL TbIMEContext::SetCompositionWindow(COMPOSITIONFORM* form)
{
	return ImmSetCompositionWindow(Context, form);
}

DWORD TbIMEContext::GetCandidateList(DWORD index, CANDIDATELIST* list, DWORD length)
{
	return ImmGetCandidateListA(Context, index, list, length);
}

TbIMEImpl::TbIMEImpl()
	: Composing(false), Window(NULL), Active(false), Context(NULL), CurrentCandidateList(TB_IME_NO_CANDIDATE_LIST)
{
	Composition[0] = 0;
	Result[0] = 0;
	Description[0] = 0;
	Reading[0] = 0;
}

TbIMEImpl::~TbIMEImpl()
{
	if (Context != NULL)
	{
		if (Active && Window != NULL)
			ImmAssociateContext(Window, NULL);
		ImmDestroyContext(Context);
	}
}

void TbIMEImpl::StartComposition()
{
	Composing = true;
}

void TbIMEImpl::EndComposition()
{
	Composing = false;
	Composition[0] = 0;
}

wchar_t* TbIMEImpl::GetComposition()
{
	return Composition;
}

void TbIMEImpl::ReadComposition(HWND wnd)
{
	TbIMEContext context(wnd);
	if (context.Context != NULL)
	{
		if (context.GetCompositionString(GCS_COMPSTR, Composition, TB_IME_STRING_LENGTH) < 0)
			Composition[0] = 0;
	}
}

void TbIMEImpl::ReadResult(HWND wnd)
{
	TbIMEContext context(wnd);
	if (context.Context != NULL)
	{
		if (context.GetCompositionString(GCS_RESULTSTR, Result, TB_IME_STRING_LENGTH) < 0)
			Result[0] = 0;
	}
}

void TbIMEImpl::ReadReading(HWND wnd)
{
	TbIMEContext context(wnd);
	if (context.Context != NULL)
	{
		if (context.GetCompositionString(GCS_COMPREADSTR, Reading, TB_IME_STRING_LENGTH) < 0)
			Reading[0] = 0;
	}
}

void TbIMEImpl::OnComposition(HWND wnd, WPARAM w, LPARAM l)
{
	static bool restoring = false;
	if (restoring)
		return;

	ReadReading(wnd);
	if (l & GCS_RESULTSTR)
	{
		ReadResult(wnd);
		ReadComposition(wnd);
	}
	else if (l & GCS_COMPSTR)
	{
		ReadComposition(wnd);
	}
	else if (l & GCS_COMPREADSTR)
	{
		ReadReading(wnd);
	}
	else
	{
		if (l == 0)
			Composition[0] = 0;
		return;
	}

	TbIMEContext context(wnd);
	if (context.Context == NULL)
		return;

	if (wcslen(Composition) > CompositionMaxLength)
	{
		restoring = true;
		ImmSetCompositionStringA(context.Context, SCS_SETSTR, CompositionStrings[0].Buffer,
		                         CompositionStrings[0].Length, CompositionStrings[3].Buffer,
		                         CompositionStrings[3].Length);
		ImmSetCompositionStringA(context.Context, SCS_CHANGECLAUSE, CompositionStrings[1].Buffer,
		                         CompositionStrings[1].Length, CompositionStrings[4].Buffer,
		                         CompositionStrings[4].Length);
		ImmSetCompositionStringA(context.Context, SCS_CHANGEATTR, CompositionStrings[2].Buffer,
		                         CompositionStrings[2].Length, CompositionStrings[5].Buffer,
		                         CompositionStrings[5].Length);
		restoring = false;
		ReadComposition(wnd);
	}

	for (int i = 0; i < TB_IME_COMPOSITION_STRING_COUNT; i++)
		CompositionStrings[i].Length =
			ImmGetCompositionStringA(context.Context, CompositionStrings[i].Index, CompositionStrings[i].Buffer,
		                             sizeof(CompositionStrings[i].Buffer));
}

void TbIMEImpl::ClearCandidateLists()
{
	CandidateLists.clear();
	Composition[0] = 0;
}

void TbIMEImpl::ResetComposition()
{
	ClearCandidateLists();
	TbIMEContext context(Window);
	if (context.Context == NULL)
		return;
	if (context.GetOpenStatus())
	{
		context.SetOpenStatus(false);
		context.SetOpenStatus(true);
	}
}

LRESULT TbIMEImpl::OnImeRequest(WPARAM request)
{
	return 0;
}

bool32_t TbIMEImpl::OnImeChar(HWND wnd, UINT character, LPARAM l)
{
	WORD     code = (WORD)character;
	uint32_t multiByte;
	if (code & 0xff00)
		multiByte = (code & 0xff) << 8 | code >> 8;
	else
		multiByte = code;
	wchar_t wide = 0;
	if (MultiByteToWideChar(CP_ACP, 0, (char*)&multiByte, strlen((char*)&multiByte), &wide, 1) == 1)
		SendMessageA(wnd, TB_IME_WM_CHAR, wide, l);
	return true;
}

bool32_t TbIMEImpl::OnChar(HWND wnd, UINT character, LPARAM l)
{
	bool32_t result = true;
	if (IsDBCSLeadByte((BYTE)character))
	{
		MSG msg;
		int tries = TB_IME_TRAIL_BYTE_TRIES;
		while (!PeekMessageA(&msg, wnd, WM_CHAR, WM_CHAR, PM_REMOVE))
		{
			if (--tries == 0)
				return true;
		}
		WORD    multiByte = MAKEWORD(character, msg.wParam);
		wchar_t wide = 0;
		if (MultiByteToWideChar(CP_ACP, 0, (char*)&multiByte, sizeof(multiByte), &wide, 1) == 1)
			SendMessageA(wnd, TB_IME_WM_CHAR, wide, l);
	}
	else
	{
		result = false;
	}
	return result;
}

void TbIMEImpl::OnSetOpenStatus(HWND wnd)
{
	TbIMEContext context(wnd);
	if (context.Context == NULL)
		return;
	if (!context.GetOpenStatus())
	{
		ClearCandidateLists();
		COMPOSITIONFORM point;
		point.dwStyle = CFS_POINT;
		point.ptCurrentPos.x = 0;
		point.ptCurrentPos.y = 0;
		context.SetCompositionWindow(&point);
	}
	COMPOSITIONFORM rect;
	rect.dwStyle = CFS_RECT;
	rect.ptCurrentPos.x = 0;
	rect.ptCurrentPos.y = 0;
	rect.rcArea.bottom = 0;
	rect.rcArea.top = 0;
	rect.rcArea.left = 0;
	rect.rcArea.right = 0;
	context.SetCompositionWindow(&rect);
}

bool TbIMEImpl::OnNotify(HWND wnd, WPARAM command, LPARAM l)
{
	switch (command)
	{
	case IMN_OPENCANDIDATE: {
		OnOpenCandidate(wnd, l);
		MSG msg;
		int limit = TB_IME_MESSAGE_PUMP_LIMIT;
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (limit-- == 0)
				return true;
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
		return true;
	}
	case IMN_CLOSECANDIDATE:
		OnCloseCandidate(wnd, l);
		return true;
	case IMN_CHANGECANDIDATE:
		OnChangeCandidate(wnd, l);
		return true;
	case IMN_SETOPENSTATUS:
		OnSetOpenStatus(wnd);
		return true;
	}
	return false;
}

HKL TbIMEImpl::FindImeKeyboardLayout(HKL current)
{
	HKL result = NULL;
	int count = GetKeyboardLayoutList(0, NULL);
	if (count != 0)
	{
		std::vector<HKL> layouts(count);
		layouts.resize(count);
		GetKeyboardLayoutList(count, layouts.begin());
		std::vector<HKL>::iterator it = std::find(layouts.begin(), layouts.end(), current);
		if (it != layouts.end())
		{
			std::rotate(layouts.begin(), it, layouts.end());
			for (it = layouts.begin(); it != layouts.end(); ++it)
			{
				if ((ImmGetProperty(*it, IGP_PROPERTY) & (IME_PROP_AT_CARET | IME_PROP_SPECIAL_UI)) !=
				    (IME_PROP_AT_CARET | IME_PROP_SPECIAL_UI))
					break;
			}
			if (it != layouts.end())
				result = *it;
		}
	}
	return result;
}

bool TbIMEImpl::ProcessMessage(HWND wnd, UINT& msg, WPARAM& w, LPARAM& l, LRESULT& result)
{
	bool callDefault = true;
	switch (msg)
	{
	case WM_INPUTLANGCHANGEREQUEST: {
		HKL layout = FindImeKeyboardLayout((HKL)l);
		if (layout == NULL)
			callDefault = false;
		else
			l = (LPARAM)layout;
		break;
	}
	case WM_INPUTLANGCHANGE:
		SetActiveKeyboardLayout((HKL)l);
	case WM_IME_COMPOSITION:
		OnComposition(wnd, w, l);
		if (!(l & GCS_RESULTSTR))
		{
			result = 1;
			callDefault = false;
		}
		break;
	case WM_CHAR:
		if (OnChar(wnd, (WORD)w, l))
		{
			result = 1;
			callDefault = false;
		}
		break;
	case WM_IME_STARTCOMPOSITION:
		StartComposition();
		break;
	case WM_IME_ENDCOMPOSITION:
		EndComposition();
		break;
	case WM_IME_SETCONTEXT:
		l &= ~ISC_SHOWUIALL;
		break;
	case WM_IME_NOTIFY:
		result = 1;
		callDefault = !OnNotify(wnd, w, l);
		break;
	case WM_IME_CHAR:
		if (OnImeChar(wnd, (WORD)w, l))
		{
			result = 1;
			callDefault = false;
		}
		break;
	}
	return callDefault;
}

void TbIMEImpl::OnOpenCandidate(HWND wnd, LPARAM lists)
{
	TbIMEContext context(wnd);
	if (context.Context == NULL)
		return;
	CandidateLists.resize(TB_IME_CANDIDATE_LIST_COUNT);
	for (DWORD i = 0; i < TB_IME_CANDIDATE_LIST_COUNT; i++)
	{
		if ((1 << i) & lists && BuildCandidateList(context, i))
		{
			CandidateState = TB_IME_CANDIDATE_STATE_OPEN;
			CurrentCandidateList = i;
		}
	}
}

void TbIMEImpl::OnCloseCandidate(HWND wnd, LPARAM lists)
{
	int index = 0;
	for (std::vector<TbIMECandidateList>::iterator it = CandidateLists.begin(); it != CandidateLists.end();
	     ++index, ++it)
	{
		if ((1 << index) & lists)
		{
			if (index == CurrentCandidateList)
				CurrentCandidateList = TB_IME_NO_CANDIDATE_LIST;
			it->Items.clear();
		}
	}
	CandidateState = TB_IME_CANDIDATE_STATE_CLOSED;
}

void TbIMEImpl::OnChangeCandidate(HWND wnd, LPARAM lists)
{
	TbIMEContext context(wnd);
	CandidateLists.resize(TB_IME_CANDIDATE_LIST_COUNT);
	for (DWORD i = 0; i < TB_IME_CANDIDATE_LIST_COUNT; i++)
	{
		if ((1 << i) & lists && BuildCandidateList(context, i))
		{
			CandidateState = TB_IME_CANDIDATE_STATE_OPEN;
			CurrentCandidateList = i;
			break;
		}
	}
}

// Inliner IL size: 22
// BW1W120 inlined BW1M119 null
inline uint32_t RotateLeft(uint32_t value, int shift)
{
	int count = shift;
	__asm
	{
		mov cl, byte ptr count
		rol value, cl
	}
	return value;
}

// Inliner IL size: 51
// BW1W120 inlined BW1M119 null
inline uint32_t Checksum(uint32_t sum, const wchar_t* first, const wchar_t* last)
{
	for (; first != last; ++first)
		sum = RotateLeft(sum, 1) ^ *first;
	return sum;
}

bool32_t TbIMEImpl::BuildCandidateList(TbIMEContext& context, DWORD index)
{
	uint32_t checksum = 0;
	bool32_t result = false;
	CandidateLists[index].Items.clear();
	CandidateLists[index].UpdateCount++;
	DWORD size = context.GetCandidateList(index, NULL, 0);
	if (size != 0)
	{
		std::auto_ptr<CANDIDATELIST> list((CANDIDATELIST*)new char[size]);
		context.GetCandidateList(index, list.get(), size);
		CandidateLists[index].PageSize = list->dwPageSize;
		CandidateLists[index].Selection = list->dwSelection;
		CandidateLists[index].PageStart = list->dwPageStart;
		DWORD* offset = list->dwOffset;
		for (DWORD i = 0; i < list->dwCount; i++)
		{
			wchar_t buffer[TB_IME_STRING_LENGTH];
			if (MultiByteToWide(buffer, (char*)list.get() + *offset++, TB_IME_STRING_LENGTH))
			{
				CandidateLists[index].Items.push_back(std::wstring(buffer));
				checksum = Checksum(checksum, buffer, buffer + wcslen(buffer));
			}
			else
			{
				CandidateLists[index].Items.push_back(std::wstring(L""));
			}
		}
		CandidateLists[index].Checksum = checksum;
		result = true;
	}
	return result;
}

HRESULT TbIMEImpl::Activate(HWND window)
{
	if (Window != NULL)
		return E_FAIL;
	if (Context == NULL)
		Context = ImmCreateContext();
	ImmAssociateContext(window, Context);
	CompositionMaxLength = MaxCompositionLength;
	Window = window;
	SetActiveKeyboardLayout(GetKeyboardLayout(0));
	TbIMEContext context(Window);
	if (context.Context != NULL)
		context.NotifyIME(NI_COMPOSITIONSTR, CPS_CANCEL, 0);
	Active = true;
	return S_OK;
}

void TbIMEImpl::UnActivate()
{
	Active = false;
	if (Window != NULL)
	{
		TbIMEContext context(Window);
		if (context.Context != NULL)
			context.SetOpenStatus(false);
		ImmAssociateContext(Window, NULL);
		Window = NULL;
		Composition[0] = 0;
	}
}

void TbIMEImpl::CandidateList_SetViewWindow(unsigned int first, unsigned int last, unsigned int selected)
{
	TbIMEContext context(Window);
	if (context.Context != NULL)
	{
		context.SetCandidatePageView(CurrentCandidateList, first, last);
		if (Flags & TB_IME_FLAGS_SET_CANDIDATE_SELECTION)
			context.SetCandidateSelection(CurrentCandidateList, selected);
	}
}

void TbIMEImpl::CandidateList_SelectCandidate(unsigned int index)
{
	TbIMEContext context(Window);
	if (context.Context != NULL)
		context.SelectCandidate(CurrentCandidateList, index);
}

const TbIMECandidateList* TbIMEImpl::CandidateList_Get() const
{
	if (CurrentCandidateList == TB_IME_NO_CANDIDATE_LIST)
		return NULL;
	return &CandidateLists[CurrentCandidateList];
}

void TbIMEImpl::Composition_SetMaxLength(unsigned int length)
{
	CompositionMaxLength = std::_cpp_min(MaxCompositionLength, length);
}

wchar_t* TbIMEImpl::Composition_Get()
{
	return Composition;
}

wchar_t* TbIMEImpl::Result_Get()
{
	return Result;
}

wchar_t* TbIMEImpl::GetIMEDescription() const
{
	static wchar_t description[TB_IME_STRING_LENGTH];
	char           multiByte[TB_IME_STRING_LENGTH];
	HKL            layout = GetKeyboardLayout(0);
	if (ImmGetDescriptionA(layout, multiByte, sizeof(multiByte)))
		MultiByteToWide(description, multiByte, TB_IME_STRING_LENGTH);
	else
		description[0] = 0;
	return description;
}

DWORD TbIMEImpl::SetActiveKeyboardLayout(HKL layout)
{
	char multiByte[TB_IME_STRING_LENGTH];
	ImmGetDescriptionA(layout, multiByte, sizeof(multiByte));
	MultiByteToWide(Description, multiByte, TB_IME_STRING_LENGTH);
	Flags = TB_IME_FLAGS_ALL;
	if (wcscmp(Description, PhoneticIMEDescription) == 0)
		Flags &= ~TB_IME_FLAGS_SET_CANDIDATE_SELECTION;
	return ImmGetProperty(layout, IGP_PROPERTY);
}
} // namespace slim
