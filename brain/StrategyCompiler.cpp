#include "StrategyCompiler.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <variant>

namespace TortoiseBots
{
namespace Brain
{
namespace
{

constexpr std::size_t kMaxSpeechLength = 220;
constexpr std::size_t kMaxReasonLength = 240;
constexpr std::size_t kMaxProviderTagLength = 64;
constexpr std::size_t kMaxJsonDepth = 16;
constexpr std::size_t kMaxJsonNodes = 512;
constexpr int32_t kMinPricingBiasPct = -28;
constexpr int32_t kMaxPricingBiasPct = 28;

// Verified against TortoiseBots-extended Vanilla 1.12.1 / Turtle WoW registries.
// Excluded 3.3.5a-only or non-strategy tokens: bhealth, bmana, save mana (chat cmd),
// auto release (action), bg (renamed to battleground).
constexpr std::array<const char*, 29> kAllowedNonCombatStrategies = {
    "alterac",
    "arathi",
    "avoid aoe",
    "battleground",
    "buff",
    "conserve mana",
    "fish",
    "follow",
    "food",
    "free",
    "gather",
    "grind",
    "guard",
    "loot",
    "passive",
    "quest",
    "rpg",
    "rpg bg",
    "rpg craft",
    "rpg explore",
    "rpg guild",
    "rpg maintenance",
    "rpg player",
    "rpg quest",
    "rpg vendor",
    "stay",
    "tfish",
    "travel",
    "warsong"
};

constexpr std::array<const char*, 18> kAllowedCombatStrategies = {
    "aoe",
    "avoid aoe",
    "boost",
    "cc",
    "close",
    "conserve mana",
    "dps",          // Priest-only alias in TortoiseBots-extended
    "dps assist",
    "flee",
    "heal",         // Druid, Paladin, Priest, Shaman
    "kite",
    "potions",
    "pull",
    "pull back",
    "ranged",
    "tank",         // Druid, Paladin, Shaman (Turtle tank), Warrior
    "tank assist",
    "threat"
};

constexpr std::array<const char*, 14> kProtectedBaselineStrategies = {
    "avoid aoe",
    "battleground",
    "boss tactics",
    "chat",
    "dead",
    "default",
    "dungeon",
    "emerald sanctum",
    "flee",
    "food",
    "karazhan crypt",
    "loot",
    "lower karazhan",
    "react"
};

constexpr std::array<const char*, 1> kAllowedDeadStrategies = {
    "dead"
};

bool ContainsControlChars(const std::string& text)
{
    for (unsigned char ch : text)
    {
        if (ch < 0x20 || ch == 0x7F)
            return true;
    }
    return false;
}

bool IsAsciiSpace(unsigned char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

std::string NormalizeToken(const std::string& raw)
{
    std::size_t start = 0;
    while (start < raw.size() && IsAsciiSpace(static_cast<unsigned char>(raw[start])))
        ++start;

    std::size_t end = raw.size();
    while (end > start && IsAsciiSpace(static_cast<unsigned char>(raw[end - 1])))
        --end;

    if (start >= end)
        return {};

    std::string out;
    out.reserve(end - start);
    for (std::size_t i = start; i < end; ++i)
    {
        const unsigned char ch = static_cast<unsigned char>(raw[i]);
        if (ch < 0x20 || ch == 0x7F || ch == ',' || ch == '+' || ch == '-' || ch == ';')
            return {};

        out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
}

template <std::size_t N>
bool ContainsLiteral(const std::array<const char*, N>& table, const std::string& normalized)
{
    if (normalized.empty())
        return false;

    for (const char* entry : table)
    {
        if (normalized == entry)
            return true;
    }
    return false;
}

bool IsAllowedDeadStrategy(const std::string& token)
{
    return ContainsLiteral(kAllowedDeadStrategies, NormalizeToken(token));
}

template <typename Predicate>
void SanitizeScope(
    const std::vector<std::string>& rawAdd,
    const std::vector<std::string>& rawRemove,
    Predicate isAllowed,
    std::vector<std::string>& outAdd,
    std::vector<std::string>& outRemove)
{
    std::vector<std::string> dedupAdd;
    std::set<std::string> addSet;
    for (const std::string& raw : rawAdd)
    {
        const std::string tok = NormalizeToken(raw);
        if (tok.empty() || !isAllowed(tok))
            continue;

        if (addSet.insert(tok).second)
            dedupAdd.push_back(tok);
    }

    std::vector<std::string> dedupRemove;
    std::set<std::string> removeSet;
    for (const std::string& raw : rawRemove)
    {
        const std::string tok = NormalizeToken(raw);
        if (tok.empty() || !isAllowed(tok))
            continue;

        if (StrategyCompiler::IsProtectedBaselineStrategy(tok))
            continue;

        if (removeSet.insert(tok).second)
            dedupRemove.push_back(tok);
    }

    outAdd.clear();
    outAdd.reserve(dedupAdd.size());
    for (const std::string& tok : dedupAdd)
    {
        if (removeSet.find(tok) == removeSet.end())
            outAdd.push_back(tok);
    }

    outRemove.clear();
    outRemove.reserve(dedupRemove.size());
    for (const std::string& tok : dedupRemove)
    {
        if (addSet.find(tok) == addSet.end())
            outRemove.push_back(tok);
    }
}

float ClampFloat(float value, float minVal, float maxVal)
{
    if (value < minVal)
        return minVal;
    if (value > maxVal)
        return maxVal;
    return value;
}

int32_t ClampPricingBias(double value)
{
    const double rounded = std::round(value);
    if (rounded < static_cast<double>(kMinPricingBiasPct))
        return kMinPricingBiasPct;
    if (rounded > static_cast<double>(kMaxPricingBiasPct))
        return kMaxPricingBiasPct;
    return static_cast<int32_t>(rounded);
}

std::string ToLowerAscii(const std::string& input)
{
    std::string out;
    out.reserve(input.size());
    for (unsigned char ch : input)
        out.push_back(static_cast<char>(std::tolower(ch)));
    return out;
}

bool ParseIntentKind(const std::string& raw, IntentKind& out)
{
    const std::string key = ToLowerAscii(raw);
    if (key == "continue")
    {
        out = IntentKind::Continue;
        return true;
    }
    if (key == "quest")
    {
        out = IntentKind::Quest;
        return true;
    }
    if (key == "grind")
    {
        out = IntentKind::Grind;
        return true;
    }
    if (key == "gather")
    {
        out = IntentKind::Gather;
        return true;
    }
    if (key == "dungeon")
    {
        out = IntentKind::Dungeon;
        return true;
    }
    if (key == "raid")
    {
        out = IntentKind::Raid;
        return true;
    }
    if (key == "battleground" || key == "bg")
    {
        out = IntentKind::Battleground;
        return true;
    }
    if (key == "ah_errand" || key == "aherrand" || key == "ah errand")
    {
        out = IntentKind::AhErrand;
        return true;
    }
    if (key == "social")
    {
        out = IntentKind::Social;
        return true;
    }
    if (key == "rest")
    {
        out = IntentKind::Rest;
        return true;
    }
    if (key == "explore")
    {
        out = IntentKind::Explore;
        return true;
    }
    return false;
}

bool ParseStancePreset(const std::string& raw, StancePreset& out)
{
    const std::string key = ToLowerAscii(raw);
    if (key == "balanced")
    {
        out = StancePreset::Balanced;
        return true;
    }
    if (key == "aggressive")
    {
        out = StancePreset::Aggressive;
        return true;
    }
    if (key == "cautious")
    {
        out = StancePreset::Cautious;
        return true;
    }
    if (key == "economic")
    {
        out = StancePreset::Economic;
        return true;
    }
    if (key == "social")
    {
        out = StancePreset::Social;
        return true;
    }
    if (key == "pvp_focused" || key == "pvpfocused" || key == "pvp")
    {
        out = StancePreset::PvpFocused;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Minimal strict RFC 8259 JSON parser (zero external dependencies)
// ---------------------------------------------------------------------------

struct JsonValue
{
    using Object = std::map<std::string, JsonValue>;
    using Array = std::vector<JsonValue>;

    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> data = nullptr;

    bool IsNull() const { return std::holds_alternative<std::nullptr_t>(data); }
    bool IsBool() const { return std::holds_alternative<bool>(data); }
    bool IsNumber() const { return std::holds_alternative<double>(data); }
    bool IsString() const { return std::holds_alternative<std::string>(data); }
    bool IsArray() const { return std::holds_alternative<Array>(data); }
    bool IsObject() const { return std::holds_alternative<Object>(data); }

    double AsNumber() const { return std::get<double>(data); }
    const std::string& AsString() const { return std::get<std::string>(data); }
    const Object& AsObject() const { return std::get<Object>(data); }
};

void AppendUtf8(std::string& out, uint32_t codePoint)
{
    if (codePoint <= 0x7F)
    {
        out.push_back(static_cast<char>(codePoint));
    }
    else if (codePoint <= 0x7FF)
    {
        out.push_back(static_cast<char>(0xC0 | ((codePoint >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    }
    else if (codePoint <= 0xFFFF)
    {
        out.push_back(static_cast<char>(0xE0 | ((codePoint >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    }
    else if (codePoint <= 0x10FFFF)
    {
        out.push_back(static_cast<char>(0xF0 | ((codePoint >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    }
}

class StrictJsonParser
{
public:
    explicit StrictJsonParser(const std::string& text)
        : m_text(text)
    {
    }

    bool Parse(JsonValue& out, std::string& outError)
    {
        SkipWhitespace();
        if (!ParseValue(out, 0, outError))
            return false;

        SkipWhitespace();
        if (m_pos != m_text.size())
        {
            outError = "unexpected trailing content after JSON root value";
            return false;
        }
        return true;
    }

private:
    const std::string& m_text;
    std::size_t m_pos = 0;
    std::size_t m_nodes = 0;

    void SkipWhitespace()
    {
        while (m_pos < m_text.size() && IsAsciiSpace(static_cast<unsigned char>(m_text[m_pos])))
            ++m_pos;
    }

    bool ConsumeNode(std::string& outError)
    {
        ++m_nodes;
        if (m_nodes > kMaxJsonNodes)
        {
            outError = "JSON node count exceeded safety limit";
            return false;
        }
        return true;
    }

    bool ParseValue(JsonValue& out, std::size_t depth, std::string& outError)
    {
        if (depth > kMaxJsonDepth)
        {
            outError = "JSON nesting depth exceeded safety limit";
            return false;
        }
        if (!ConsumeNode(outError))
            return false;

        SkipWhitespace();
        if (m_pos >= m_text.size())
        {
            outError = "unexpected end of JSON input";
            return false;
        }

        const char ch = m_text[m_pos];
        if (ch == '{')
            return ParseObject(out, depth + 1, outError);
        if (ch == '[')
            return ParseArray(out, depth + 1, outError);
        if (ch == '"')
        {
            std::string str;
            if (!ParseString(str, outError))
                return false;
            out.data = std::move(str);
            return true;
        }
        if (ch == 't')
            return ParseLiteral("true", true, out, outError);
        if (ch == 'f')
            return ParseLiteral("false", false, out, outError);
        if (ch == 'n')
        {
            if (m_text.compare(m_pos, 4, "null") != 0)
            {
                outError = "invalid literal in JSON";
                return false;
            }
            m_pos += 4;
            out.data = nullptr;
            return true;
        }
        if (ch == '-' || (ch >= '0' && ch <= '9'))
            return ParseNumber(out, outError);

        outError = "invalid token in JSON (NaN/Inf and barewords are rejected)";
        return false;
    }

    bool ParseLiteral(const char* literal, bool value, JsonValue& out, std::string& outError)
    {
        const std::size_t len = std::strlen(literal);
        if (m_text.compare(m_pos, len, literal) != 0)
        {
            outError = "invalid literal in JSON";
            return false;
        }
        m_pos += len;
        out.data = value;
        return true;
    }

    bool ParseHex4(uint32_t& outValue, std::string& outError)
    {
        if (m_pos + 4 > m_text.size())
        {
            outError = "truncated unicode escape in JSON string";
            return false;
        }

        uint32_t value = 0;
        for (int i = 0; i < 4; ++i)
        {
            const char c = m_text[m_pos++];
            value <<= 4;
            if (c >= '0' && c <= '9')
                value |= static_cast<uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f')
                value |= static_cast<uint32_t>(10 + (c - 'a'));
            else if (c >= 'A' && c <= 'F')
                value |= static_cast<uint32_t>(10 + (c - 'A'));
            else
            {
                outError = "invalid hex digit in unicode escape";
                return false;
            }
        }
        outValue = value;
        return true;
    }

    bool ParseString(std::string& out, std::string& outError)
    {
        if (m_pos >= m_text.size() || m_text[m_pos] != '"')
        {
            outError = "expected '\"' to start JSON string";
            return false;
        }
        ++m_pos;

        out.clear();
        while (m_pos < m_text.size())
        {
            const unsigned char ch = static_cast<unsigned char>(m_text[m_pos++]);
            if (ch == '"')
                return true;

            if (ch < 0x20)
            {
                outError = "unescaped control character in JSON string";
                return false;
            }

            if (ch != '\\')
            {
                out.push_back(static_cast<char>(ch));
                continue;
            }

            if (m_pos >= m_text.size())
            {
                outError = "truncated escape sequence in JSON string";
                return false;
            }

            const char esc = m_text[m_pos++];
            switch (esc)
            {
                case '"':  out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/':  out.push_back('/'); break;
                case 'b':  out.push_back('\b'); break;
                case 'f':  out.push_back('\f'); break;
                case 'n':  out.push_back('\n'); break;
                case 'r':  out.push_back('\r'); break;
                case 't':  out.push_back('\t'); break;
                case 'u':
                {
                    uint32_t cp = 0;
                    if (!ParseHex4(cp, outError))
                        return false;

                    if (cp >= 0xD800 && cp <= 0xDBFF)
                    {
                        if (m_pos + 2 > m_text.size() || m_text[m_pos] != '\\' || m_text[m_pos + 1] != 'u')
                        {
                            outError = "unpaired high surrogate in JSON string";
                            return false;
                        }
                        m_pos += 2;
                        uint32_t low = 0;
                        if (!ParseHex4(low, outError))
                            return false;
                        if (low < 0xDC00 || low > 0xDFFF)
                        {
                            outError = "invalid low surrogate in JSON string";
                            return false;
                        }
                        cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                    }
                    else if (cp >= 0xDC00 && cp <= 0xDFFF)
                    {
                        outError = "unexpected low surrogate in JSON string";
                        return false;
                    }
                    AppendUtf8(out, cp);
                    break;
                }
                default:
                    outError = "invalid escape sequence in JSON string";
                    return false;
            }
        }

        outError = "unterminated JSON string";
        return false;
    }

    bool ParseNumber(JsonValue& out, std::string& outError)
    {
        const std::size_t start = m_pos;
        if (m_pos < m_text.size() && m_text[m_pos] == '-')
            ++m_pos;

        if (m_pos >= m_text.size())
        {
            outError = "invalid JSON number";
            return false;
        }

        if (m_text[m_pos] == '0')
        {
            ++m_pos;
            if (m_pos < m_text.size() && std::isdigit(static_cast<unsigned char>(m_text[m_pos])))
            {
                outError = "leading zeros are not allowed in JSON numbers";
                return false;
            }
        }
        else if (m_text[m_pos] >= '1' && m_text[m_pos] <= '9')
        {
            while (m_pos < m_text.size() && std::isdigit(static_cast<unsigned char>(m_text[m_pos])))
                ++m_pos;
        }
        else
        {
            outError = "invalid JSON number";
            return false;
        }

        if (m_pos < m_text.size() && m_text[m_pos] == '.')
        {
            ++m_pos;
            if (m_pos >= m_text.size() || !std::isdigit(static_cast<unsigned char>(m_text[m_pos])))
            {
                outError = "invalid fractional part in JSON number";
                return false;
            }
            while (m_pos < m_text.size() && std::isdigit(static_cast<unsigned char>(m_text[m_pos])))
                ++m_pos;
        }

        if (m_pos < m_text.size() && (m_text[m_pos] == 'e' || m_text[m_pos] == 'E'))
        {
            ++m_pos;
            if (m_pos < m_text.size() && (m_text[m_pos] == '+' || m_text[m_pos] == '-'))
                ++m_pos;
            if (m_pos >= m_text.size() || !std::isdigit(static_cast<unsigned char>(m_text[m_pos])))
            {
                outError = "invalid exponent in JSON number";
                return false;
            }
            while (m_pos < m_text.size() && std::isdigit(static_cast<unsigned char>(m_text[m_pos])))
                ++m_pos;
        }

        const std::string slice = m_text.substr(start, m_pos - start);
        char* endPtr = nullptr;
        const double value = std::strtod(slice.c_str(), &endPtr);
        if (endPtr == slice.c_str() || !std::isfinite(value))
        {
            outError = "non-finite or unparseable JSON number";
            return false;
        }

        out.data = value;
        return true;
    }

    bool ParseArray(JsonValue& out, std::size_t depth, std::string& outError)
    {
        ++m_pos; // '['
        JsonValue::Array arr;
        SkipWhitespace();
        if (m_pos < m_text.size() && m_text[m_pos] == ']')
        {
            ++m_pos;
            out.data = std::move(arr);
            return true;
        }

        while (true)
        {
            JsonValue elem;
            if (!ParseValue(elem, depth, outError))
                return false;
            arr.push_back(std::move(elem));

            SkipWhitespace();
            if (m_pos >= m_text.size())
            {
                outError = "unterminated JSON array";
                return false;
            }
            if (m_text[m_pos] == ']')
            {
                ++m_pos;
                out.data = std::move(arr);
                return true;
            }
            if (m_text[m_pos] != ',')
            {
                outError = "expected ',' or ']' in JSON array";
                return false;
            }
            ++m_pos;
        }
    }

    bool ParseObject(JsonValue& out, std::size_t depth, std::string& outError)
    {
        ++m_pos; // '{'
        JsonValue::Object obj;
        SkipWhitespace();
        if (m_pos < m_text.size() && m_text[m_pos] == '}')
        {
            ++m_pos;
            out.data = std::move(obj);
            return true;
        }

        while (true)
        {
            SkipWhitespace();
            std::string key;
            if (!ParseString(key, outError))
                return false;

            SkipWhitespace();
            if (m_pos >= m_text.size() || m_text[m_pos] != ':')
            {
                outError = "expected ':' after key in JSON object";
                return false;
            }
            ++m_pos;

            JsonValue value;
            if (!ParseValue(value, depth, outError))
                return false;

            auto [it, inserted] = obj.emplace(std::move(key), std::move(value));
            if (!inserted)
            {
                outError = "duplicate key in JSON object";
                return false;
            }

            SkipWhitespace();
            if (m_pos >= m_text.size())
            {
                outError = "unterminated JSON object";
                return false;
            }
            if (m_text[m_pos] == '}')
            {
                ++m_pos;
                out.data = std::move(obj);
                return true;
            }
            if (m_text[m_pos] != ',')
            {
                outError = "expected ',' or '}' in JSON object";
                return false;
            }
            ++m_pos;
        }
    }
};

const JsonValue* FindField(
    const JsonValue::Object& obj,
    const char* primaryKey,
    const char* aliasKey = nullptr)
{
    auto it = obj.find(primaryKey);
    if (it != obj.end())
        return &it->second;
    if (aliasKey)
    {
        it = obj.find(aliasKey);
        if (it != obj.end())
            return &it->second;
    }
    return nullptr;
}

bool ReadOptionalFiniteNumber(
    const JsonValue::Object& obj,
    const char* primaryKey,
    const char* aliasKey,
    bool& outPresent,
    double& outValue,
    std::string& outError)
{
    const JsonValue* val = FindField(obj, primaryKey, aliasKey);
    if (!val || val->IsNull())
    {
        outPresent = false;
        return true;
    }
    if (!val->IsNumber())
    {
        outError = std::string("field '") + primaryKey + "' must be a finite number";
        return false;
    }
    const double num = val->AsNumber();
    if (!std::isfinite(num))
    {
        outError = std::string("field '") + primaryKey + "' must not be NaN or Infinity";
        return false;
    }
    outPresent = true;
    outValue = num;
    return true;
}

bool ReadOptionalSafeString(
    const JsonValue::Object& obj,
    const char* primaryKey,
    const char* aliasKey,
    std::size_t maxLen,
    std::string& outValue,
    std::string& outError)
{
    const JsonValue* val = FindField(obj, primaryKey, aliasKey);
    if (!val || val->IsNull())
        return true;
    if (!val->IsString())
    {
        outError = std::string("field '") + primaryKey + "' must be a string";
        return false;
    }
    const std::string& s = val->AsString();
    if (s.size() > maxLen)
    {
        outError = std::string("field '") + primaryKey + "' exceeds maximum length";
        return false;
    }
    if (ContainsControlChars(s))
    {
        outError = std::string("field '") + primaryKey + "' contains disallowed control characters";
        return false;
    }
    outValue = s;
    return true;
}

} // namespace

TacticsProfile StrategyCompiler::StancePresetToTactics(StancePreset preset)
{
    TacticsProfile profile;
    profile.stance = preset;

    switch (preset)
    {
        case StancePreset::Balanced:
            profile.riskTolerance = 0.50f;
            profile.aggression = 0.50f;
            profile.groupingBias = 0.50f;
            profile.fleeThresholdHpPct = 20.0f;
            profile.pricingBiasPct = 0;
            break;
        case StancePreset::Aggressive:
            profile.riskTolerance = 0.78f;
            profile.aggression = 0.85f;
            profile.groupingBias = 0.40f;
            profile.fleeThresholdHpPct = 12.0f;
            profile.pricingBiasPct = 4;
            break;
        case StancePreset::Cautious:
            profile.riskTolerance = 0.25f;
            profile.aggression = 0.25f;
            profile.groupingBias = 0.65f;
            profile.fleeThresholdHpPct = 32.0f;
            profile.pricingBiasPct = -4;
            break;
        case StancePreset::Economic:
            profile.riskTolerance = 0.35f;
            profile.aggression = 0.35f;
            profile.groupingBias = 0.45f;
            profile.fleeThresholdHpPct = 25.0f;
            profile.pricingBiasPct = 8;
            break;
        case StancePreset::Social:
            profile.riskTolerance = 0.40f;
            profile.aggression = 0.35f;
            profile.groupingBias = 0.85f;
            profile.fleeThresholdHpPct = 25.0f;
            profile.pricingBiasPct = -6;
            break;
        case StancePreset::PvpFocused:
            profile.riskTolerance = 0.75f;
            profile.aggression = 0.80f;
            profile.groupingBias = 0.60f;
            profile.fleeThresholdHpPct = 15.0f;
            profile.pricingBiasPct = 0;
            break;
    }

    return profile;
}

bool StrategyCompiler::IsAllowedNonCombatStrategy(const std::string& token)
{
    return ContainsLiteral(kAllowedNonCombatStrategies, NormalizeToken(token));
}

bool StrategyCompiler::IsAllowedCombatStrategy(const std::string& token)
{
    return ContainsLiteral(kAllowedCombatStrategies, NormalizeToken(token));
}

bool StrategyCompiler::IsProtectedBaselineStrategy(const std::string& token)
{
    return ContainsLiteral(kProtectedBaselineStrategies, NormalizeToken(token));
}

StrategyDelta StrategyCompiler::CompileIntentToDelta(
    IntentKind intent,
    const TacticsProfile& tactics,
    bool inGroup,
    bool inDungeon)
{
    StrategyDelta delta;

    switch (intent)
    {
        case IntentKind::Continue:
            break;

        case IntentKind::Quest:
            delta.nonCombatAdd = { "quest", "rpg quest", "travel" };
            delta.nonCombatRemove = { "grind", "stay", "passive" };
            if (!inGroup && !inDungeon)
                delta.nonCombatAdd.push_back("free");
            break;

        case IntentKind::Grind:
            delta.nonCombatAdd = { "grind", "loot" };
            delta.nonCombatRemove = { "stay", "passive", "rpg explore" };
            if (!inGroup && !inDungeon)
                delta.nonCombatAdd.push_back("free");
            break;

        case IntentKind::Gather:
            delta.nonCombatAdd = { "gather", "travel", "loot" };
            delta.nonCombatRemove = { "grind", "stay", "passive" };
            if (!inGroup && !inDungeon)
                delta.nonCombatAdd.push_back("free");
            break;

        case IntentKind::Dungeon:
            delta.nonCombatAdd = { "buff" };
            delta.nonCombatRemove = { "rpg explore", "gather", "grind", "stay", "passive" };
            delta.combatAdd = { "potions", "avoid aoe" };
            if (inGroup)
            {
                delta.nonCombatAdd.push_back("follow");
                delta.combatAdd.push_back("dps assist");
            }
            break;

        case IntentKind::Raid:
            delta.nonCombatAdd = { "buff", "conserve mana" };
            delta.nonCombatRemove = { "rpg explore", "gather", "grind", "stay", "passive" };
            delta.combatAdd = { "potions", "avoid aoe", "conserve mana" };
            if (inGroup)
            {
                delta.nonCombatAdd.push_back("follow");
                delta.combatAdd.push_back("dps assist");
            }
            break;

        case IntentKind::Battleground:
            delta.nonCombatAdd = { "battleground", "buff" };
            delta.nonCombatRemove = { "rpg", "rpg quest", "rpg vendor", "rpg explore", "gather", "grind", "stay", "passive" };
            delta.combatAdd = { "potions", "avoid aoe" };
            break;

        case IntentKind::AhErrand:
            delta.nonCombatAdd = { "rpg", "rpg vendor", "travel", "passive" };
            delta.nonCombatRemove = { "grind", "quest", "rpg explore" };
            break;

        case IntentKind::Social:
            delta.nonCombatAdd = { "rpg", "rpg explore", "buff" };
            delta.nonCombatRemove = { "grind", "stay" };
            if (inGroup)
                delta.nonCombatAdd.push_back("follow");
            break;

        case IntentKind::Rest:
            delta.nonCombatAdd = { "food", "stay" };
            delta.nonCombatRemove = { "grind", "rpg explore", "travel" };
            delta.combatAdd = { "conserve mana" };
            break;

        case IntentKind::Explore:
            delta.nonCombatAdd = { "rpg explore", "travel", "loot" };
            delta.nonCombatRemove = { "stay", "passive", "grind" };
            if (!inGroup && !inDungeon)
                delta.nonCombatAdd.push_back("free");
            break;
    }

    if (inGroup || inDungeon)
        delta.combatAdd.push_back("avoid aoe");

    if (tactics.aggression >= 0.70f && intent != IntentKind::Rest && intent != IntentKind::AhErrand)
    {
        delta.combatAdd.push_back("boost");
        delta.combatAdd.push_back("aoe");
        delta.combatRemove.push_back("conserve mana");
    }
    else if (tactics.aggression <= 0.30f || tactics.riskTolerance <= 0.30f)
    {
        delta.combatAdd.push_back("conserve mana");
        delta.combatAdd.push_back("avoid aoe");
        delta.combatRemove.push_back("boost");
        delta.combatRemove.push_back("aoe");
    }

    if (tactics.fleeThresholdHpPct >= 25.0f)
        delta.combatAdd.push_back("flee");

    if (tactics.groupingBias >= 0.70f && inGroup)
    {
        delta.nonCombatAdd.push_back("follow");
        delta.nonCombatRemove.push_back("free");
    }

    return SanitizeDelta(delta);
}

StrategyDelta StrategyCompiler::SanitizeDelta(const StrategyDelta& raw)
{
    StrategyDelta clean;
    SanitizeScope(
        raw.nonCombatAdd,
        raw.nonCombatRemove,
        IsAllowedNonCombatStrategy,
        clean.nonCombatAdd,
        clean.nonCombatRemove);

    SanitizeScope(
        raw.combatAdd,
        raw.combatRemove,
        IsAllowedCombatStrategy,
        clean.combatAdd,
        clean.combatRemove);

    SanitizeScope(
        raw.deadAdd,
        raw.deadRemove,
        IsAllowedDeadStrategy,
        clean.deadAdd,
        clean.deadRemove);

    return clean;
}

std::string StrategyCompiler::FormatDeltaString(
    const std::vector<std::string>& add,
    const std::vector<std::string>& remove)
{
    std::string out;
    auto append = [&out](char prefix, const std::string& token)
    {
        if (token.empty())
            return;
        if (!out.empty())
            out.push_back(',');
        out.push_back(prefix);
        out.append(token);
    };

    for (const std::string& token : add)
        append('+', token);
    for (const std::string& token : remove)
        append('-', token);

    return out;
}

bool StrategyCompiler::ParseAndValidateDecisionJson(
    const std::string& jsonText,
    const LlmBrainConfig& cfg,
    DecisionResult& out,
    std::string& outError)
{
    out = DecisionResult{};
    out.ok = false;
    out.fromFallback = false;
    outError.clear();

    if (jsonText.empty())
    {
        outError = "decision JSON payload is empty";
        return false;
    }

    if (jsonText.size() > static_cast<std::size_t>(cfg.maxPayloadBytes))
    {
        outError = "decision JSON payload exceeds maxPayloadBytes";
        return false;
    }

    JsonValue root;
    StrictJsonParser parser(jsonText);
    if (!parser.Parse(root, outError))
        return false;

    if (!root.IsObject())
    {
        outError = "decision JSON root must be an object";
        return false;
    }

    const JsonValue::Object& obj = root.AsObject();

    // Required: intent
    const JsonValue* intentVal = FindField(obj, "intent");
    if (!intentVal || !intentVal->IsString())
    {
        outError = "missing or non-string 'intent' field";
        return false;
    }

    IntentKind intent = IntentKind::Continue;
    if (!ParseIntentKind(intentVal->AsString(), intent))
    {
        outError = "unknown 'intent' value: " + intentVal->AsString();
        return false;
    }

    // Optional tactics object or flat top-level fields
    const JsonValue::Object* tacticsObj = &obj;
    const JsonValue* nestedTactics = FindField(obj, "tactics");
    if (nestedTactics && !nestedTactics->IsNull())
    {
        if (!nestedTactics->IsObject())
        {
            outError = "field 'tactics' must be an object";
            return false;
        }
        tacticsObj = &nestedTactics->AsObject();
    }

    // Optional stance (check nested tactics first, then top-level)
    TacticsProfile tactics = StancePresetToTactics(StancePreset::Balanced);
    const JsonValue* stanceVal = FindField(*tacticsObj, "stance");
    if (!stanceVal && tacticsObj != &obj)
        stanceVal = FindField(obj, "stance");

    if (stanceVal && !stanceVal->IsNull())
    {
        if (!stanceVal->IsString())
        {
            outError = "field 'stance' must be a string";
            return false;
        }
        StancePreset stance = StancePreset::Balanced;
        if (!ParseStancePreset(stanceVal->AsString(), stance))
        {
            outError = "unknown 'stance' value: " + stanceVal->AsString();
            return false;
        }
        tactics = StancePresetToTactics(stance);
    }

    // Numeric tactical fields
    bool present = false;
    double numVal = 0.0;

    if (!ReadOptionalFiniteNumber(*tacticsObj, "riskTolerance", "risk_tolerance", present, numVal, outError))
        return false;
    if (!present && tacticsObj != &obj)
    {
        if (!ReadOptionalFiniteNumber(obj, "riskTolerance", "risk_tolerance", present, numVal, outError))
            return false;
    }
    if (present)
        tactics.riskTolerance = ClampFloat(static_cast<float>(numVal), 0.0f, 1.0f);

    if (!ReadOptionalFiniteNumber(*tacticsObj, "aggression", nullptr, present, numVal, outError))
        return false;
    if (!present && tacticsObj != &obj)
    {
        if (!ReadOptionalFiniteNumber(obj, "aggression", nullptr, present, numVal, outError))
            return false;
    }
    if (present)
        tactics.aggression = ClampFloat(static_cast<float>(numVal), 0.0f, 1.0f);

    if (!ReadOptionalFiniteNumber(*tacticsObj, "groupingBias", "grouping_bias", present, numVal, outError))
        return false;
    if (!present && tacticsObj != &obj)
    {
        if (!ReadOptionalFiniteNumber(obj, "groupingBias", "grouping_bias", present, numVal, outError))
            return false;
    }
    if (present)
        tactics.groupingBias = ClampFloat(static_cast<float>(numVal), 0.0f, 1.0f);

    if (!ReadOptionalFiniteNumber(*tacticsObj, "fleeThresholdHpPct", "flee_threshold_hp_pct", present, numVal, outError))
        return false;
    if (!present && tacticsObj != &obj)
    {
        if (!ReadOptionalFiniteNumber(obj, "fleeThresholdHpPct", "flee_threshold_hp_pct", present, numVal, outError))
            return false;
    }
    if (present)
        tactics.fleeThresholdHpPct = ClampFloat(static_cast<float>(numVal), 0.0f, 95.0f);

    if (!ReadOptionalFiniteNumber(*tacticsObj, "pricingBiasPct", "pricing_bias_pct", present, numVal, outError))
        return false;
    if (!present && tacticsObj != &obj)
    {
        if (!ReadOptionalFiniteNumber(obj, "pricingBiasPct", "pricing_bias_pct", present, numVal, outError))
            return false;
    }
    if (present)
        tactics.pricingBiasPct = ClampPricingBias(numVal);

    // Confidence validation
    bool confPresent = false;
    double confVal = 1.0;
    if (!ReadOptionalFiniteNumber(obj, "confidence", nullptr, confPresent, confVal, outError))
        return false;

    if (confPresent)
    {
        if (confVal < 0.0 || confVal > 1.0)
        {
            outError = "field 'confidence' must be within [0.0, 1.0]";
            return false;
        }
    }
    else if (cfg.strictSchemaRequired)
    {
        outError = "missing required 'confidence' field";
        return false;
    }

    const float confidence = static_cast<float>(confVal);
    if (cfg.strictSchemaRequired && confidence < cfg.minConfidence)
    {
        outError = "decision confidence is below cfg.minConfidence";
        return false;
    }

    // Optional bounded strings
    std::string reason;
    if (!ReadOptionalSafeString(obj, "reason", nullptr, kMaxReasonLength, reason, outError))
        return false;

    std::string speech;
    if (!ReadOptionalSafeString(obj, "speech", nullptr, kMaxSpeechLength, speech, outError))
        return false;

    std::string providerTag = "external_json";
    if (!ReadOptionalSafeString(obj, "providerTag", "provider_tag", kMaxProviderTagLength, providerTag, outError))
        return false;

    out.ok = true;
    out.fromFallback = false;
    out.intent = intent;
    out.tactics = tactics;
    out.confidence = confidence;
    out.reason = std::move(reason);
    out.speech = std::move(speech);
    out.providerTag = std::move(providerTag);
    return true;
}

} // namespace Brain
} // namespace TortoiseBots
