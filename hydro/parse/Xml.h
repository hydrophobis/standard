#pragma once

#include <cctype>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace parse
{

class XmlNode
{
public:
    std::string Tag;
    std::string Text;
    std::unordered_map<std::string, std::string> Attributes;
    std::vector<XmlNode> Children;

    XmlNode* FindFirst(const std::string& tag)
    {
        for (auto& child : Children)
        {
            if (child.Tag == tag)
            {
                return &child;
            }
        }
        return nullptr;
    }

    const XmlNode* FindFirst(const std::string& tag) const
    {
        for (const auto& child : Children)
        {
            if (child.Tag == tag)
            {
                return &child;
            }
        }
        return nullptr;
    }

    std::vector<XmlNode*> FindAll(const std::string& tag)
    {
        std::vector<XmlNode*> result;
        for (auto& child : Children)
        {
            if (child.Tag == tag)
            {
                result.push_back(&child);
            }
        }
        return result;
    }

    std::string GetAttribute(const std::string& name, const std::string& fallback = {}) const
    {
        auto it = Attributes.find(name);
        return it == Attributes.end() ? fallback : it->second;
    }
};

namespace detail
{

struct XmlCursor
{
    std::string_view text;
    size_t pos = 0;

    char Peek() const { return pos < text.size() ? text[pos] : '\0'; }
    char Next() { return pos < text.size() ? text[pos++] : '\0'; }
    bool Eof() const { return pos >= text.size(); }

    void SkipWhitespace()
    {
        while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos])))
        {
            ++pos;
        }
    }

    bool Match(char ch)
    {
        if (Peek() == ch)
        {
            ++pos;
            return true;
        }
        return false;
    }

    bool Match(std::string_view token)
    {
        if (pos + token.size() > text.size())
        {
            return false;
        }
        if (text.substr(pos, token.size()) != token)
        {
            return false;
        }
        pos += token.size();
        return true;
    }
};

inline std::string DecodeEntities(std::string_view in)
{
    std::string out;
    out.reserve(in.size());
    size_t i = 0;
    while (i < in.size())
    {
        if (in[i] == '&')
        {
            size_t end = in.find(';', i);
            if (end == std::string_view::npos)
            {
                out += in[i];
                ++i;
                continue;
            }
            std::string_view entity = in.substr(i + 1, end - i - 1);
            if (entity == "lt") out += '<';
            else if (entity == "gt") out += '>';
            else if (entity == "amp") out += '&';
            else if (entity == "quot") out += '"';
            else if (entity == "apos") out += '\'';
            else out += std::string(in.substr(i, end - i + 1));
            i = end + 1;
        }
        else
        {
            out += in[i];
            ++i;
        }
    }
    return out;
}

inline std::optional<XmlNode> ParseElement(XmlCursor& cursor);

inline bool ParseAttributes(XmlCursor& cursor, XmlNode& node)
{
    while (!cursor.Eof())
    {
        cursor.SkipWhitespace();
        if (cursor.Match('/'))
        {
            return cursor.Match('>');
        }
        if (cursor.Match('>'))
        {
            return true;
        }
        if (cursor.Eof())
        {
            return false;
        }

        std::string name;
        while (!cursor.Eof() && !std::isspace(static_cast<unsigned char>(cursor.Peek())) && cursor.Peek() != '=' && cursor.Peek() != '>' && cursor.Peek() != '/')
        {
            name += cursor.Next();
        }
        if (name.empty())
        {
            return false;
        }
        cursor.SkipWhitespace();
        if (!cursor.Match('='))
        {
            return false;
        }
        cursor.SkipWhitespace();
        char quote = cursor.Next();
        if (quote != '"' && quote != '\'')
        {
            return false;
        }
        std::string value;
        while (!cursor.Eof() && cursor.Peek() != quote)
        {
            value += cursor.Next();
        }
        if (!cursor.Match(quote))
        {
            return false;
        }
        node.Attributes[std::move(name)] = DecodeEntities(value);
    }
    return false;
}

inline std::optional<XmlNode> ParseElement(XmlCursor& cursor)
{
    if (!cursor.Match('<'))
    {
        return std::nullopt;
    }
    if (cursor.Match('?'))
    {
        while (!cursor.Eof() && !cursor.Match(std::string_view("?>")))
        {
            ++cursor.pos;
        }
        return XmlNode{};
    }
    if (cursor.Match('!'))
    {
        if (cursor.Match(std::string_view("--")))
        {
            while (!cursor.Eof() && !cursor.Match(std::string_view("-->")))
            {
                ++cursor.pos;
            }
            return XmlNode{};
        }
        if (cursor.Match(std::string_view("[CDATA[")))
        {
            while (!cursor.Eof() && !cursor.Match(std::string_view("]]>")))
            {
                ++cursor.pos;
            }
            return XmlNode{};
        }
        while (!cursor.Eof() && !cursor.Match('>'))
        {
            ++cursor.pos;
        }
        return XmlNode{};
    }

    XmlNode node;
    while (!cursor.Eof() && !std::isspace(static_cast<unsigned char>(cursor.Peek())) && cursor.Peek() != '>' && cursor.Peek() != '/' && cursor.Peek() != '=')
    {
        node.Tag += cursor.Next();
    }
    if (node.Tag.empty())
    {
        return std::nullopt;
    }

    if (!ParseAttributes(cursor, node))
    {
        return std::nullopt;
    }

    while (!cursor.Eof())
    {
        cursor.SkipWhitespace();
        if (cursor.Eof())
        {
            break;
        }
        if (cursor.Peek() == '<')
        {
            if (cursor.text.substr(cursor.pos, 2) == "</")
            {
                cursor.pos += 2;
                std::string closeTag;
                while (!cursor.Eof() && cursor.Peek() != '>')
                {
                    closeTag += cursor.Next();
                }
                cursor.Match('>');
                break;
            }
            if (cursor.text.substr(cursor.pos, 9) == "<![CDATA[")
            {
                cursor.pos += 9;
                std::string cdata;
                while (!cursor.Eof() && cursor.text.substr(cursor.pos, 3) != "]]>")
                {
                    cdata += cursor.Next();
                }
                cursor.pos += 3;
                node.Text += cdata;
                continue;
            }
            auto child = ParseElement(cursor);
            if (child && !child->Tag.empty())
            {
                node.Children.push_back(std::move(*child));
            }
            continue;
        }
        std::string text;
        while (!cursor.Eof() && cursor.Peek() != '<')
        {
            text += cursor.Next();
        }
        std::string decoded = DecodeEntities(text);
        bool hasContent = false;
        for (char ch : decoded)
        {
            if (!std::isspace(static_cast<unsigned char>(ch)))
            {
                hasContent = true;
                break;
            }
        }
        if (hasContent)
        {
            node.Text += decoded;
        }
        if (cursor.Eof())
        {
            break;
        }
    }

    return node;
}

} // namespace detail

inline std::optional<XmlNode> ParseXml(std::string_view text)
{
    detail::XmlCursor cursor{text};
    cursor.SkipWhitespace();
    while (!cursor.Eof())
    {
        cursor.SkipWhitespace();
        if (cursor.Peek() != '<')
        {
            ++cursor.pos;
            continue;
        }
        auto node = detail::ParseElement(cursor);
        if (node && !node->Tag.empty())
        {
            return node;
        }
    }
    return std::nullopt;
}

} // namespace parse
