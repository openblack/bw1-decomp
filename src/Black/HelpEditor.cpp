#include "HelpEditor.h"

#include <Lionhead/LH3DLib/development/LHRegion.h>
#include <Lionhead/LHDialogLib/version_1.0/LHDialogLib.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "EditorIconPDM.h"
#include "EditorIconStrip.h"
#include "HelpSystem.h"

#define HELP_EDITOR_EDIT_BOX_BUFFER_SIZE 300

static char* HelpEditorPDMNames[] = {
	"SET>\t\t",
};

static LHRegion DefaultHelpEditorRegion(0, 0, 90, 18);
static uint32_t UnusedStatic[2] = {0};

HelpEditor::HelpEditor()
{
	Changed = false;
	SetHelp = false;
	Strip = NEW(21) PDMStrip(0);
	EditorIconPDM* pdm = Strip->AddPDM(HelpEditorPDMNames[0], 0, 0);
	if (pdm != NULL)
	{
		pdm->AddBool("Set", SetHelp, NULL, 0);
	}
}

HelpEditor::~HelpEditor()
{
	if (Strip != NULL)
	{
		delete Strip;
	}
}

void HelpEditor::InitialiseIcons() {}

void HelpEditor::ReleaseIcons() {}

void HelpEditor::Process()
{
	Changed |= Strip->Process();
	if (SetHelp)
	{
		char buffer[HELP_EDITOR_EDIT_BOX_BUFFER_SIZE + 1];
		LHEditBox("Set Help", "Prompt", "Default text", HELP_EDITOR_EDIT_BOX_BUFFER_SIZE, buffer);
		SetHelp = false;
	}
}

void HelpEditor::Draw()
{
	Strip->Draw(false);
}

int HelpEditor::ProcessHand(const MapCoords& coords, int, int)
{
	return HELP_INTERFACE_RESULT_RESET;
}

EditorIconPDM* HelpEditor::GetPDM(int index)
{
	return dynamic_cast<EditorIconPDM*>(Strip->FindPDM(HelpEditorPDMNames[index]));
}
