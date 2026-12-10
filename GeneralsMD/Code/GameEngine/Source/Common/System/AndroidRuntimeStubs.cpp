#include "PreRTS.h"
#include "Common/OSDisplay.h"

#if defined(__ANDROID__)
void* ApplicationHInstance = nullptr;
void* ApplicationHWnd = nullptr;

void OSDisplaySetBusyState(Bool, Bool)
{
}
#endif
