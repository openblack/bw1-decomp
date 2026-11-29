#include <windows.h>

#include "LHSystem.h" /* For struct slim::TbIME */

#include <re_common.h> /* For ARRAY_SIZE */

#include "TbIMEImpl.h"

namespace slim
{
TbIME::TbIME()
{
	Data = new TbIMEData;
}

TbIME::~TbIME()
{
	delete Data;
}

void TbIME::Activate(void* window)
{
	Data->Impl.Activate((HWND)window);
}

void TbIME::UnActivate()
{
	Data->Impl.UnActivate();
}

bool TbIME::ProcessMessage(HWND wnd, UINT& msg, WPARAM& w, LPARAM& l, LRESULT& result)
{
	return Data->Impl.ProcessMessage(wnd, msg, w, l, result);
}

wchar_t* TbIME::Composition_Get()
{
	return Data->Impl.Composition_Get();
}

void TbIME::Composition_SetMaxLength(unsigned int length)
{
	Data->Impl.Composition_SetMaxLength(length);
}

wchar_t* TbIME::CandidateList_GetItem(unsigned int index)
{
	if (Data->CandidateListValid && index < Data->CandidateList.Items.size())
		return (wchar_t*)Data->CandidateList.Items[index].c_str();
	return NULL;
}

int TbIME::CandidateList_GetSelectIdx()
{
	if (Data->CandidateListValid)
		return Data->CandidateList.Selection;
	return 0;
}

void TbIME::CandidateList_SetViewWindow(unsigned int first, unsigned int last, unsigned int selected)
{
	if (!Data->CandidateListValid || Data->CandidateList.PageStart != first ||
	    selected != Data->CandidateList.Selection)
		Data->Impl.CandidateList_SetViewWindow(first, last, selected);
}

void TbIME::CandidateList_SelectCandidate(unsigned int index)
{
	Data->Impl.CandidateList_SelectCandidate(index);
	Data->CandidateListValid = false;
}

bool TbIME::CandidateList_HasContentsChanged()
{
	const TbIMECandidateList* list = Data->Impl.CandidateList_Get();
	if (list != NULL)
	{
		if (!Data->CandidateListValid || list->UpdateCount != Data->CandidateList.UpdateCount)
		{
			Data->CandidateList = *list;
			Data->CandidateListValid = true;
		}
	}
	else
	{
		Data->CandidateListValid = false;
	}
	bool changed = Data->CandidateListValid ? list->Checksum == Data->CandidateList.Checksum : false;
	Data->LastChecksum = Data->CandidateList.Checksum;
	return changed;
}

int TbIME::CandidateList_GetSize()
{
	const TbIMECandidateList* list = Data->Impl.CandidateList_Get();
	if (list != NULL)
	{
		if (!Data->CandidateListValid || list->UpdateCount != Data->CandidateList.UpdateCount)
		{
			Data->CandidateList = *list;
			if (Data->LastChecksum == 0)
				Data->LastChecksum = Data->CandidateList.Checksum;
			Data->CandidateListValid = true;
		}
	}
	else
	{
		Data->LastChecksum = 0;
		Data->CandidateListValid = false;
	}
	if (Data->CandidateListValid)
		return Data->CandidateList.Items.size();
	return 0;
}

wchar_t* TbIME::GetIMEDescription() const
{
	return Data->Impl.GetIMEDescription();
}

wchar_t TbIME::ConvertCHAR8toCHAR16(char c)
{
	char    multiByte[2] = {c, '\0'};
	wchar_t wide[2] = {0, 0};
	if (MultiByteToWideChar(CP_ACP, 0, multiByte, -1, wide, ARRAY_SIZE(wide)) > 0)
		return wide[0];
	return 0;
}

void TbIME::DisableDefaultIme(void* window)
{
	ImmAssociateContext((HWND)window, NULL);
}
} // namespace slim
