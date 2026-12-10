#include "PreRTS.h"
#include "Common/MapObject.h"
#include "Common/GameLOD.h"
#include "Common/INI.h"
#include "WWCommon.h"
#include "ww3d.h"
#include "texturefilter.h"
#include "GameClient/IMEManager.h"
#include "GameClient/Smudge.h"
#include "GameClient/Shadow.h"
#include "GameClient/GUICallbacks.h"
#include "GameNetwork/WOLBrowser/WebBrowser.h"

#if defined(__ANDROID__)
// Temporary link surface for the Android device layer.  These are the pieces
// that the Windows W3DDevice/WW3D2 targets normally provide; they are replaced
// incrementally by the Vulkan renderer and Android platform implementation.
bool DX8Wrapper_IsWindowed = false;
int DX8Wrapper_PreserveFPU = 0;

Dict MapObject::TheWorldDict;
MapObject* MapObject::TheMapObjectListPtr = nullptr;

MapObject::MapObject(Coord3D, AsciiString, Real, Int, const Dict*, const ThingTemplate*)
{
}

MapObject::~MapObject()
{
}

void MapObject::setName(AsciiString)
{
}

void MapObject::setThingTemplate(const ThingTemplate*)
{
}

const ThingTemplate* MapObject::getThingTemplate() const
{
    return nullptr;
}

WaypointID MapObject::getWaypointID()
{
    return (WaypointID)0;
}

AsciiString MapObject::getWaypointName()
{
    return AsciiString("");
}

const char* const TextureFilterClass::TextureFilterModeString[TEXTURE_FILTER_COUNT] = {
    "NONE",
    "POINT",
    "BILINEAR",
    "TRILINEAR",
    "ANISOTROPIC",
};

TextureFilterClass::TextureFilterMode TextureFilterClass::getTextureFilterMode(const char*)
{
    return TEXTURE_FILTER_BILINEAR;
}

unsigned int WW3D::SyncTime = 0;
unsigned int WW3D::PreviousSyncTime = 0;

int WW3D::Get_Texture_Reduction()
{
    return 0;
}

IMEManagerInterface* TheIMEManager = nullptr;

IMEManagerInterface* CreateIMEManagerInterface()
{
    return nullptr;
}

void ReloadAllTextures()
{
}

CComModule _Module;
const Char* g_strFile = "data\\Generals.str";
const Char* g_csfFile = "data\\%s\\Generals.csf";
SmudgeManager* TheSmudgeManager = nullptr;
ProjectedShadowManager* TheProjectedShadowManager = nullptr;

WebBrowser* TheWebBrowser = nullptr;

WebBrowserURL* WebBrowser::findURL(AsciiString)
{
    return nullptr;
}

WebBrowserURL* WebBrowser::makeNewURL(AsciiString)
{
    return nullptr;
}

const FieldParse WebBrowserURL::m_URLFieldParseTable[] = {
    { nullptr, nullptr, nullptr, 0 },
};

WindowMsgHandledType MOTDSystem(GameWindow*, UnsignedInt, WindowMsgData, WindowMsgData)
{
    return MSG_IGNORED;
}

void doSkyBoxSet(Bool)
{
}

void oversizeTheTerrain(Int)
{
}

Bool testMinimumRequirements(ChipsetType*, CpuType*, Int*, MemValueType*, Real*, Real*, Real*)
{
    return TRUE;
}

class GameEngine;
GameEngine* CreateGameEngine()
{
    return nullptr;
}
#endif
