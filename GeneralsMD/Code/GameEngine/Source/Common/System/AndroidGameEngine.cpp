#include "PreRTS.h"
#include "Common/GameEngine.h"
#include "Common/GlobalData.h"
#include "Common/ModuleFactory.h"
#include "Common/ThingFactory.h"
#include "Common/FunctionLexicon.h"
#include "GameLogic/GameLogic.h"
#include "GameClient/GameClient.h"
#include "GameClient/Display.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Keyboard.h"
#include "GameClient/Mouse.h"
#include "StdDevice/Common/StdLocalFileSystem.h"
#include "StdDevice/Common/StdBIGFileSystem.h"
#include "Common/FileSystem.h"
#include "Common/file.h"
#include "GameClient/Image.h"
#include "AndroidInput.h"
#include "AndroidFont.h"
#include "stb_image.h"
#include "font8x8_basic.h"

#include <map>
#include <string>
#include <vector>

#if defined(__ANDROID__)
extern "C" bool AndroidVulkanDisplayIsReady();
extern "C" void AndroidVulkanDisplayGetSize(int* width, int* height);
extern "C" void AndroidVulkanDisplayFrame();
extern "C" void AndroidVulkanDrawFillRect(int x, int y, int width, int height, unsigned int argb);
extern "C" void AndroidVulkanDrawLine(int x0, int y0, int x1, int y1, float thickness, unsigned int argb);
extern "C" void AndroidVulkanDrawOpenRect(int x, int y, int width, int height, float thickness, unsigned int argb);
extern "C" void AndroidVulkanDrawImage(const char* key, const unsigned char* rgba, int texWidth, int texHeight,
                                       float u0, float v0, float u1, float v1,
                                       int x, int y, int width, int height, unsigned int argb);

class VulkanDisplay : public Display
{
public:
    VulkanDisplay() = default;
    ~VulkanDisplay() override = default;

    void init() override
    {
        int width = 1280;
        int height = 720;
        AndroidVulkanDisplayGetSize(&width, &height);
        setWidth(width);
        setHeight(height);
        setBitDepth(32);
        setWindowed(TRUE);
        DEBUG_LOG(("VulkanDisplay::init ready=%d size=%dx%d",
                   AndroidVulkanDisplayIsReady() ? 1 : 0, width, height));
    }

    void reset() override {}
    void update() override {}
    void draw() override { AndroidVulkanDisplayFrame(); }

    void doSmartAssetPurgeAndPreload(const char*) override {}
#if defined(RTS_DEBUG)
    void dumpAssetUsage(const char*) override {}
#endif
    VideoBuffer* createVideoBuffer() override { return nullptr; }
    void setClipRegion(IRegion2D*) override {}
    Bool isClippingEnabled() override { return FALSE; }
    void enableClipping(Bool) override {}
    void setTimeOfDay(TimeOfDay) override {}
    void createLightPulse(const Coord3D*, const RGBColor*, Real, Real, UnsignedInt, UnsignedInt) override {}
    void drawLine(Int x0, Int y0, Int x1, Int y1, Real width, UnsignedInt color) override
    {
        AndroidVulkanDrawLine(x0, y0, x1, y1, width, color);
    }
    void drawLine(Int x0, Int y0, Int x1, Int y1, Real width, UnsignedInt, UnsignedInt color2) override
    {
        AndroidVulkanDrawLine(x0, y0, x1, y1, width, color2);
    }
    void drawOpenRect(Int x, Int y, Int width, Int height, Real lineWidth, UnsignedInt color) override
    {
        AndroidVulkanDrawOpenRect(x, y, width, height, lineWidth, color);
    }
    void drawFillRect(Int x, Int y, Int width, Int height, UnsignedInt color) override
    {
        AndroidVulkanDrawFillRect(x, y, width, height, color);
    }
    void drawRectClock(Int x, Int y, Int width, Int height, Int percent, UnsignedInt color) override
    {
        AndroidVulkanDrawFillRect(x, y, width * std::max(0, std::min(percent, 100)) / 100, height, color);
    }
    void drawRemainingRectClock(Int x, Int y, Int width, Int height, Int percent, UnsignedInt color) override
    {
        const Int filled = width * std::max(0, std::min(percent, 100)) / 100;
        AndroidVulkanDrawFillRect(x + filled, y, width - filled, height, color);
    }
    void drawImage(const Image* image, Int startX, Int startY, Int endX, Int endY,
                   Color color, DrawImageMode) override
    {
        if (image == nullptr || TheFileSystem == nullptr) {
            return;
        }
        if ((image->getStatus() & IMAGE_STATUS_RAW_TEXTURE) != 0) {
            return;
        }
        const Region2D* uv = image->getUV();
        const char* filename = image->getFilename().str();
        if (uv == nullptr || filename == nullptr || filename[0] == '\0') {
            return;
        }

        struct CachedImage {
            int width = 0;
            int height = 0;
            std::vector<unsigned char> pixels;
        };
        static std::map<std::string, CachedImage> cache;

        auto found = cache.find(filename);
        if (found == cache.end()) {
            File* file = TheFileSystem->openFile(filename, File::READ);
            if (file == nullptr) {
                return;
            }
            const Int size = file->size();
            if (size <= 0) {
                file->close();
                return;
            }
            std::vector<unsigned char> data(static_cast<size_t>(size));
            const Int read = file->read(data.data(), size);
            file->close();
            if (read != size) {
                return;
            }

            int width = 0;
            int height = 0;
            int channels = 0;
            unsigned char* pixels = stbi_load_from_memory(data.data(), size, &width, &height, &channels, 4);
            if (pixels == nullptr) {
                return;
            }
            CachedImage cached;
            cached.width = width;
            cached.height = height;
            cached.pixels.assign(pixels, pixels + static_cast<size_t>(width) * height * 4);
            stbi_image_free(pixels);
            found = cache.emplace(filename, std::move(cached)).first;
        }

        AndroidVulkanDrawImage(filename, found->second.pixels.data(), found->second.width,
                               found->second.height, uv->lo.x, uv->lo.y, uv->hi.x, uv->hi.y,
                               startX, startY, endX, endY, color);
    }
    void drawScaledVideoBuffer(VideoBuffer*, VideoStreamInterface*) override {}
    void drawVideoBuffer(VideoBuffer*, Int, Int, Int, Int) override {}
    void setShroudLevel(Int, Int, CellShroudStatus) override {}
    void clearShroud() override {}
    void setBorderShroudLevel(UnsignedByte) override {}
#if defined(RTS_DEBUG)
    void dumpModelAssets(const char*) override {}
#endif
    void preloadModelAssets(AsciiString) override {}
    void preloadTextureAssets(AsciiString) override {}
    void takeScreenShot(ScreenshotFormat, Int) override {}
    void toggleMovieCapture() override {}
    void toggleLetterBox() override {}
    void enableLetterBox(Bool) override {}
    Real getAverageFPS() override { return 0.0f; }
    Real getCurrentFPS() override { return 0.0f; }
    Int getLastFrameDrawCalls() override { return 0; }
};

class AndroidMouse : public Mouse
{
public:
    void init() override
    {
        Mouse::init();
        m_inputMovesAbsolute = TRUE;
    }
    void initCursorResources() override {}
    void setCursor(MouseCursor) override {}
    void capture() override {}
    void releaseCapture() override {}

    UnsignedByte getMouseEvent(MouseIO* result, Bool) override
    {
        AndroidTouchEvent touch;
        if (!AndroidInputPopTouch(&touch)) {
            return MOUSE_NONE;
        }

        result->leftState = MBS_None;
        result->middleState = MBS_None;
        result->rightState = MBS_None;
        result->wheelPos = 0;
        result->pos.x = static_cast<Int>(touch.x);
        result->pos.y = static_cast<Int>(touch.y);
        result->time = touch.time;

        switch (touch.action) {
            case 0:
                result->leftState = MBS_Down;
                break;
            case 2:
                result->leftState = MBS_Up;
                break;
            default:
                break;
        }
        return MOUSE_OK;
    }
};

class AndroidKeyboard : public Keyboard
{
public:
    Bool getCapsState() override { return FALSE; }
    void getKey(KeyboardIO* key) override
    {
        key->key = KEY_NONE;
        key->status = KeyboardIO::STATUS_UNUSED;
        key->state = 0;
        key->keyDownTimeMsec = 0;
    }
};

static void AndroidDrawText(const WideChar* text, Int x, Int y, Color color, Int scale) {
    if (text == nullptr || TheDisplay == nullptr) {
        return;
    }
    if (color == 0) {
        color = 0xFFFFFFFF;
    }
    Int cursorX = x;
    for (const WideChar* cursor = text; *cursor != 0; ++cursor) {
        unsigned int character = *cursor;
        if (character >= 128) {
            character = '?';
        }
        if (character >= 32) {
            for (Int row = 0; row < 8; ++row) {
                const unsigned char bits = static_cast<unsigned char>(font8x8_basic[character][row]);
                for (Int column = 0; column < 8; ++column) {
                    if ((bits & (1u << column)) != 0) {
                        TheDisplay->drawFillRect(cursorX + column * scale, y + row * scale,
                                                 scale, scale, color);
                    }
                }
            }
        }
        cursorX += 8 * scale;
    }
}

static void AndroidDefaultWindowDraw(GameWindow* window, WinInstanceData*) {
    if (window == nullptr || TheDisplay == nullptr) {
        return;
    }
    Int x = 0;
    Int y = 0;
    Int width = 0;
    Int height = 0;
    window->winGetScreenPosition(&x, &y);
    window->winGetSize(&width, &height);
    if (width <= 0 || height <= 0) {
        return;
    }
    TheDisplay->drawFillRect(x, y, width, height, 0xC0202020);
    TheDisplay->drawOpenRect(x, y, width, height, 1.0f, 0xFFFFFFFF);
    const UnicodeString text = window->winGetText();
    if (TheDisplayStringManager != nullptr && TheFontLibrary != nullptr) {
        DisplayString* string = TheDisplayStringManager->newDisplayString();
        if (string != nullptr) {
            string->setFont(TheFontLibrary->getFont("Arial", 16, FALSE));
            string->setText(text);
            string->draw(x + 4, y + 4, window->winGetEnabledTextColor(), 0);
            TheDisplayStringManager->freeDisplayString(string);
            return;
        }
    }
    AndroidDrawText(text.str(), x + 4, y + 4, window->winGetEnabledTextColor(), 1);
}

class AndroidGameWindowManager : public GameWindowManagerDummy
{
public:
    GameWindow* winCreateFromScript(AsciiString filename, WindowLayoutInfo* info) override
    {
        return GameWindowManager::winCreateFromScript(filename, info);
    }
    GameWindow* winGetWindowFromId(GameWindow* window, Int id) override
    {
        return GameWindowManager::winGetWindowFromId(window, id);
    }

    GameWinDrawFunc getDefaultDraw() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getPushButtonImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getPushButtonDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getCheckBoxImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getCheckBoxDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getRadioButtonImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getRadioButtonDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getTabControlImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getTabControlDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getListBoxImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getListBoxDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getComboBoxImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getComboBoxDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getHorizontalSliderImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getHorizontalSliderDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getVerticalSliderImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getVerticalSliderDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getProgressBarImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getProgressBarDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getStaticTextImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getStaticTextDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getTextEntryImageDrawFunc() override { return AndroidDefaultWindowDraw; }
    GameWinDrawFunc getTextEntryDrawFunc() override { return AndroidDefaultWindowDraw; }
};

class AndroidGameClient : public GameClient
{
public:
    AndroidGameClient() = default;
    ~AndroidGameClient() override = default;

    void init() override
    {
        GameClient::init();

        delete TheKeyboard;
        TheKeyboard = NEW AndroidKeyboard;
        TheKeyboard->init();
        TheKeyboard->setName("TheKeyboard");

        delete TheWindowManager;
        TheWindowManager = NEW AndroidGameWindowManager;
        TheWindowManager->init();
        TheWindowManager->setName("TheWindowManager");

        delete TheMouse;
        TheMouse = NEW AndroidMouse;
        TheMouse->init();
        TheMouse->initCursorResources();
        TheMouse->initCapture();
        TheMouse->setPosition(0, 0);
        TheMouse->setMouseLimits();
        TheMouse->setName("TheMouse");
    }

    void createRayEffectByTemplate(const Coord3D*, const Coord3D*, const ThingTemplate*) override {}
    void addScorch(const Coord3D*, Real, Scorches) override {}
    Drawable* friend_createDrawable(const ThingTemplate*, DrawableStatusBits) override { return nullptr; }
    void setTeamColor(Int, Int, Int) override {}
    void setTextureLOD(Int) override {}
    void notifyTerrainObjectMoved(Object*) override {}
    Display* createGameDisplay() override { return NEW VulkanDisplay; }
    InGameUI* createInGameUI() override { return nullptr; }
    GameWindowManager* createWindowManager() override { return NEW AndroidGameWindowManager; }
    FontLibrary* createFontLibrary() override { return NEW AndroidFontLibrary; }
    DisplayStringManager* createDisplayStringManager() override { return NEW AndroidDisplayStringManager; }
    VideoPlayerInterface* createVideoPlayer() override { return nullptr; }
    TerrainVisual* createTerrainVisual() override { return nullptr; }
    Keyboard* createKeyboard() override { return NEW AndroidKeyboard; }
    Mouse* createMouse() override { return NEW AndroidMouse; }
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
    // Headless mode is opt-in via the -headless command line argument
    // (parseHeadless in CommandLine.cpp).  When no Android Vulkan display
    // is available (the renderer was not started), fall back to headless
    // so the engine does not require a display.
    if (!AndroidVulkanDisplayIsReady()) {
        TheWritableGlobalData->m_headless = TRUE;
    }
    return NEW AndroidGameEngine;
}
#endif
