#include "PreRTS.h"
#include "Common/Registry.h"

#if defined(__ANDROID__)
Bool GetStringFromGeneralsRegistry(AsciiString, AsciiString, AsciiString& value)
{
    value = "";
    return FALSE;
}

Bool GetStringFromRegistry(AsciiString, AsciiString, AsciiString& value)
{
    value = "";
    return FALSE;
}

Bool GetUnsignedIntFromRegistry(AsciiString, AsciiString, UnsignedInt&)
{
    return FALSE;
}

AsciiString GetRegistryLanguage()
{
    return AsciiString("english");
}

AsciiString GetRegistryGameName()
{
    return AsciiString("GeneralsMPTest");
}

UnsignedInt GetRegistryVersion()
{
    return 65536;
}

UnsignedInt GetRegistryMapPackVersion()
{
    return 65536;
}
#endif
