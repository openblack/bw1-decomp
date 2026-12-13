// delayimp.lib's delay-load helper (__delayLoadHelper and __FUnloadDelayLoadedDLL) and the two
// hook pointers it calls. MSVC 6 ships the helper's source in the compiler's include directory
// (VC98\Include), and built with /O1 it reproduces the helper linked into LHMultiplayerR.dll exactly.
#include <delayhlp.cpp>

ExternC PfnDliHook __pfnDliFailureHook = NULL;
ExternC PfnDliHook __pfnDliNotifyHook = NULL;
