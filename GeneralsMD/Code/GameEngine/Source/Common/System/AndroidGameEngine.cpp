#include "PreRTS.h"
#include "Common/GameEngine.h"
#include "Common/GlobalData.h"
#include "Common/ModuleFactory.h"
#include "Common/ThingFactory.h"
#include "Common/FunctionLexicon.h"
#include "GameLogic/GameLogic.h"
#include "GameClient/GameClient.h"
#include "StdDevice/Common/StdLocalFileSystem.h"
#include "StdDevice/Common/StdBIGFileSystem.h"

#if defined(__ANDROID__)
class AndroidGameClient : public GameClient
{
public:
    AndroidGameClient() = default;
    ~AndroidGameClient() override = default;

    void createRayEffectByTemplate(const Coord3D*, const Coord3D*, const ThingTemplate*) override {}
    void addScorch(const Coord3D*, Real, Scorches) override {}
    Drawable* friend_createDrawable(const ThingTemplate*, DrawableStatusBits) override { return nullptr; }
    void setTeamColor(Int, Int, Int) override {}
    void setTextureLOD(Int) override {}
    void notifyTerrainObjectMoved(Object*) override {}
    Display* createGameDisplay() override { return nullptr; }
    InGameUI* createInGameUI() override { return nullptr; }
    GameWindowManager* createWindowManager() override { return nullptr; }
    FontLibrary* createFontLibrary() override { return nullptr; }
    DisplayStringManager* createDisplayStringManager() override { return nullptr; }
    VideoPlayerInterface* createVideoPlayer() override { return nullptr; }
    TerrainVisual* createTerrainVisual() override { return nullptr; }
    Keyboard* createKeyboard() override { return nullptr; }
    Mouse* createMouse() override { return nullptr; }
    SnowManager* createSnowManager() override { return nullptr; }
    void setFrameRate(Real) override {}
};

class AndroidGameEngine : public GameEngine
{
public:
    AndroidGameEngine() = default;
    ~AndroidGameEngine() override = default;

protected:
    LocalFileSystem* createLocalFileSystem() override { return NEW StdLocalFileSystem; }
    ArchiveFileSystem* createArchiveFileSystem() override { return NEW StdBIGFileSystem; }
    GameLogic* createGameLogic() override { return NEW GameLogic; }
    GameClient* createGameClient() override { return NEW AndroidGameClient; }
    ModuleFactory* createModuleFactory() override { return NEW ModuleFactory; }
    ThingFactory* createThingFactory() override { return NEW ThingFactory; }
    FunctionLexicon* createFunctionLexicon() override { return NEW FunctionLexicon; }
    Radar* createRadar(Bool) override { return nullptr; }
    WebBrowser* createWebBrowser() override { return nullptr; }
    ParticleSystemManager* createParticleSystemManager(Bool) override { return nullptr; }
    AudioManager* createAudioManager(Bool) override { return nullptr; }
};

GameEngine* CreateGameEngine()
{
    if (TheWritableGlobalData == nullptr)
    {
        TheWritableGlobalData = NEW GlobalData;
    }
    TheWritableGlobalData->m_headless = TRUE;
    return NEW AndroidGameEngine;
}
#endif
