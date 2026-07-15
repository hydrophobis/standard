#pragma once

#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace parse
{

inline std::vector<std::string> ParseLine(std::string_view line)
{
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i)
    {
        char ch = line[i];

        if (inQuotes)
        {
            if (ch == '"')
            {
                if (i + 1 < line.size() && line[i + 1] == '"')
                {
                    current += '"';
                    ++i;
                }
                else
                {
                    inQuotes = false;
                }
            }
            else
            {
                current += ch;
            }
        }
        else
        {
            if (ch == '"')
            {
                inQuotes = true;
            }
            else if (ch == ',')
            {
                fields.push_back(std::move(current));
                current.clear();
            }
            else
            {
                current += ch;
            }
        }
    }

    fields.push_back(std::move(current));
    return fields;
}

inline std::vector<std::vector<std::string>> Parse(std::string_view text)
{
    std::vector<std::vector<std::string>> rows;
    std::string logical;
    bool inQuotes = false;

    for (size_t i = 0; i < text.size(); ++i)
    {
        char ch = text[i];
        logical += ch;
        if (ch == '"')
        {
            inQuotes = !inQuotes;
        }
        if (ch == '\n' && !inQuotes)
        {
            if (!logical.empty() && logical.back() == '\r')
            {
                logical.pop_back();
            }
            if (!logical.empty())
            {
                rows.push_back(ParseLine(logical));
            }
            logical.clear();
        }
    }

    if (!logical.empty())
    {
        if (!logical.empty() && logical.back() == '\r')
        {
            logical.pop_back();
        }
        if (!logical.empty())
        {
            rows.push_back(ParseLine(logical));
        }
    }
    return rows;
}

inline void WriteField(std::ostream& out, const std::string& field, char delim)
{
    bool needsQuote = field.find(delim) != std::string::npos
        || field.find('"') != std::string::npos
        || field.find('\n') != std::string::npos
        || field.find('\r') != std::string::npos;

    if (!needsQuote)
    {
        out << field;
        return;
    }

    out << '"';
    for (char ch : field)
    {
        if (ch == '"')
        {
            out << '"';
        }
        out << ch;
    }
    out << '"';
}

inline std::string Serialize(const std::vector<std::vector<std::string>>& rows, char delim = ',')
{
    std::ostringstream out;
    for (size_t r = 0; r < rows.size(); ++r)
    {
        const std::vector<std::string>& row = rows[r];
        for (size_t c = 0; c < row.size(); ++c)
        {
            WriteField(out, row[c], delim);
            if (c + 1 < row.size())
            {
                out << delim;
            }
        }
        out << "\n";
    }
    return out.str();
}

} // namespace parse
