// Fills the HUD with what an INI file says. Original file: RED\Game\prog\Hud_IniFiller.cpp.
#include "hud_inifiller.h"

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/math3d.h"
#include "hud_utils.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Hud_IniFiller.cpp"

// The original has a text "" in these places. They get names because reccmp cannot compare an empty text.
// GLOBAL: SPEL 0x00563988
static char s_noVisible[] = "";
// GLOBAL: SPEL 0x0056398c
static char s_noAlignment[] = "";
// GLOBAL: SPEL 0x00563990
static char s_noWidth[] = "";
// GLOBAL: SPEL 0x00563994
static char s_defaultAlignment[] = "";

// What the INI file can have.
// GLOBAL: SPEL 0x004e0a38
static const char* const SEPARATOR = ";";
// GLOBAL: SPEL 0x004e0a48
static const char* const SECTION_COMPOSITES = "Composites";
// GLOBAL: SPEL 0x004e0a4c
static const char* const SECTION_ELEMENTS = "Elements";
// GLOBAL: SPEL 0x004e0a50
static const char* const SECTION_FONTS = "Fonts";
// GLOBAL: SPEL 0x004e0a54
static const char* const SECTION_STRINGS = "Strings";
// GLOBAL: SPEL 0x004e0a58
static const char* const KEY_PARENT = "Parent";
// GLOBAL: SPEL 0x004e0a5c
static const char* const KEY_ANIMATION = "Anim";
// GLOBAL: SPEL 0x004e0a60
static const char* const KEY_POSITION = "Position";
// GLOBAL: SPEL 0x004e0a64
static const char* const KEY_SCALE = "Scale";
// GLOBAL: SPEL 0x004e0a68
static const char* const KEY_ROTATION = "Rotation";
// GLOBAL: SPEL 0x004e0a6c
static const char* const KEY_WIDTH = "Width";
// GLOBAL: SPEL 0x004e0a70
static const char* const KEY_HEIGHT = "Height";
// GLOBAL: SPEL 0x004e0a74
static const char* const KEY_VISIBLE = "Visible";
// GLOBAL: SPEL 0x004e0a7c
static const char* const KEY_COUNT = "Count";
static const float DEGREES = 360.0f;
static const float ANGLES = 4096.0f;
// GLOBAL: SPEL 0x004e0a88
static const char* const KEY_DISTANCE = "DISTANCE";
// GLOBAL: SPEL 0x004e0a8c
static const char* const KEY_LENGTH = "Length";
// GLOBAL: SPEL 0x004e0a90
static const char* const KEY_FONT = "Font";
// GLOBAL: SPEL 0x004e0a94
static const char* const KEY_TEXT = "Text";
// GLOBAL: SPEL 0x004e0a98
static const char* const KEY_ALIGNMENT = "Alignment";
// GLOBAL: SPEL 0x004e0a9c
static const char* const KEY_TYPE = "Type";
// GLOBAL: SPEL 0x004e0aa0
static const char* const KEY_MAX_CHARACTER_WIDTH = "MaxCharWidth";
// GLOBAL: SPEL 0x004e0aa4
static const char* const ALIGNMENT_LEFT = "LEFT";
// GLOBAL: SPEL 0x004e0aa8
static const char* const ALIGNMENT_CENTER = "CENTER";
// GLOBAL: SPEL 0x004e0aac
static const char* const ALIGNMENT_RIGHT = "RIGHT";
// GLOBAL: SPEL 0x004e0ab0
static const char* const TYPE_FIXED = "Fixed";
// GLOBAL: SPEL 0x004e0ab4
static const char* const TYPE_PROPORTIONAL = "Proportional";

// GLOBAL: SPEL 0x004e0ab8
static const HudCharacterName g_characterNames[] = {
    {"A", 'A'},       {"B", 'B'},       {"C", 'C'},       {"D", 'D'},   {"E", 'E'},      {"F", 'F'},
    {"G", 'G'},       {"H", 'H'},       {"I", 'I'},       {"J", 'J'},   {"K", 'K'},      {"L", 'L'},
    {"M", 'M'},       {"N", 'N'},       {"O", 'O'},       {"P", 'P'},   {"Q", 'Q'},      {"R", 'R'},
    {"S", 'S'},       {"T", 'T'},       {"U", 'U'},       {"V", 'V'},   {"W", 'W'},      {"X", 'X'},
    {"Y", 'Y'},       {"Z", 'Z'},       {"0", '0'},       {"1", '1'},   {"2", '2'},      {"3", '3'},
    {"4", '4'},       {"5", '5'},       {"6", '6'},       {"7", '7'},   {"8", '8'},      {"9", '9'},
    {"SPACE", ' '},   {"DOT", '.'},     {"PLUS", '+'},    {"MINUS", '-'}, {"PRODUCT", '*'}, {"DIV", ':'},
    {"EQUALS", '='},  {"EXCLAMATION", '!'}, {"QUESTION", '?'},
};

// GLOBAL: SPEL 0x00503f3c
static int g_characterNameCount = sizeof(g_characterNames) / sizeof(g_characterNames[0]);

// GLOBAL: SPEL 0x00563984
static float g_anglesPerDegree = ANGLES / DEGREES;

static int GetStringType(const std::string& text);
static int GetTextAlignment(const std::string& text);
static int GetHorizontalAlignment(const std::string& text);
static int GetVerticalAlignment(const std::string& text);

// FUNCTION: SPEL 0x00461030
CHudIniFiller::CHudIniFiller(CHudManager* manager, const std::string& fileName)
    : CHudFiller(manager), m_fileName(fileName), m_screenWidth(640.0f), m_screenHeight(480.0f)
{
}

// FUNCTION: SPEL 0x00461240
void CHudIniFiller::FillComposites()
{
    int count = read_ini_value_setting(SECTION_COMPOSITES, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_COMPOSITES, IntToString(i));
        if (!name.empty())
        {
            CHudComposite* parent = FindParent(name);
            CHudComposite* composite = m_manager->AddComposite(parent, name);
            FillCompositePosition(composite);
            FillObject(composite);
        }
        else
            HUD_THROW(207, "Overlay heading " + IntToString(i) + " not found");
    }
}

// FUNCTION: SPEL 0x004615c0
void CHudIniFiller::FillElements()
{
    int count = read_ini_value_setting(SECTION_ELEMENTS, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_ELEMENTS, IntToString(i));
        if (name.size() != 0)
        {
            CHudComposite* parent = FindParent(name);
            CHudElement* element = AddElement(name, parent);
            FillElementPosition(element);
            FillObject(element);
        }
        else
            HUD_THROW(238, "Overlay heading " + IntToString(i) + " not found");
    }
}

// FUNCTION: SPEL 0x00461940
CHudComposite* CHudIniFiller::FindParent(const std::string& name)
{
    std::string parentName = ReadIniString(name, KEY_PARENT);
    if (parentName.empty())
        HUD_THROW(263, std::string("No parent in ini-file for component ") + name);
    CHudComposite* parent = m_manager->FindComposite(parentName);
    CheckPointer(parent, "Parent composite " + parentName + " not found in overlay", SOURCE, 266);
    return parent;
}

// FUNCTION: SPEL 0x00461d00
void CHudIniFiller::FillObject(CHudObject* object)
{
    FillScale(object);
    FillRotation(object);
    FillVisible(object);
    FillColor(object);
}

// FUNCTION: SPEL 0x00461d30
void CHudIniFiller::FillVisible(CHudObject* object)
{
    std::string text(ReadIniString(object->GetName(), KEY_VISIBLE));
    if (!_stricmp(text.c_str(), "true"))
        object->SetVisible(true);
    else if (!_stricmp(text.c_str(), "false"))
        object->SetVisible(false);
    else if (text != s_noVisible)
    {
        HUD_THROW(312, "Invalid Visible value for " + object->GetName() + " (" + text + ")");
    }
}

// FUNCTION: SPEL 0x00462090
CHudElement* CHudIniFiller::AddElement(const std::string& name, CHudComposite* parent)
{
    std::string animation = ReadIniString(name, KEY_ANIMATION);
    if (animation.size() > 0)
        return m_manager->AddElement(parent, animation, name);
    return m_manager->AddElement(parent, name);
}

// Positions are pixels of a screen of 640 by 480; the engine wants them in its own units.
// FUNCTION: SPEL 0x004621a0
void CHudIniFiller::FillElementPosition(CHudElement* element)
{
    Vector3 position(0.0f, 0.0f, 0.0f);
    if (!ReadVector(element->GetName(), KEY_POSITION, &position))
        return;
    float angle = PI * 0.5f;
    float size = tan(angle * 0.5f) * 0.99f;
    float pixelWidth = size * 0.003125f;
    position.x = pixelWidth * position.x - 1.0f;
    float pixelHeight = size * 0.00416666667f;
    position.y = (1.0f - pixelHeight * position.y) * (1.33333333f / ((float)g_screenWidth / g_screenHeight));
    position.z = position.z * size * 0.003125f;
    element->SetPosition(position);
}

// FUNCTION: SPEL 0x00462330
void CHudIniFiller::FillCompositePosition(CHudComposite* composite)
{
    Vector3 position(0.0f, 0.0f, 0.0f);
    FillSize(composite);
    if (!ReadVector(composite->GetName(), KEY_POSITION, &position))
        return;

    int horizontal = 0;
    int vertical = 0;
    std::string alignment = ReadIniString(composite->GetName(), KEY_ALIGNMENT);
    if (get_ini_arguments_online(alignment.c_str(), "&") == 2)
    {
        std::string horizontalName = GetIniArgument(0);
        horizontal = GetHorizontalAlignment(horizontalName);
        std::string verticalName = GetIniArgument(1);
        vertical = GetVerticalAlignment(verticalName);
    }

    position.x = position.x / m_screenWidth * 2.0f - 1.0f;
    switch (horizontal)
    {
    case 0:
        position.x += composite->GetWidth();
        break;
    case 1:
        break;
    case 2:
        position.x -= composite->GetWidth();
        break;
    default:
        HUD_THROW(444, "Unreachable code reached");
    }

    position.y = 1.0f - position.y / m_screenHeight * 2.0f;
    switch (vertical)
    {
    case 0:
        position.y -= composite->GetHeight();
        break;
    case 1:
        break;
    case 2:
        position.y += composite->GetHeight();
        break;
    default:
        HUD_THROW(463, "Unreachable code reached");
    }

    position.z = position.z / m_screenWidth;
    composite->SetPosition(position);
}

// FUNCTION: SPEL 0x00462b40
void CHudIniFiller::FillScale(CHudObject* object)
{
    Vector3 scale(1.0f, 1.0f, 1.0f);
    ReadVector(object->GetName(), KEY_SCALE, &scale);
    object->SetScale(scale);
}

// FUNCTION: SPEL 0x00462c50
void CHudIniFiller::FillSize(CHudObject* object)
{
    CHudComposite* composite = object->AsComposite();
    if (composite)
    {
        std::string text = ReadIniString(object->GetName(), KEY_WIDTH);
        if (!text.empty())
        {
            float width = ReadIniFloat(object->GetName(), KEY_WIDTH);
            composite->SetWidth(width / m_screenWidth);
        }
        text = ReadIniString(object->GetName(), KEY_HEIGHT);
        if (!text.empty())
        {
            float height = ReadIniFloat(object->GetName(), KEY_HEIGHT);
            composite->SetHeight(height / m_screenHeight);
        }
    }
}

// FUNCTION: SPEL 0x00462f50
void CHudIniFiller::FillRotation(CHudObject* object)
{
    Vector3 rotation(0.0f, 0.0f, 0.0f);
    ReadVector(object->GetName(), KEY_ROTATION, &rotation);
    rotation = rotation * g_anglesPerDegree;
    object->SetRotation(rotation);
}

// FUNCTION: SPEL 0x004633f0
bool CHudIniFiller::ReadVector(const std::string& section, const std::string& key, Vector3* vector)
{
    std::string text = ReadIniString(section, key);
    if (text.empty())
        return false;
    ReadXYZ(text, &vector->x, &vector->y, &vector->z);
    return true;
}

// FUNCTION: SPEL 0x00463940
void CHudIniFiller::FillFonts()
{
    int count = read_ini_value_setting(SECTION_FONTS, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_FONTS, IntToString(i));
        if (name.empty())
            HUD_THROW(719, "Overlay heading " + IntToString(i) + " not found");
        AddFont(name);
    }
}

// FUNCTION: SPEL 0x00463c80
void CHudIniFiller::AddFont(const std::string& name)
{
    CHudFont* font = m_manager->AddFont(name);
    font->SetDistance(ReadIniFloat(name, KEY_DISTANCE));
    for (int i = 0; i < g_characterNameCount; i++)
        AddNamedCharacter(font, g_characterNames[i]);
    AddCharacters(font);
    font->CopyCapitals();
}

// FUNCTION: SPEL 0x00463dc0
void CHudIniFiller::AddNamedCharacter(CHudFont* font, const HudCharacterName& name)
{
    std::string text = ReadIniString(font->GetName(), name.m_key);
    if (text.empty())
        return;
    AddCharacter(text, name.m_character, font);
}

// FUNCTION: SPEL 0x00463ee0
void CHudIniFiller::AddCharacters(CHudFont* font)
{
    std::string section = font->GetName() + "_ASCII";
    for (int i = 0; i < HUD_CHARACTER_COUNT; i++)
    {
        std::string text = ReadIniString(section, IntToString(i));
        if (!text.empty())
            AddCharacter(text, i, font);
    }
}

// FUNCTION: SPEL 0x00464010
void CHudIniFiller::AddCharacter(const std::string& text, char character, CHudFont* font)
{
    int count = get_ini_arguments_online(text.c_str(), SEPARATOR);
    if (count < 5)
    {
        std::string message = "Wrong number of arguments (" + IntToString(count) + ") in character ";
        message += character;
        message += "(" + IntToString((int)character) + ") in font " + font->GetName();
        HUD_THROW(816, message);
    }
    std::string texture = GetIniArgument(0) + ".PCX";
    float x = get_ini_argument_value(1);
    float y = get_ini_argument_value(2);
    float width = get_ini_argument_value(3);
    float height = get_ini_argument_value(4);
    int animation = CreateCharacter(x, y, width, height, texture);
    font->SetCharacter(character, animation, width);
}

// FUNCTION: SPEL 0x00464480
void CHudIniFiller::FillStrings()
{
    int count = read_ini_value_setting(SECTION_STRINGS, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_STRINGS, IntToString(i));
        if (name.empty())
            HUD_THROW(850, std::string("Overlay heading ") + IntToString(i) + " not found");
        AddString(name);
    }
}

// FUNCTION: SPEL 0x00464810
void CHudIniFiller::AddString(const std::string& name)
{
    CHudComposite* parent = FindParent(name);
    int length = read_ini_value_setting(name.c_str(), KEY_LENGTH);
    std::string typeName = ReadIniString(name, KEY_TYPE);
    int type = GetStringType(typeName);
    std::string fontName = ReadIniString(name, KEY_FONT);
    CHudFont* font = m_manager->FindFont(fontName);
    CheckPointer(font, "Unknown font " + std::string(fontName), SOURCE, 878);

    CHudString* string = m_manager->AddString(parent, name, length, font, type);
    FillStringPosition(string);
    FillObject(string);
    std::string alignment = ReadIniString(name, KEY_ALIGNMENT);
    if (alignment != s_noAlignment)
    {
        int value = GetTextAlignment(alignment);
        string->SetAlignment(value);
    }
    string->SetText(ReadIniString(name, KEY_TEXT));
    float width;
    if (ReadIniString(name, KEY_MAX_CHARACTER_WIDTH) != s_noWidth)
        width = ReadIniFloat(name, KEY_MAX_CHARACTER_WIDTH);
    else
        width = font->GetMaxWidth();
    string->SetWidth(length * width / m_screenWidth);
    string->Refresh();
}

// FUNCTION: SPEL 0x004654b0
static int GetStringType(const std::string& text)
{
    if (!_stricmp(text.c_str(), TYPE_FIXED))
        return 0;
    if (!_stricmp(text.c_str(), TYPE_PROPORTIONAL))
        return 1;
    HUD_THROW(1061, "Unknown string type " + text);
}

// FUNCTION: SPEL 0x00465730
static int GetTextAlignment(const std::string& text)
{
    if (!_stricmp(text.c_str(), ALIGNMENT_LEFT) || text == s_defaultAlignment)
        return 0;
    if (!_stricmp(text.c_str(), ALIGNMENT_CENTER))
        return 1;
    if (!_stricmp(text.c_str(), ALIGNMENT_RIGHT))
        return 2;
    HUD_THROW(1089, "Undefined alignment : " + text);
}

// FUNCTION: SPEL 0x00465a00
static int GetHorizontalAlignment(const std::string& text)
{
    if (!_stricmp(text.c_str(), "LEFT"))
        return 0;
    if (!_stricmp(text.c_str(), "CENTER"))
        return 1;
    if (!_stricmp(text.c_str(), "RIGHT"))
        return 2;
    HUD_THROW(1113, "Wrong horizontal alignment " + text);
}

// FUNCTION: SPEL 0x00465cb0
static int GetVerticalAlignment(const std::string& text)
{
    if (!_stricmp(text.c_str(), "TOP"))
        return 0;
    if (!_stricmp(text.c_str(), "CENTER"))
        return 1;
    if (!_stricmp(text.c_str(), "BOTTOM"))
        return 2;
    HUD_THROW(1134, "Wrong vertical alignment " + text);
}
