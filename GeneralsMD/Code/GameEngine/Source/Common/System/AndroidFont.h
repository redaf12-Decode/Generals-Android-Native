#pragma once

#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GameFont.h"

class AndroidFontData;

class AndroidFontLibrary : public FontLibrary
{
public:
    AndroidFontLibrary() = default;
    ~AndroidFontLibrary() override = default;

protected:
    Bool loadFontData(GameFont* font) override;
    void releaseFontData(GameFont* font) override;
};

class AndroidDisplayString : public DisplayString
{
    MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE(AndroidDisplayString, "AndroidDisplayString")

public:
    AndroidDisplayString();

    void draw(Int x, Int y, Color color, Color dropColor) override;
    void draw(Int x, Int y, Color color, Color dropColor, Int xDrop, Int yDrop) override;
    void getSize(Int* width, Int* height) override;
    Int getWidth(Int charPos = -1) override;
    void setWordWrap(Int wordWrap) override;
    void setWordWrapCentered(Bool isCentered) override;
    void setUseHotkey(Bool useHotkey, Color hotKeyColor = 0xffffffff) override;

private:
    Int glyphScale() const;
    Int lineHeight() const;
    Int textWidth(const WideChar* text, Int charPos) const;

    Int m_wordWrap = 0;
    Bool m_wordWrapCentered = FALSE;
    Bool m_useHotkey = FALSE;
    Color m_hotKeyColor = 0xffffffff;
};

class AndroidDisplayStringManager : public DisplayStringManager
{
public:
    AndroidDisplayStringManager();
    ~AndroidDisplayStringManager() override;

    DisplayString* newDisplayString() override;
    void freeDisplayString(DisplayString* string) override;
    DisplayString* getGroupNumeralString(Int numeral) override;
    DisplayString* getFormationLetterString() override;

private:
    enum { MAX_GROUPS = 10 };
    DisplayString* m_groupNumeralStrings[MAX_GROUPS] = {};
    DisplayString* m_formationLetterString = nullptr;
};
