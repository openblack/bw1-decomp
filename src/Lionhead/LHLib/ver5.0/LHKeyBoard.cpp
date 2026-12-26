#include <windows.h>

#include <Lionhead/LHLib/ver5.0/LHKey.h>    /* For LH_MOD_SHIFT, LH_MOD_CTRL, LH_MOD_ALT */
#include <Lionhead/LHLib/ver5.0/LHReturn.h> /* For enum LH_RETURN */
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For struct LHKeyboard, struct LHSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>    /* For LHKeyToAsciiTable */

const unsigned short LH_MOD_SHIFT = LHKEYMOD_SHIFT;
const unsigned short LH_MOD_CTRL = LHKEYMOD_CTRL;
const unsigned short LH_MOD_ALT = LHKEYMOD_ALT;

CRITICAL_SECTION KeyboardControl;
// BW1W120 00e8c110 BW1M119 01369174 (LHCombined Release)
int PublicInKey;

// clang-format off
char LHKeyToAsciiTable[LH_KEY_TO_ASCII_TABLE_SIZE] = {
	0,    0,    '1',  '2',  '3',    '4',  '5',  '6',  '7',  '8',  '9',  '0',  '-',  '=',  '\b', '\t',
	'q',  'w',  'e',  'r',  't',    'y',  'u',  'i',  'o',  'p',  '[',  ']',  0,    0,    'a',  's',
	'd',  'f',  'g',  'h',  'j',    'k',  'l',  ';',  '\'', '`',  0,    '#',  'z',  'x',  'c',  'v',
	'b',  'n',  'm',  ',',  '.',    '/',  0,    '*',  0,    ' ',  0,    0,    0,    0,    0,    0,
	0,    0,    0,    0,    0,      0,    0,    0,    0,    0,    '-',  0,    0,    0,    '+',  0,
	0,    0,    0,    0,    0,      0,    '\\', 0,    0,    0,    0,    0,    0,    0,    0,    0,
	'/',  0,    0,    '(',  ')',    '/',  '*',  0,    0,    0,    0,    0,    0,    0,    0,    0,
	0,    '.',  0,    0,    0,      0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
	0,    0,    '!',  '"',  '\x9c', '$',  '%',  '^',  '&',  '*',  '(',  ')',  '_',  '+',  '\b', '\t',
	'Q',  'W',  'E',  'R',  'T',    'Y',  'U',  'I',  'O',  'P',  '{',  '}',  0,    0,    'A',  'S',
	'D',  'F',  'G',  'H',  'J',    'K',  'L',  ':',  '@',  '~',  0,    '~',  'Z',  'X',  'C',  'V',
	'B',  'N',  'M',  '<',  '>',    '?',  0,    '*',  0,    ' ',  0,    0,    0,    0,    0,    0,
	0,    0,    0,    0,    0,      0,    0,    0,    0,    0,    '-',  0,    0,    0,    '+',  0,
	0,    0,    0,    0,    0,      0,    '|',  0,    0,    0,    0,    0,    0,    0,    0,    0,
	'/',  0,    0,    '(',  ')',    '/',  '*',  0,    0,    0,    0,    0,    0,    0,    0,    0,
	0,    '.',  0,    0,    0,      0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
};
// clang-format on

void LHResetKeyboard()
{
	memset(LHSystem::GetKeyboard().KeyState, 0, sizeof(LHSystem::GetKeyboard().KeyState) - 1);
	LHSystem::GetKeyboard().ModifierFlags = 0;
}

unsigned char LHKeyboard::LHKeyToAscii(LH_KEY key, bool32_t shift)
{
	return LHKeyToAsciiTable[key | (shift ? LH_KEY_TO_ASCII_SHIFT_OFFSET : 0)];
}

void LHKeyboard::ProcessKeyboard(unsigned short msg, long key_data)
{
	uint8_t scancode = (uint8_t)(key_data >> 16);
	if (key_data & LH_KEY_DATA_EXTENDED)
		scancode += LH_KEY_SCAN_EXTENDED_OFFSET;
	ModifierFlags = 0;
	if (key_data & LH_KEY_DATA_RELEASED)
	{
		KeyState[scancode] = false;
		if (scancode == LH_KEY_SCAN_LSHIFT)
		{
			if (KeyState[LH_KEY_SCAN_RSHIFT])
				KeyState[LH_KEY_SCAN_RSHIFT] = false;
		}
		else if (scancode == LH_KEY_SCAN_RSHIFT)
		{
			if (KeyState[LH_KEY_SCAN_LSHIFT])
				KeyState[LH_KEY_SCAN_RSHIFT] = false;
		}
		if (KeyState[LH_KEY_SCAN_LSHIFT] || KeyState[LH_KEY_SCAN_RSHIFT])
			ModifierFlags |= LH_KEY_MODIFIER_SHIFT;
		if (KeyState[LH_KEY_SCAN_LCTRL] || KeyState[LH_KEY_SCAN_RCTRL])
			ModifierFlags |= LH_KEY_MODIFIER_CTRL;
		if (KeyState[LH_KEY_SCAN_LALT] || KeyState[LH_KEY_SCAN_RALT])
			ModifierFlags |= LH_KEY_MODIFIER_ALT;
		CurrentKey = KB_NONE;
	}
	else
	{
		KeyState[scancode] = true;
		if (KeyState[LH_KEY_SCAN_LSHIFT] || KeyState[LH_KEY_SCAN_RSHIFT])
			ModifierFlags |= LH_KEY_MODIFIER_SHIFT;
		if (KeyState[LH_KEY_SCAN_LCTRL] || KeyState[LH_KEY_SCAN_RCTRL])
			ModifierFlags |= LH_KEY_MODIFIER_CTRL;
		if (KeyState[LH_KEY_SCAN_LALT] || KeyState[LH_KEY_SCAN_RALT])
			ModifierFlags |= LH_KEY_MODIFIER_ALT;
		CurrentKey = (LH_KEY)scancode;
		if (StringActive)
			StringCollect((LH_KEY)scancode);
		SetKeyValue();
	}
	PublicInKey = CurrentKey;
	if (Callback)
		Callback(msg, (LH_KEY)scancode, ModifierFlags, (uint16_t)(((uint32_t)key_data >> 30) & 1), CallbackContext);
}

void LHKeyboard::StartString(unsigned long max_length, LH_KEY end_key)
{
	memset(StringBuffer, 0, sizeof(StringBuffer));
	if (max_length < sizeof(StringBuffer) - 1)
		StringMax = max_length;
	else
		StringMax = sizeof(StringBuffer) - 1;
	StringEndKey = end_key;
	StringActive = true;
	StringLen = 0;
}

void LHKeyboard::StringCollect(LH_KEY key)
{
	if (key == StringEndKey)
	{
		StringActive = false;
	}
	else if (key == KB_BACKSPACE && StringLen > 0)
	{
		--StringLen;
		StringBuffer[StringLen] = 0;
	}
	else if (StringLen < StringMax)
	{
		StringBuffer[StringLen] = LHKeyToAscii(key, false);
		++StringLen;
	}
}

void LHKeyboard::StopString()
{
	StringActive = false;
}

void LHKeyboard::RestartString()
{
	StringActive = true;
}

int LHKeyboard::GetKeyValue(LH_KEY& key, unsigned char& mod)
{
	unsigned int read = RingRead;
	if (read != RingWrite)
	{
		key = KeyEventRing[read].Key;
		mod = KeyEventRing[RingRead].Mod;
		RingRead = (RingRead + 1) % ARRAY_SIZE(KeyEventRing);
		return LH_OK;
	}
	key = KB_NONE;
	mod = 0;
	return LH_FAIL;
}

void LHKeyboard::SetKeyValue()
{
	KeyEventRing[RingWrite].Key = CurrentKey;
	KeyEventRing[RingWrite].Mod = ModifierFlags;
	RingWrite = (RingWrite + 1) % ARRAY_SIZE(KeyEventRing);
	if (RingWrite == RingRead)
	{
		RingRead = 0;
		RingWrite = 0;
	}
}
