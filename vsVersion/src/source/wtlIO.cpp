#include "wtlIO.hpp"

/**
 * @file wtlIO.cpp
 * @brief Implementation of console I/O, JSON parsing, and string encoding.
 */

#include <chrono>
#include <cstring>
#include <ctime>
#include <limits>

namespace
{
    constexpr UINT kBig5CodePage = 950;

    // Parse #RGB and #RRGGBB color values.
    bool parseHexColor(
            const std::string& text,
            int& red,
            int& green,
            int& blue)
    {
        if (text.size() != 4 && text.size() != 7)
        {
            return false;
        }
        if (text.front() != '#')
        {
            return false;
        }

        try
        {
            if (text.size() == 4)
            {
                const std::string r(2, text[1]);
                const std::string g(2, text[2]);
                const std::string b(2, text[3]);
                red = std::stoi(r, nullptr, 16);
                green = std::stoi(g, nullptr, 16);
                blue = std::stoi(b, nullptr, 16);
            }
            else
            {
                red = std::stoi(text.substr(1, 2), nullptr, 16);
                green = std::stoi(text.substr(3, 2), nullptr, 16);
                blue = std::stoi(text.substr(5, 2), nullptr, 16);
            }
        }
        catch (const std::exception&)
        {
            return false;
        }

        return true;
    }

    // Resolve a named console color.
    bool mapColorName(
            const std::string& name,
            int& red,
            int& green,
            int& blue)
    {
        static const std::map<std::string, std::tuple<int, int, int>> colors = {
                {"black", {0, 0, 0}},
                {"red", {255, 0, 0}},
                {"green", {0, 255, 0}},
                {"blue", {0, 0, 255}},
                {"yellow", {255, 255, 0}},
                {"magenta", {255, 0, 255}},
                {"cyan", {0, 255, 255}},
                {"white", {255, 255, 255}},
                {"gray", {128, 128, 128}},
                {"orange", {255, 165, 0}},
                {"purple", {128, 0, 128}},
                {"pink", {255, 192, 203}}
        };

        const auto found = colors.find(name);
        if (found == colors.end())
        {
            return false;
        }

        std::tie(red, green, blue) = found->second;
        return true;
    }

    // Normalize user-facing encoding aliases to internal names.
    std::string normalizeEncodingName(const std::string& encoding)
    {
        std::string result = encoding;
        std::transform(
                result.begin(),
                result.end(),
                result.begin(),
                [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

        if (result == "utf-8" || result == "utf8")
        {
            return "utf8";
        }
        if (result == "utf-8bom" ||
            result == "utf8bom" ||
            result == "utf-8 with bom")
        {
            return "utf8bom";
        }
        if (result == "utf-16le" ||
            result == "utf16le" ||
            result == "utf-16 le" ||
            result == "utf-16" ||
            result == "utf16")
        {
            return "utf16le";
        }
        if (result == "utf-16be" ||
            result == "utf16be" ||
            result == "utf-16 be")
        {
            return "utf16be";
        }
        if (result == "utf-32le" ||
            result == "utf32le" ||
            result == "utf-32 le")
        {
            return "utf32le";
        }
        if (result == "utf-32be" ||
            result == "utf32be" ||
            result == "utf-32 be")
        {
            return "utf32be";
        }
        if (result == "gb2312" ||
            result == "gbk" ||
            result == "gb18030")
        {
            return "gbk";
        }
        if (result == "latin1" || result == "iso-8859-1")
        {
            return "latin1";
        }
        if (result == "ascii" || result == "us-ascii")
        {
            return "ascii";
        }
        return result;
    }

    // Convert a multibyte string to UTF-16 using the requested code page.
    std::wstring multibyteToWide(
            const std::string& text,
            UINT codePage,
            DWORD flags = 0)
    {
        if (text.empty())
        {
            return {};
        }

        const int length = MultiByteToWideChar(
                codePage,
                flags,
                text.data(),
                static_cast<int>(text.size()),
                nullptr,
                0);
        if (length <= 0)
        {
            return {};
        }

        std::wstring result(static_cast<size_t>(length), L'\0');
        if (MultiByteToWideChar(
                    codePage,
                    flags,
                    text.data(),
                    static_cast<int>(text.size()),
                    result.data(),
                    length) <= 0)
        {
            return {};
        }
        return result;
    }

    // Convert UTF-16 to a multibyte encoding using the requested code page.
    std::string wideToMultibyte(const std::wstring& text, UINT codePage)
    {
        if (text.empty())
        {
            return {};
        }

        const int length = WideCharToMultiByte(
                codePage,
                0,
                text.data(),
                static_cast<int>(text.size()),
                nullptr,
                0,
                nullptr,
                nullptr);
        if (length <= 0)
        {
            return {};
        }

        std::string result(static_cast<size_t>(length), '\0');
        if (WideCharToMultiByte(
                    codePage,
                    0,
                    text.data(),
                    static_cast<int>(text.size()),
                    result.data(),
                    length,
                    nullptr,
                    nullptr) <= 0)
        {
            return {};
        }
        return result;
    }

    // Detect and remove a supported Unicode byte-order mark.
    std::string removeBom(
            const std::string& text,
            std::string& detectedEncoding)
    {
        detectedEncoding.clear();
        if (text.empty())
        {
            return text;
        }

        const auto* data =
                reinterpret_cast<const unsigned char*>(text.data());
        const size_t size = text.size();

        if (size >= 4 &&
            data[0] == 0xFF &&
            data[1] == 0xFE &&
            data[2] == 0x00 &&
            data[3] == 0x00)
        {
            detectedEncoding = "utf32le";
            return text.substr(4);
        }
        if (size >= 4 &&
            data[0] == 0x00 &&
            data[1] == 0x00 &&
            data[2] == 0xFE &&
            data[3] == 0xFF)
        {
            detectedEncoding = "utf32be";
            return text.substr(4);
        }
        if (size >= 3 &&
            data[0] == 0xEF &&
            data[1] == 0xBB &&
            data[2] == 0xBF)
        {
            detectedEncoding = "utf8bom";
            return text.substr(3);
        }
        if (size >= 2 && data[0] == 0xFF && data[1] == 0xFE)
        {
            detectedEncoding = "utf16le";
            return text.substr(2);
        }
        if (size >= 2 && data[0] == 0xFE && data[1] == 0xFF)
        {
            detectedEncoding = "utf16be";
            return text.substr(2);
        }

        return text;
    }

    // Convert a detected source encoding to UTF-8.
    std::string convertToUtf8(
            const std::string& text,
            const std::string& fromEncoding,
            wtl::StringCode& converter)
    {
        if (text.empty() ||
            fromEncoding == "utf8" ||
            fromEncoding == "utf8bom" ||
            fromEncoding == "ascii")
        {
            return text;
        }

        if (fromEncoding == "gbk")
        {
            return converter.gbkToUtf8(text);
        }
        if (fromEncoding == "big5")
        {
            return wideToMultibyte(
                    multibyteToWide(text, kBig5CodePage),
                    CP_UTF8);
        }
        if (fromEncoding == "latin1")
        {
            std::wstring wide;
            wide.reserve(text.size());
            for (unsigned char ch : text)
            {
                wide.push_back(static_cast<wchar_t>(ch));
            }
            return wideToMultibyte(wide, CP_UTF8);
        }
        if (fromEncoding == "utf16le")
        {
            if (text.size() % 2 != 0)
            {
                return text;
            }

            std::wstring wide(text.size() / 2, L'\0');
            std::memcpy(wide.data(), text.data(), text.size());
            return wideToMultibyte(wide, CP_UTF8);
        }
        if (fromEncoding == "utf16be")
        {
            if (text.size() % 2 != 0)
            {
                return text;
            }

            const auto* bytes =
                    reinterpret_cast<const unsigned char*>(text.data());
            std::wstring wide(text.size() / 2, L'\0');
            for (size_t index = 0; index < text.size(); index += 2)
            {
                wide[index / 2] =
                        static_cast<wchar_t>(
                                (static_cast<unsigned int>(bytes[index]) << 8) |
                                bytes[index + 1]);
            }
            return wideToMultibyte(wide, CP_UTF8);
        }

        return text;
    }

    // Convert UTF-8 to the requested target encoding.
    std::string convertFromUtf8(
            const std::string& text,
            const std::string& toEncoding,
            wtl::StringCode& converter)
    {
        if (text.empty())
        {
            return text;
        }
        if (toEncoding == "utf8")
        {
            return text;
        }
        if (toEncoding == "utf8bom")
        {
            return std::string("\xEF\xBB\xBF") + text;
        }
        if (toEncoding == "ascii")
        {
            std::string result;
            result.reserve(text.size());
            for (size_t index = 0; index < text.size();)
            {
                const unsigned char ch =
                        static_cast<unsigned char>(text[index]);
                if (ch < 0x80)
                {
                    result.push_back(static_cast<char>(ch));
                    ++index;
                }
                else if ((ch & 0xE0) == 0xC0)
                {
                    result.push_back('?');
                    index += 2;
                }
                else if ((ch & 0xF0) == 0xE0)
                {
                    result.push_back('?');
                    index += 3;
                }
                else if ((ch & 0xF8) == 0xF0)
                {
                    result.push_back('?');
                    index += 4;
                }
                else
                {
                    result.push_back('?');
                    ++index;
                }
            }
            return result;
        }
        if (toEncoding == "gbk")
        {
            return converter.utf8ToGbk(text);
        }
        if (toEncoding == "big5")
        {
            return wideToMultibyte(
                    multibyteToWide(text, CP_UTF8),
                    kBig5CodePage);
        }
        if (toEncoding == "latin1")
        {
            const std::wstring wide = multibyteToWide(text, CP_UTF8);
            std::string result;
            result.reserve(wide.size());
            for (wchar_t ch : wide)
            {
                result.push_back(
                        ch < 256
                        ? static_cast<char>(ch)
                        : '?');
            }
            return result;
        }
        if (toEncoding == "utf16le" || toEncoding == "utf16be")
        {
            const std::wstring wide = multibyteToWide(text, CP_UTF8);
            std::string result(wide.size() * 2, '\0');
            for (size_t index = 0; index < wide.size(); ++index)
            {
                const auto value = static_cast<unsigned int>(wide[index]);
                if (toEncoding == "utf16le")
                {
                    result[index * 2] = static_cast<char>(value & 0xFF);
                    result[index * 2 + 1] =
                            static_cast<char>((value >> 8) & 0xFF);
                }
                else
                {
                    result[index * 2] =
                            static_cast<char>((value >> 8) & 0xFF);
                    result[index * 2 + 1] =
                            static_cast<char>(value & 0xFF);
                }
            }
            return result;
        }

        return text;
    }

    // Internal recursive-descent JSON parser.
    class JsonParser
    {
    private:
        size_t position_ = 0;
        std::string json_;

        void skipWhitespace()
        {
            while (position_ < json_.size() &&
                   std::isspace(
                           static_cast<unsigned char>(json_[position_])))
            {
                ++position_;
            }
        }

        char peek() const
        {
            return position_ < json_.size() ? json_[position_] : '\0';
        }

        std::string parseString()
        {
            skipWhitespace();
            if (position_ >= json_.size() || json_[position_] != '"')
            {
                return {};
            }

            ++position_;
            std::string result;
            while (position_ < json_.size())
            {
                const char ch = json_[position_++];
                if (ch == '"')
                {
                    break;
                }
                if (ch != '\\')
                {
                    result.push_back(ch);
                    continue;
                }
                if (position_ >= json_.size())
                {
                    break;
                }

                const char escaped = json_[position_++];
                switch (escaped)
                {
                    case '"':
                    case '\\':
                    case '/':
                        result.push_back(escaped);
                        break;
                    case 'b':
                        result.push_back('\b');
                        break;
                    case 'f':
                        result.push_back('\f');
                        break;
                    case 'n':
                        result.push_back('\n');
                        break;
                    case 'r':
                        result.push_back('\r');
                        break;
                    case 't':
                        result.push_back('\t');
                        break;
                    default:
                        result.push_back(escaped);
                        break;
                }
            }
            return result;
        }

        double parseNumber()
        {
            skipWhitespace();
            const size_t start = position_;

            if (position_ < json_.size() && json_[position_] == '-')
            {
                ++position_;
            }
            while (position_ < json_.size() &&
                   std::isdigit(
                           static_cast<unsigned char>(json_[position_])))
            {
                ++position_;
            }
            if (position_ < json_.size() && json_[position_] == '.')
            {
                ++position_;
                while (position_ < json_.size() &&
                       std::isdigit(
                               static_cast<unsigned char>(json_[position_])))
                {
                    ++position_;
                }
            }
            if (position_ < json_.size() &&
                (json_[position_] == 'e' || json_[position_] == 'E'))
            {
                ++position_;
                if (position_ < json_.size() &&
                    (json_[position_] == '+' || json_[position_] == '-'))
                {
                    ++position_;
                }
                while (position_ < json_.size() &&
                       std::isdigit(
                               static_cast<unsigned char>(json_[position_])))
                {
                    ++position_;
                }
            }

            const std::string number =
                    json_.substr(start, position_ - start);
            if (number.empty())
            {
                return 0.0;
            }

            try
            {
                return std::stod(number);
            }
            catch (const std::exception&)
            {
                return 0.0;
            }
        }

        bool parseBool()
        {
            skipWhitespace();
            if (json_.compare(position_, 4, "true") == 0)
            {
                position_ += 4;
                return true;
            }
            if (json_.compare(position_, 5, "false") == 0)
            {
                position_ += 5;
                return false;
            }
            return false;
        }

        std::vector<wtl::JsonValue> parseArray()
        {
            std::vector<wtl::JsonValue> result;
            skipWhitespace();
            if (position_ >= json_.size() || json_[position_] != '[')
            {
                return result;
            }

            ++position_;
            skipWhitespace();
            if (position_ < json_.size() && json_[position_] == ']')
            {
                ++position_;
                return result;
            }

            while (position_ < json_.size())
            {
                result.push_back(parseValue());
                skipWhitespace();
                if (position_ >= json_.size())
                {
                    break;
                }
                if (json_[position_] == ',')
                {
                    ++position_;
                    continue;
                }
                if (json_[position_] == ']')
                {
                    ++position_;
                    break;
                }
                break;
            }

            return result;
        }

        wtl::Dict<std::string, wtl::JsonValue> parseObject()
        {
            wtl::Dict<std::string, wtl::JsonValue> result;
            skipWhitespace();
            if (position_ >= json_.size() || json_[position_] != '{')
            {
                return result;
            }

            ++position_;
            skipWhitespace();
            if (position_ < json_.size() && json_[position_] == '}')
            {
                ++position_;
                return result;
            }

            while (position_ < json_.size())
            {
                skipWhitespace();
                const std::string key = parseString();
                skipWhitespace();
                if (position_ >= json_.size() || json_[position_] != ':')
                {
                    break;
                }

                ++position_;
                result.insert(key, parseValue());
                skipWhitespace();
                if (position_ >= json_.size())
                {
                    break;
                }
                if (json_[position_] == ',')
                {
                    ++position_;
                    continue;
                }
                if (json_[position_] == '}')
                {
                    ++position_;
                    break;
                }
                break;
            }

            return result;
        }

    public:
        wtl::JsonValue parseValue()
        {
            skipWhitespace();
            if (position_ >= json_.size())
            {
                return {};
            }

            const char ch = peek();
            if (ch == '"')
            {
                return wtl::JsonValue(parseString());
            }
            if (ch == '{')
            {
                return wtl::JsonValue(parseObject());
            }
            if (ch == '[')
            {
                return wtl::JsonValue(parseArray());
            }
            if (ch == 't' || ch == 'f')
            {
                return wtl::JsonValue(parseBool());
            }
            if (ch == 'n' && json_.compare(position_, 4, "null") == 0)
            {
                position_ += 4;
                return {};
            }
            if (ch == '-' ||
                std::isdigit(static_cast<unsigned char>(ch)))
            {
                return wtl::JsonValue(parseNumber());
            }
            return {};
        }

        wtl::JsonValue parse(const std::string& json)
        {
            json_ = json;
            position_ = 0;
            return parseValue();
        }
    };
}

namespace wtl
{
    Color::Color(const std::string& name)
    {
        if (name.empty())
        {
            return;
        }
        if (name.front() == '#')
        {
            if (!parseHexColor(name, red_, green_, blue_))
            {
                red_ = green_ = blue_ = -1;
            }
            return;
        }

        if (!mapColorName(name, red_, green_, blue_))
        {
            red_ = green_ = blue_ = 0;
        }
    }

    void detail::Printer::setColor(const Color& color)
    {
        if (color.isNoColor())
        {
            return;
        }

        currentColor_ = color;
        SetConsoleTextAttribute(
                GetStdHandle(STD_OUTPUT_HANDLE),
                color.getConsoleColor());
    }

    void detail::Printer::resetColor()
    {
        currentColor_ = Color{};
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
    }

    void detail::Printer::pushColor(const Color& color)
    {
        colorStack_.push_back(currentColor_);
        setColor(color);
    }

    void detail::Printer::popColor()
    {
        if (colorStack_.empty())
        {
            resetColor();
            return;
        }

        const Color previous = colorStack_.back();
        colorStack_.pop_back();
        setColor(previous);
    }

    void useConsoleUtf8()
    {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }

    std::string input(
            const std::string& informText,
            const std::string& color)
    {
        if (!informText.empty())
        {
            if (color.empty())
            {
                print(informText);
            }
            else
            {
                print(Color(color), informText);
            }
        }

        std::string text;
        std::getline(std::cin, text);
        return text;
    }

    std::string debugMessage(
            const std::string& message,
            const char* file,
            const char* funcName,
            int line,
            const std::string& debugModel,
            const std::string& outputColor)
    {
        const auto now = std::chrono::system_clock::now();
        const auto milliseconds =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                        now.time_since_epoch()) %
                1000;
        const std::time_t currentTime =
                std::chrono::system_clock::to_time_t(now);
        std::tm localTime{};
        localtime_s(&localTime, &currentTime);

        char timeBuffer[24]{};
        std::strftime(
                timeBuffer,
                sizeof(timeBuffer),
                "%Y-%m-%d %H:%M:%S",
                &localTime);

        std::ostringstream timestamp;
        timestamp << timeBuffer
                  << "."
                  << std::setfill('0')
                  << std::setw(3)
                  << milliseconds.count();

        std::string fileName = file == nullptr ? "" : file;
        std::replace(fileName.begin(), fileName.end(), '\\', '/');
        const size_t slash = fileName.find_last_of('/');
        if (slash != std::string::npos)
        {
            fileName = fileName.substr(slash + 1);
        }

        const std::string text = format(
                "[{}] [in function:{}] [{}:{}] [{}] {}",
                timestamp.str(),
                funcName == nullptr ? "" : funcName,
                fileName,
                line,
                debugModel,
                message);
        println(Color(outputColor), text);
        return text;
    }

    std::string jsonValueToString(const JsonValue& value)
    {
        switch (value.type)
        {
            case JsonValue::String:
                return detail::quoteJson(value.strVal);
            case JsonValue::Number:
                return detail::scalarToString(value.numVal);
            case JsonValue::Bool:
                return value.boolVal ? "true" : "false";
            case JsonValue::Array:
            {
                std::string result = "[";
                for (size_t index = 0; index < value.arrVal.size(); ++index)
                {
                    if (index != 0)
                    {
                        result += ",";
                    }
                    result += jsonValueToString(value.arrVal[index]);
                }
                return result + "]";
            }
            case JsonValue::Object:
            {
                std::string result = "{";
                size_t index = 0;
                for (const auto& [key, item] : value.objVal.items())
                {
                    if (index++ != 0)
                    {
                        result += ",";
                    }
                    result += detail::quoteJson(key) + ":" +
                              jsonValueToString(item);
                }
                return result + "}";
            }
            default:
                return "null";
        }
    }

    Dict<std::string, JsonValue> stringToJson(const std::string& jsonStr)
    {
        JsonParser parser;
        const JsonValue root = parser.parse(jsonStr);
        return root.type == JsonValue::Object
                ? root.objVal
                : Dict<std::string, JsonValue>{};
    }

    std::string StringCode::gbkToUtf8(const std::string& gbkStr)
    {
        return wideToMultibyte(
                multibyteToWide(gbkStr, CP_ACP),
                CP_UTF8);
    }

    std::string StringCode::utf8ToGbk(const std::string& utf8Str)
    {
        return wideToMultibyte(
                multibyteToWide(utf8Str, CP_UTF8),
                CP_ACP);
    }

    std::wstring StringCode::strToWStr(const std::string& str)
    {
        return strToWStr(str, false);
    }

    std::wstring StringCode::strToWStr(
            const std::string& str,
            bool useUtf8)
    {
        return multibyteToWide(
                str,
                useUtf8 ? CP_UTF8 : CP_ACP);
    }

    std::string StringCode::wStrToStr(const std::wstring& wstr)
    {
        return wideToMultibyte(wstr, CP_UTF8);
    }

    std::string StringCode::stringChangeEncoding(
            const std::string& str,
            const std::string& targetEncoding)
    {
        if (str.empty())
        {
            return str;
        }

        std::string detectedEncoding;
        const std::string source = removeBom(str, detectedEncoding);
        if (detectedEncoding.empty())
        {
            detectedEncoding = checkStringCode(source);
        }

        const std::string from = normalizeEncodingName(detectedEncoding);
        const std::string to = normalizeEncodingName(targetEncoding);
        if (from == to)
        {
            return source;
        }

        const std::string utf8 = convertToUtf8(source, from, *this);
        return convertFromUtf8(utf8, to, *this);
    }

    std::string StringCode::checkStringCode(const std::string& str)
    {
        if (str.empty())
        {
            return "";
        }

        const auto* data =
                reinterpret_cast<const unsigned char*>(str.data());
        const size_t size = str.size();

        if (size >= 4 &&
            data[0] == 0xFF &&
            data[1] == 0xFE &&
            data[2] == 0x00 &&
            data[3] == 0x00)
        {
            return "utf32le";
        }
        if (size >= 4 &&
            data[0] == 0x00 &&
            data[1] == 0x00 &&
            data[2] == 0xFE &&
            data[3] == 0xFF)
        {
            return "utf32be";
        }
        if (size >= 3 &&
            data[0] == 0xEF &&
            data[1] == 0xBB &&
            data[2] == 0xBF)
        {
            return "utf8bom";
        }
        if (size >= 2 && data[0] == 0xFF && data[1] == 0xFE)
        {
            return "utf16le";
        }
        if (size >= 2 && data[0] == 0xFE && data[1] == 0xFF)
        {
            return "utf16be";
        }

        bool isUtf8 = true;
        size_t position = 0;
        size_t nonAscii = 0;
        while (position < size)
        {
            const unsigned char ch = data[position];
            if (ch < 0x80)
            {
                ++position;
            }
            else if ((ch & 0xE0) == 0xC0)
            {
                if (position + 1 >= size ||
                    (data[position + 1] & 0xC0) != 0x80)
                {
                    isUtf8 = false;
                    break;
                }
                ++nonAscii;
                position += 2;
            }
            else if ((ch & 0xF0) == 0xE0)
            {
                if (position + 2 >= size ||
                    (data[position + 1] & 0xC0) != 0x80 ||
                    (data[position + 2] & 0xC0) != 0x80)
                {
                    isUtf8 = false;
                    break;
                }
                ++nonAscii;
                position += 3;
            }
            else if ((ch & 0xF8) == 0xF0)
            {
                if (position + 3 >= size ||
                    (data[position + 1] & 0xC0) != 0x80 ||
                    (data[position + 2] & 0xC0) != 0x80 ||
                    (data[position + 3] & 0xC0) != 0x80)
                {
                    isUtf8 = false;
                    break;
                }
                ++nonAscii;
                position += 4;
            }
            else
            {
                isUtf8 = false;
                break;
            }
        }
        if (isUtf8)
        {
            return nonAscii == 0 ? "ascii" : "utf8";
        }

        bool isGb2312 = true;
        size_t gb2312Count = 0;
        for (position = 0; position < size;)
        {
            const unsigned char ch = data[position];
            if (ch < 0x80)
            {
                ++position;
            }
            else if (ch >= 0xA1 && ch <= 0xF7 &&
                     position + 1 < size &&
                     data[position + 1] >= 0xA1 &&
                     data[position + 1] <= 0xFE)
            {
                ++gb2312Count;
                position += 2;
            }
            else
            {
                isGb2312 = false;
                break;
            }
        }
        if (isGb2312 && gb2312Count > 0)
        {
            return "gb2312";
        }

        bool isGbk = true;
        size_t gbkCount = 0;
        for (position = 0; position < size;)
        {
            const unsigned char ch = data[position];
            if (ch < 0x80)
            {
                ++position;
            }
            else if (ch >= 0x81 && ch <= 0xFE &&
                     position + 1 < size &&
                     ((data[position + 1] >= 0x40 &&
                       data[position + 1] <= 0x7E) ||
                      (data[position + 1] >= 0x80 &&
                       data[position + 1] <= 0xFE)))
            {
                ++gbkCount;
                position += 2;
            }
            else
            {
                isGbk = false;
                break;
            }
        }
        if (isGbk && gbkCount > 0)
        {
            return "gbk";
        }

        bool isBig5 = true;
        size_t big5Count = 0;
        for (position = 0; position < size;)
        {
            const unsigned char ch = data[position];
            if (ch < 0x80)
            {
                ++position;
            }
            else if (ch >= 0xA1 && ch <= 0xFE &&
                     position + 1 < size &&
                     ((data[position + 1] >= 0x40 &&
                       data[position + 1] <= 0x7E) ||
                      (data[position + 1] >= 0xA1 &&
                       data[position + 1] <= 0xFE)))
            {
                ++big5Count;
                position += 2;
            }
            else
            {
                isBig5 = false;
                break;
            }
        }
        if (isBig5 && big5Count > 0)
        {
            return "big5";
        }

        if (size % 2 == 0)
        {
            size_t zeroCount = 0;
            for (size_t index = 0; index < size; ++index)
            {
                if (data[index] == 0)
                {
                    ++zeroCount;
                }
            }
            if (zeroCount > size / 3)
            {
                bool littleEndian = true;
                bool bigEndian = true;
                for (size_t index = 0; index < size; index += 2)
                {
                    if (data[index] == 0 && data[index + 1] != 0)
                    {
                        bigEndian = false;
                    }
                    if (data[index] != 0 && data[index + 1] == 0)
                    {
                        littleEndian = false;
                    }
                }
                if (littleEndian)
                {
                    return "utf16le";
                }
                if (bigEndian)
                {
                    return "utf16be";
                }
            }
        }

        bool isLatin1 = true;
        for (size_t index = 0; index < size; ++index)
        {
            if (data[index] >= 0x80 && data[index] < 0xA0)
            {
                isLatin1 = false;
                break;
            }
        }
        if (isLatin1)
        {
            return "latin1";
        }

        bool hasHighBytes = false;
        for (size_t index = 0; index < size; ++index)
        {
            if (data[index] > 0x7F)
            {
                hasHighBytes = true;
                break;
            }
        }
        if (hasHighBytes)
        {
            return "gbk";
        }
        return "binary/other";
    }
}
