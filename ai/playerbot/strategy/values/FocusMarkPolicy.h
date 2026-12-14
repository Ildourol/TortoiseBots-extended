#pragma once
#include <string>
#include <vector>

// Pure rules for the per-bot focus mark (`.bot focus`): which mark a damage
// dealer or tank attacks first, and which orders are refused. No core
// includes, so tools/test_focus_mark_policy.cpp can run it.

namespace ai
{
inline std::vector<std::string> SplitMarkList(std::string const& list)
{
    std::vector<std::string> out;
    size_t start = 0;
    while (start <= list.size())
    {
        size_t comma = list.find(',', start);
        size_t end = (comma == std::string::npos) ? list.size() : comma;
        while (start < end && list[start] == ' ')
            ++start;
        while (end > start && list[end - 1] == ' ')
            --end;
        if (end > start)
            out.push_back(list.substr(start, end - start));
        if (comma == std::string::npos)
            break;
        start = comma + 1;
    }
    return out;
}

inline bool IsSingleFocusMarkWord(std::string const& mark)
{
    static char const* const marks[] = { "skull", "cross", "square", "moon", "triangle", "diamond", "circle", "star" };
    for (char const* known : marks)
        if (mark == known)
            return true;
    return false;
}

inline bool IsFocusMarkWord(std::string const& mark)
{
    std::vector<std::string> tokens = SplitMarkList(mark);
    if (tokens.empty())
        return false;
    for (std::string const& token : tokens)
        if (!IsSingleFocusMarkWord(token))
            return false;
    return true;
}

// The mark to try when the bot's own focus mark is on no reachable mob:
// Skull, unless the bot already focuses Skull or ignores marks ("none").
// Empty means the normal pick follows.
inline std::string FocusFallbackMark(std::string const& ownMark, bool ownMarkUp)
{
    if (ownMarkUp || !IsFocusMarkWord(ownMark))
        return std::string();
    for (std::string const& token : SplitMarkList(ownMark))
        if (token == "skull")
            return std::string();
    return "skull";
}

enum class FocusRefusal
{
    None,
    Healer,
    CcMark,
};

// A focus order for one bot. Healers get no focus mark; a mark another
// party bot holds as its CC mark is refused, or the focus fire would break
// the CC (the bot's mark is taken before the pick that skips CC marks).
inline FocusRefusal DecideFocusOrder(bool botIsHealer, std::string const& mark,
    std::vector<std::string> const& heldCcMarks)
{
    if (botIsHealer)
        return FocusRefusal::Healer;
    for (std::string const& focusToken : SplitMarkList(mark))
    {
        if (focusToken == "skull")
            continue;
        for (std::string const& ccEntry : heldCcMarks)
            for (std::string const& ccToken : SplitMarkList(ccEntry))
                if (ccToken == focusToken)
                    return FocusRefusal::CcMark;
    }
    return FocusRefusal::None;
}

// The reverse: a CC order on a mark some party bot holds as its focus mark.
// Skull is everyone's default focus and is never a CC mark, so it does not
// count here.
inline bool CcMarkHeldAsFocus(std::string const& ccMark, std::vector<std::string> const& heldFocusMarks)
{
    for (std::string const& ccToken : SplitMarkList(ccMark))
    {
        if (ccToken == "skull")
            continue;
        for (std::string const& focusEntry : heldFocusMarks)
            for (std::string const& focusToken : SplitMarkList(focusEntry))
                if (focusToken == ccToken)
                    return true;
    }
    return false;
}
}
