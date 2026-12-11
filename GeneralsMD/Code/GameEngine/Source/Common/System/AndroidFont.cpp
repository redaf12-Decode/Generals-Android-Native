#include "PreRTS.h"

#include "AndroidFont.h"
#include "GameClient/Display.h"
#include "font8x8_basic.h"

#include <algorithm>

struct AndroidFontData
{
    Int scale;
};

namespace {

Int ScaleForPointSize(Int pointSize)
{
    if (pointSize <= 0) {
        return 1;
    }
    return std::max(1, std::min(4, (pointSize + 7) / 8));
}

void DrawGlyph(WideChar character, Int x, Int y, Int scale, Color color)
{
    if (TheDisplay == nullptr || character < 32) {
        return;
    }
    if (character >= 128) {
        character = '?';
    }
    for (Int row = 0; row < 8; ++row) {
        const unsigned char bits = static_cast<unsigned char>(font8x8_basic[character][row]);
        for (Int column = 0; column < 8; ++column) {
            if ((bits & (1u << column)) != 0) {
                TheDisplay->drawFillRect(x + column * scale, y + row * scale,
                                         scale, scale, color);
            }
        }
    }
}

}  // namespace

Bool AndroidFontLibrary::loadFontData(GameFont* font)
{
    if (font == nullptr) {
        return FALSE;
    }
    AndroidFontData* data = new AndroidFontData;
    data->scale = ScaleForPointSize(font->pointSize);
    font->height = 8 * data->scale;
    font->fontData = data;
    return TRUE;
}

void AndroidFontLibrary::releaseFontData(GameFont* font)
{
    if (font == nullptr) {
        return;
    }
    delete static_cast<AndroidFontData*>(font->fontData);
    font->fontData = nullptr;
}

AndroidDisplayString::AndroidDisplayString() = default;
AndroidDisplayString::~AndroidDisplayString() = default;

Int AndroidDisplayString::glyphScale() const
{
    if (m_font != nullptr && m_font->fontData != nullptr) {
        return static_cast<AndroidFontData*>(m_font->fontData)->scale;
    }
    return ScaleForPointSize(m_font != nullptr ? m_font->pointSize : 12);
}

Int AndroidDisplayString::lineHeight() const
{
    return 8 * glyphScale();
}

Int AndroidDisplayString::textWidth(const WideChar* text, Int charPos) const
{
    if (text == nullptr) {
        return 0;
    }
    const Int charWidth = 8 * glyphScale();
    Int maxWidth = 0;
    Int lineWidth = 0;
    Int count = 0;
    for (const WideChar* cursor = text; *cursor != 0; ++cursor) {
        if (charPos >= 0 && count >= charPos) {
            break;
        }
        ++count;
        if (*cursor == '\n') {
            maxWidth = std::max(maxWidth, lineWidth);
            lineWidth = 0;
        } else {
            lineWidth += charWidth;
        }
    }
    return std::max(maxWidth, lineWidth);
}

void AndroidDisplayString::draw(Int x, Int y, Color color, Color dropColor)
{
    draw(x, y, color, dropColor, 1, 1);
}

void AndroidDisplayString::draw(Int x, Int y, Color color, Color dropColor, Int xDrop, Int yDrop)
{
    if (TheDisplay == nullptr || getTextLength() == 0) {
        return;
    }
    if (color == 0) {
        color = 0xffffffff;
    }

    const Int scale = glyphScale();
    const Int charWidth = 8 * scale;
    const Int lineStep = lineHeight();
    const UnicodeString textValue = getText();
    const WideChar* text = textValue.str();

    auto drawAt = [&](Int originX, Int originY, Color drawColor) {
        Int cursorX = originX;
        Int cursorY = originY;
        for (const WideChar* cursor = text; *cursor != 0; ++cursor) {
            if (*cursor == '\n') {
                cursorX = originX;
                cursorY += lineStep;
                continue;
            }
            if (m_wordWrap > 0 && cursorX + charWidth > originX + m_wordWrap &&
                cursorX > originX) {
                cursorX = originX;
                cursorY += lineStep;
            }
            DrawGlyph(*cursor, cursorX, cursorY, scale, drawColor);
            cursorX += charWidth;
        }
    };

    if (dropColor != 0) {
        drawAt(x + xDrop, y + yDrop, dropColor);
    }
    drawAt(x, y, color);
}

void AndroidDisplayString::getSize(Int* width, Int* height)
{
    if (width != nullptr) {
        *width = getWidth();
    }
    if (height != nullptr) {
        const UnicodeString textValue = getText();
        Int lineCount = 1;
        for (const WideChar* cursor = textValue.str(); cursor != nullptr && *cursor != 0; ++cursor) {
            if (*cursor == '\n') {
                ++lineCount;
            }
        }
        if (m_wordWrap > 0) {
            const Int charsPerLine = std::max(1, m_wordWrap / (8 * glyphScale()));
            lineCount = std::max(1, (getTextLength() + charsPerLine - 1) / charsPerLine);
        }
        *height = lineCount * lineHeight();
    }
}

Int AndroidDisplayString::getWidth(Int charPos)
{
    const UnicodeString textValue = getText();
    return textWidth(textValue.str(), charPos);
}

void AndroidDisplayString::setWordWrap(Int wordWrap)
{
    m_wordWrap = wordWrap;
}

void AndroidDisplayString::setWordWrapCentered(Bool isCentered)
{
    m_wordWrapCentered = isCentered;
}

void AndroidDisplayString::setUseHotkey(Bool useHotkey, Color hotKeyColor)
{
    m_useHotkey = useHotkey;
    m_hotKeyColor = hotKeyColor;
}

AndroidDisplayStringManager::AndroidDisplayStringManager() = default;

AndroidDisplayStringManager::~AndroidDisplayStringManager()
{
    for (DisplayString*& string : m_groupNumeralStrings) {
        if (string != nullptr) {
            freeDisplayString(string);
            string = nullptr;
        }
    }
    if (m_formationLetterString != nullptr) {
        freeDisplayString(m_formationLetterString);
        m_formationLetterString = nullptr;
    }
}

DisplayString* AndroidDisplayStringManager::newDisplayString()
{
    AndroidDisplayString* string = newInstance(AndroidDisplayString);
    if (string == nullptr) {
        return nullptr;
    }
    if (TheFontLibrary != nullptr) {
        string->setFont(TheFontLibrary->getFont("Arial", 12, FALSE));
    }
    link(string);
    return string;
}

void AndroidDisplayStringManager::freeDisplayString(DisplayString* string)
{
    if (string == nullptr) {
        return;
    }
    unLink(string);
    if (m_currentCheckpoint == string) {
        m_currentCheckpoint = nullptr;
    }
    deleteInstance(string);
}

DisplayString* AndroidDisplayStringManager::getGroupNumeralString(Int numeral)
{
    if (numeral < 0 || numeral >= MAX_GROUPS) {
        return nullptr;
    }
    if (m_groupNumeralStrings[numeral] == nullptr) {
        m_groupNumeralStrings[numeral] = newDisplayString();
        if (m_groupNumeralStrings[numeral] != nullptr) {
            AsciiString number;
            number.format("%d", numeral);
            UnicodeString text;
            text.translate(number);
            m_groupNumeralStrings[numeral]->setText(text);
        }
    }
    return m_groupNumeralStrings[numeral];
}

DisplayString* AndroidDisplayStringManager::getFormationLetterString()
{
    if (m_formationLetterString == nullptr) {
        m_formationLetterString = newDisplayString();
        if (m_formationLetterString != nullptr) {
            UnicodeString text;
            text.translate(AsciiString("A"));
            m_formationLetterString->setText(text);
        }
    }
    return m_formationLetterString;
}
