#pragma once

/**
 * @file wtlIO.hpp
 * @brief Console I/O, formatting, dictionary, JSON, and string encoding APIs.
 */

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <list>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#include <windows.h>

#include <wtlThrowError.hpp>

namespace wtl
{
    /**
     * @brief Rectangle coordinates and match status in image or screen space.
     */
    struct ImageRect
    {
        int topX;
        int topY;
        int btnX;
        int btnY;
        bool result;
    };

    /**
     * @brief Console color represented by RGB components or a named color.
     */
    class Color
    {
    private:
        int red_ = -1;
        int green_ = -1;
        int blue_ = -1;

    public:
        /// Construct a color that leaves the current console color unchanged.
        Color() = default;

        /// Construct a color from RGB components.
        Color(int red, int green, int blue);

        /// Construct a color from a name such as "red" or a value such as "#FF0000".
        explicit Color(const std::string& name);

        /// Return the Windows console color attribute.
        WORD getConsoleColor() const;

        /// Return true when no explicit color was selected.
        bool isNoColor() const;

        /// Return the RGB components as a tuple.
        std::tuple<int, int, int> getRgb() const;
    };

    /**
     * @brief Detect and convert text between UTF, GBK, Big5, and Latin-1 encodings.
     */
    class StringCode
    {
    public:
        /// Convert a GBK/ANSI string to UTF-8.
        std::string gbkToUtf8(const std::string& gbkStr);

        /// Convert a UTF-8 string to GBK/ANSI.
        std::string utf8ToGbk(const std::string& utf8Str);

        /// Convert an ANSI string to a wide string.
        std::wstring strToWStr(const std::string& str);

        /// Convert a string to wide text using UTF-8 when useUtf8 is true.
        std::wstring strToWStr(const std::string& str, bool useUtf8);

        /// Convert a wide string to UTF-8.
        std::string wStrToStr(const std::wstring& wstr);

        /// Detect the source encoding and convert the text to targetEncoding.
        std::string stringChangeEncoding(
                const std::string& str,
                const std::string& targetEncoding);

        /// Return the detected encoding name.
        std::string checkStringCode(const std::string& str);
    };

    /// Configure the console input and output code pages for UTF-8.
    void useConsoleUtf8();

    /// Print an optional prompt and read one line from standard input.
    std::string input(const std::string& informText, const std::string& color = "");

    /**
     * @brief Format and print a timestamped debug message.
     * @return The formatted message.
     */
    std::string debugMessage(
            const std::string& message,
            const char* file = __builtin_FILE(),
            const char* funcName = __builtin_FUNCTION(),
            int line = __builtin_LINE(),
            const std::string& debugModel = "INFO",
            const std::string& outputColor = "green");

#define DebugMessage(message, model, color) \
    debugMessage(message, __FILE__, __func__, __LINE__, model, color)

    template<typename Key, typename Value>
    class Dict;

    /**
     * @brief Insertion-ordered dictionary with JSON serialization support.
     */
    template<typename Key, typename Value>
    class Dict
    {
    private:
        using KeyValuePair = std::pair<Key, Value>;
        using ListType = std::list<KeyValuePair>;
        using MapType = std::unordered_map<Key, typename ListType::iterator>;

        ListType orderList_;
        MapType lookupMap_;

    public:
        /// Construct an empty dictionary.
        Dict() = default;

        /// Construct a dictionary from key-value pairs.
        Dict(std::initializer_list<std::pair<Key, Value>> initList);

        /// Copy a dictionary while preserving insertion order.
        Dict(const Dict& other);

        /// Replace this dictionary with a copy of another dictionary.
        Dict& operator=(const Dict& other);

        /// Return the value for key, inserting a default value when absent.
        Value& operator[](const Key& key);

        /// Return the value for key or throw when the key is absent.
        const Value& operator[](const Key& key) const;

        /// Return the value for key or defaultValue when the key is absent.
        Value get(const Key& key, const Value& defaultValue = Value{}) const;

        /// Insert or replace a key-value pair.
        void insert(const Key& key, const Value& value);

        /// Remove a key and return true when it existed.
        bool pop(const Key& key);

        /// Return true when the key exists.
        bool contains(const Key& key) const;

        /// Return the insertion-ordered key-value list.
        ListType& items();

        /// Return the insertion-ordered key-value list.
        const ListType& items() const;

        /// Merge values from another dictionary.
        void update(const Dict& other);

        /// Return the existing value or insert and return defaultValue.
        Value& setDefault(const Key& key, const Value& defaultValue);

        /// Return keys in insertion order.
        std::vector<Key> keys() const;

        /// Return values in insertion order.
        std::vector<Value> values() const;

        /// Serialize the dictionary to a JSON-like string.
        std::string dictToString() const;

        /// Serialize the dictionary to JSON text.
        std::string dumps() const;

        /// Parse a JSON object into a dictionary.
        static Dict loads(const std::string& jsonStr);

        /// Return the number of entries.
        size_t size() const;

        /// Return true when the dictionary is empty.
        bool empty() const;

        /// Remove all entries.
        void clear();
    };

    /**
     * @brief JSON value used by dictionary parsing and serialization.
     */
    class JsonValue
    {
    public:
        /// JSON value types.
        enum Type
        {
            Null,
            String,
            Number,
            Bool,
            Array,
            Object
        };

        /// Construct a null value.
        JsonValue();

        /// Construct a string value.
        JsonValue(const std::string& value);

        /// Construct a string value from a C string.
        JsonValue(const char* value);

        /// Construct a numeric value.
        JsonValue(double value);

        /// Construct a boolean value.
        JsonValue(bool value);

        /// Construct an array value.
        JsonValue(const std::vector<JsonValue>& value);

        /// Construct an object value.
        JsonValue(const Dict<std::string, JsonValue>& value);

        Type type = Null;
        std::string strVal;
        double numVal = 0.0;
        bool boolVal = false;
        std::vector<JsonValue> arrVal;
        Dict<std::string, JsonValue> objVal;
    };

    /// Serialize a JSON value to text.
    std::string jsonValueToString(const JsonValue& value);

    /// Parse a JSON object into an insertion-ordered dictionary.
    Dict<std::string, JsonValue> stringToJson(const std::string& jsonStr);

    namespace detail
    {
        template<typename T>
        struct is_std_map : std::false_type
        {
        };

        template<typename Key, typename T, typename Compare, typename Alloc>
        struct is_std_map<std::map<Key, T, Compare, Alloc>> : std::true_type
        {
        };

        template<typename T>
        struct is_std_unordered_map : std::false_type
        {
        };

        template<typename Key, typename T, typename Hash, typename Equal, typename Alloc>
        struct is_std_unordered_map<std::unordered_map<Key, T, Hash, Equal, Alloc>>
                : std::true_type
        {
        };

        template<typename T>
        struct is_std_pair : std::false_type
        {
        };

        template<typename First, typename Second>
        struct is_std_pair<std::pair<First, Second>> : std::true_type
        {
        };

        template<typename T>
        inline constexpr bool isStringLikeV =
                std::is_same_v<std::decay_t<T>, std::string> ||
                std::is_same_v<std::decay_t<T>, const char*> ||
                std::is_same_v<std::decay_t<T>, char*>;

        template<typename T>
        inline constexpr bool isCharV =
                std::is_same_v<std::decay_t<T>, char>;

        inline std::string escapeJson(const std::string& value)
        {
            std::string result;
            result.reserve(value.size());

            for (char ch : value)
            {
                switch (ch)
                {
                    case '\\':
                        result += "\\\\";
                        break;
                    case '"':
                        result += "\\\"";
                        break;
                    case '\n':
                        result += "\\n";
                        break;
                    case '\r':
                        result += "\\r";
                        break;
                    case '\t':
                        result += "\\t";
                        break;
                    case '\b':
                        result += "\\b";
                        break;
                    case '\f':
                        result += "\\f";
                        break;
                    default:
                        result += ch;
                        break;
                }
            }

            return result;
        }

        inline std::string quoteJson(const std::string& value)
        {
            return "\"" + escapeJson(value) + "\"";
        }

        template<typename T>
        std::string scalarToString(const T& value)
        {
            std::ostringstream stream;
            stream << value;
            return stream.str();
        }

        inline std::string scalarToString(const std::string& value)
        {
            return value;
        }

        inline std::string scalarToString(const char* value)
        {
            return value == nullptr ? "" : std::string(value);
        }

        inline std::string scalarToString(char value)
        {
            return std::string(1, value);
        }

        inline std::string scalarToString(bool value)
        {
            return value ? "true" : "false";
        }

        template<size_t Size>
        inline std::string scalarToString(const char (&value)[Size])
        {
            return std::string(value);
        }

        template<typename T>
        std::string toJsonToken(const T& value);

        template<typename T>
        std::string toDisplayString(const T& value);

        template<typename Value>
        Value jsonToValue(const JsonValue& value)
        {
            if constexpr (std::is_same_v<Value, JsonValue>)
            {
                return value;
            }
            else if constexpr (std::is_same_v<Value, std::string>)
            {
                if (value.type == JsonValue::String)
                {
                    return value.strVal;
                }
                if (value.type == JsonValue::Number)
                {
                    return scalarToString(value.numVal);
                }
                if (value.type == JsonValue::Bool)
                {
                    return value.boolVal ? "true" : "false";
                }
                return "";
            }
            else if constexpr (std::is_same_v<Value, double>)
            {
                if (value.type == JsonValue::Number)
                {
                    return value.numVal;
                }
                if (value.type == JsonValue::String)
                {
                    return std::stod(value.strVal);
                }
                return 0.0;
            }
            else if constexpr (std::is_integral_v<Value> && !std::is_same_v<Value, bool>)
            {
                if (value.type == JsonValue::Number)
                {
                    return static_cast<Value>(value.numVal);
                }
                if (value.type == JsonValue::String)
                {
                    return static_cast<Value>(std::stoll(value.strVal));
                }
                return Value{};
            }
            else if constexpr (std::is_same_v<Value, bool>)
            {
                if (value.type == JsonValue::Bool)
                {
                    return value.boolVal;
                }
                if (value.type == JsonValue::Number)
                {
                    return value.numVal != 0.0;
                }
                if (value.type == JsonValue::String)
                {
                    return value.strVal == "true";
                }
                return false;
            }
            else if constexpr (std::is_same_v<Value, Dict<std::string, JsonValue>>)
            {
                return value.type == JsonValue::Object
                        ? value.objVal
                        : Dict<std::string, JsonValue>{};
            }
            else if constexpr (is_std_map<Value>::value)
            {
                Value result;
                if (value.type == JsonValue::Object)
                {
                    for (const auto& [key, item] : value.objVal.items())
                    {
                        using MappedType = typename Value::mapped_type;
                        result.insert({key, jsonToValue<MappedType>(item)});
                    }
                }
                return result;
            }
            else
            {
                return Value{};
            }
        }

        class Printer
        {
        private:
            inline static Color currentColor_;
            inline static std::vector<Color> colorStack_;

            struct BraceInfo
            {
                size_t count = 0;
                size_t required = 0;
                bool valid = true;
            };

            static void appendLiteral(std::ostringstream& output, const std::string& text)
            {
                for (size_t index = 0; index < text.size(); ++index)
                {
                    output << text[index];
                    if (text[index] == '}' &&
                        index + 1 < text.size() &&
                        text[index + 1] == '}')
                    {
                        ++index;
                    }
                }
            }

            static BraceInfo countBraces(const std::string& text)
            {
                BraceInfo info;
                size_t autoCount = 0;
                size_t maxExplicit = 0;

                const auto allDigits = [](const std::string& value)
                {
                    return !value.empty() &&
                           value.find_first_not_of("0123456789") == std::string::npos;
                };

                for (size_t index = 0; index < text.size();)
                {
                    if (text[index] == '{')
                    {
                        if (index + 1 < text.size() && text[index + 1] == '{')
                        {
                            index += 2;
                            continue;
                        }

                        const size_t close = text.find('}', index + 1);
                        if (close == std::string::npos)
                        {
                            info.valid = false;
                            break;
                        }

                        const std::string placeholder =
                                text.substr(index + 1, close - index - 1);
                        if (placeholder.empty())
                        {
                            ++autoCount;
                        }
                        else
                        {
                            const size_t colon = placeholder.find(':');
                            const std::string indexPart =
                                    colon == std::string::npos
                                    ? placeholder
                                    : placeholder.substr(0, colon);

                            if (colon != std::string::npos)
                            {
                                const std::string spec = placeholder.substr(colon + 1);
                                if (spec.empty())
                                {
                                    info.valid = false;
                                }
                            }

                            if (indexPart.empty())
                            {
                                ++autoCount;
                            }
                            else if (allDigits(indexPart))
                            {
                                const size_t explicitIndex = std::stoul(indexPart);
                                maxExplicit = (std::max)(maxExplicit, explicitIndex + 1);
                            }
                            else
                            {
                                info.valid = false;
                            }
                        }

                        ++info.count;
                        index = close + 1;
                    }
                    else if (text[index] == '}')
                    {
                        if (index + 1 < text.size() && text[index + 1] == '}')
                        {
                            index += 2;
                        }
                        else
                        {
                            info.valid = false;
                            break;
                        }
                    }
                    else
                    {
                        ++index;
                    }
                }

                info.required = (std::max)(autoCount, maxExplicit);
                return info;
            }

            static std::string applyFormatSpec(
                    const std::string& value,
                    const std::string& spec)
            {
                if (spec.empty())
                {
                    return value;
                }

                try
                {
                    if (spec.back() == 'f')
                    {
                        const size_t dot = spec.find('.');
                        if (dot == std::string::npos)
                        {
                            return value;
                        }

                        std::string precisionText = spec.substr(dot + 1);
                        precisionText.erase(
                                std::remove_if(
                                        precisionText.begin(),
                                        precisionText.end(),
                                        [](char ch) { return !std::isdigit(
                                                static_cast<unsigned char>(ch)); }),
                                precisionText.end());

                        if (precisionText.empty())
                        {
                            return value;
                        }

                        size_t consumed = 0;
                        const double number = std::stod(value, &consumed);
                        if (consumed != value.size())
                        {
                            return value;
                        }

                        std::ostringstream output;
                        output << std::fixed
                               << std::setprecision(std::stoi(precisionText))
                               << number;
                        return output.str();
                    }

                    if (spec.back() == 'd' || spec.back() == 'i')
                    {
                        const std::string widthText = spec.substr(0, spec.size() - 1);
                        if (widthText.empty())
                        {
                            return value;
                        }

                        const bool zeroFill = widthText.front() == '0';
                        std::string digits = widthText;
                        if (zeroFill)
                        {
                            digits.erase(digits.begin());
                        }
                        if (digits.empty() ||
                            digits.find_first_not_of("0123456789") != std::string::npos)
                        {
                            return value;
                        }

                        std::ostringstream output;
                        if (zeroFill)
                        {
                            output << std::setfill('0');
                        }
                        output << std::setw(std::stoi(digits))
                               << std::stoll(value);
                        return output.str();
                    }
                }
                catch (const std::exception&)
                {
                    return value;
                }

                return value;
            }

        public:
            template<typename T>
            static std::string toString(const T& value)
            {
                return scalarToString(value);
            }

            static std::string toString(const std::string& value)
            {
                return value;
            }

            static std::string toString(const char* value)
            {
                return scalarToString(value);
            }

            template<size_t Size>
            static std::string toString(const char (&value)[Size])
            {
                return scalarToString(value);
            }

            static std::string toString(bool value)
            {
                return scalarToString(value);
            }

            template<typename T>
            static std::string toString(const std::vector<T>& values)
            {
                std::ostringstream output;
                output << "[";
                for (size_t index = 0; index < values.size(); ++index)
                {
                    if (index != 0)
                    {
                        output << ", ";
                    }
                    output << toJsonToken(values[index]);
                }
                output << "]";
                return output.str();
            }

            template<typename T, size_t Size>
            static std::string toString(const T (&values)[Size])
            {
                std::ostringstream output;
                output << "[";
                for (size_t index = 0; index < Size; ++index)
                {
                    if (index != 0)
                    {
                        output << ", ";
                    }
                    output << toJsonToken(values[index]);
                }
                output << "]";
                return output.str();
            }

            template<typename Key, typename Value>
            static std::string toString(const Dict<Key, Value>& dict)
            {
                std::ostringstream output;
                output << "{";
                size_t index = 0;
                for (const auto& [key, value] : dict.items())
                {
                    if (index++ != 0)
                    {
                        output << ",";
                    }
                    output << quoteJson(toString(key)) << ":"
                           << toJsonToken(value);
                }
                output << "}";
                return output.str();
            }

            template<typename Key, typename Value>
            static std::string toString(const std::map<Key, Value>& values)
            {
                std::ostringstream output;
                output << "{";
                size_t index = 0;
                for (const auto& [key, value] : values)
                {
                    if (index++ != 0)
                    {
                        output << ",";
                    }
                    output << quoteJson(toString(key)) << ":"
                           << toJsonToken(value);
                }
                output << "}";
                return output.str();
            }

            template<typename Key, typename Value>
            static std::string toString(const std::unordered_map<Key, Value>& values)
            {
                std::ostringstream output;
                output << "{";
                size_t index = 0;
                for (const auto& [key, value] : values)
                {
                    if (index++ != 0)
                    {
                        output << ",";
                    }
                    output << quoteJson(toString(key)) << ":"
                           << toJsonToken(value);
                }
                output << "}";
                return output.str();
            }

            template<typename... Args>
            static std::string toString(const std::tuple<Args...>& values)
            {
                std::ostringstream output;
                output << "(";
                size_t index = 0;
                std::apply(
                        [&output, &index](const auto&... item)
                        {
                            const auto append = [&output, &index](const auto& value)
                            {
                                if (index++ != 0)
                                {
                                    output << ", ";
                                }
                                output << toJsonToken(value);
                            };
                            const int unpack[] = {0, (append(item), 0)...};
                            (void)unpack;
                        },
                        values);
                output << ")";
                return output.str();
            }

            template<typename First, typename Second>
            static std::string toString(const std::pair<First, Second>& value)
            {
                return "(" + toJsonToken(value.first) + ", " +
                       toJsonToken(value.second) + ")";
            }

            template<typename... Args>
            static std::string format(const std::string& fmt, Args&&... args)
            {
                const std::vector<std::string> arguments = {
                        toString(std::forward<Args>(args))...
                };
                const size_t total = sizeof...(args);

                std::ostringstream output;
                size_t position = 0;
                size_t currentIndex = 0;
                size_t maxUsed = 0;

                while (position < fmt.size())
                {
                    const size_t open = fmt.find('{', position);
                    if (open == std::string::npos)
                    {
                        appendLiteral(output, fmt.substr(position));
                        break;
                    }

                    appendLiteral(output, fmt.substr(position, open - position));

                    if (open + 1 < fmt.size() && fmt[open + 1] == '{')
                    {
                        output << '{';
                        position = open + 2;
                        continue;
                    }

                    const size_t close = fmt.find('}', open + 1);
                    if (close == std::string::npos)
                    {
                        ThrowError::showError(
                                "Unmatched '{' in format string (fmt=\"" +
                                fmt + "\")");
                    }

                    const std::string placeholder =
                            fmt.substr(open + 1, close - open - 1);
                    const size_t colon = placeholder.find(':');
                    const std::string indexPart =
                            colon == std::string::npos
                            ? placeholder
                            : placeholder.substr(0, colon);
                    const std::string spec =
                            colon == std::string::npos
                            ? std::string{}
                            : placeholder.substr(colon + 1);

                    size_t argumentIndex = 0;
                    if (indexPart.empty())
                    {
                        argumentIndex = currentIndex++;
                    }
                    else
                    {
                        try
                        {
                            size_t consumed = 0;
                            argumentIndex = std::stoul(indexPart, &consumed);
                            if (consumed != indexPart.size())
                            {
                                ThrowError::showError(
                                        "Invalid argument index in format string (fmt=\"" +
                                        fmt + "\")");
                            }
                        }
                        catch (const std::exception&)
                        {
                            ThrowError::showError(
                                    "Invalid argument index in format string (fmt=\"" +
                                    fmt + "\")");
                        }
                    }

                    maxUsed = (std::max)(maxUsed, argumentIndex + 1);
                    if (argumentIndex >= total)
                    {
                        ThrowError::showError(
                                "Too few arguments for format string (fmt=\"" +
                                fmt + "\", args=" + std::to_string(total) + ")");
                    }

                    output << applyFormatSpec(
                            arguments[argumentIndex],
                            spec);
                    position = close + 1;
                }

                if (maxUsed < total)
                {
                    ThrowError::showError(
                            "Too many arguments for format string (fmt=\"" +
                            fmt + "\", args=" + std::to_string(total) +
                            ", used=" + std::to_string(maxUsed) + ")");
                }

                return output.str();
            }

            template<typename T, typename... Args>
            static void println(const T& first, const Args&... rest)
            {
                if (canFormat(first, rest...))
                {
                    std::cout << format(toString(first), rest...) << std::endl;
                    return;
                }

                print(first, rest...);
                std::cout << std::endl;
            }

            template<typename T, typename... Args>
            static void println(const Color& color, const T& first, const Args&... rest)
            {
                setColor(color);
                println(first, rest...);
                resetColor();
            }

            template<typename T, typename... Args>
            static void print(const T& first, const Args&... rest)
            {
                if (canFormat(first, rest...))
                {
                    std::cout << format(toString(first), rest...);
                    return;
                }

                std::cout << toString(first);
                printRest(rest...);
            }

            template<typename T, typename... Args>
            static void print(const Color& color, const T& first, const Args&... rest)
            {
                setColor(color);
                print(first, rest...);
                resetColor();
            }

            static void setColor(const Color& color);
            static void resetColor();
            static void pushColor(const Color& color);
            static void popColor();

            static void gotoXy(int x, int y)
            {
                const COORD coord = {
                        static_cast<SHORT>(x),
                        static_cast<SHORT>(y)
                };
                SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
            }

            static void clearLine()
            {
                const HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
                CONSOLE_SCREEN_BUFFER_INFO info{};
                if (!GetConsoleScreenBufferInfo(console, &info))
                {
                    return;
                }

                DWORD written = 0;
                FillConsoleOutputCharacter(
                        console,
                        ' ',
                        info.dwSize.X - info.dwCursorPosition.X,
                        info.dwCursorPosition,
                        &written);
                SetConsoleCursorPosition(console, info.dwCursorPosition);
            }

        private:
            static void printRest()
            {
            }

            template<typename First, typename... Rest>
            static void printRest(const First& first, const Rest&... rest)
            {
                std::cout << ' ' << toString(first);
                printRest(rest...);
            }

            template<typename T, typename... Args>
            static bool canFormat(const T& first, const Args&... rest)
            {
                if constexpr (std::is_convertible_v<const T&, std::string> &&
                              sizeof...(rest) > 0)
                {
                    const BraceInfo info = countBraces(toString(first));
                    return info.valid &&
                           info.count > 0 &&
                           info.required == sizeof...(rest);
                }
                else
                {
                    return false;
                }
            }
        };

        template<typename T>
        std::string toJsonToken(const T& value)
        {
            if constexpr (isStringLikeV<T>)
            {
                return quoteJson(scalarToString(value));
            }
            else if constexpr (isCharV<T>)
            {
                return quoteJson(std::string(1, value));
            }
            else if constexpr (std::is_same_v<std::decay_t<T>, JsonValue>)
            {
                return jsonValueToString(value);
            }
            else if constexpr (std::is_same_v<std::decay_t<T>, bool>)
            {
                return value ? "true" : "false";
            }
            else if constexpr (is_std_map<std::decay_t<T>>::value ||
                               is_std_unordered_map<std::decay_t<T>>::value)
            {
                return Printer::toString(value);
            }
            else if constexpr (is_std_pair<std::decay_t<T>>::value)
            {
                return Printer::toString(value);
            }
            else
            {
                return scalarToString(value);
            }
        }

        template<typename T>
        std::string toDisplayString(const T& value)
        {
            return Printer::toString(value);
        }
    }

    inline Color::Color(int red, int green, int blue)
            : red_(red), green_(green), blue_(blue)
    {
    }

    inline WORD Color::getConsoleColor() const
    {
        if (red_ == -1)
        {
            return 7;
        }

        const bool bright = red_ > 192 || green_ > 192 || blue_ > 192;
        int color = 0;
        if (red_ > 128)
        {
            color |= 4;
        }
        if (green_ > 128)
        {
            color |= 2;
        }
        if (blue_ > 128)
        {
            color |= 1;
        }
        return static_cast<WORD>(color | (bright ? 8 : 0));
    }

    inline bool Color::isNoColor() const
    {
        return red_ == -1 && green_ == -1 && blue_ == -1;
    }

    inline std::tuple<int, int, int> Color::getRgb() const
    {
        return {red_, green_, blue_};
    }

    inline JsonValue::JsonValue() = default;

    inline JsonValue::JsonValue(const std::string& value)
            : type(String), strVal(value)
    {
    }

    inline JsonValue::JsonValue(const char* value)
            : type(String), strVal(value == nullptr ? "" : value)
    {
    }

    inline JsonValue::JsonValue(double value)
            : type(Number), numVal(value)
    {
    }

    inline JsonValue::JsonValue(bool value)
            : type(Bool), boolVal(value)
    {
    }

    inline JsonValue::JsonValue(const std::vector<JsonValue>& value)
            : type(Array), arrVal(value)
    {
    }

    inline JsonValue::JsonValue(const Dict<std::string, JsonValue>& value)
            : type(Object), objVal(value)
    {
    }

    template<typename Key, typename Value>
    Dict<Key, Value>::Dict(std::initializer_list<std::pair<Key, Value>> initList)
    {
        for (const auto& item : initList)
        {
            insert(item.first, item.second);
        }
    }

    template<typename Key, typename Value>
    Dict<Key, Value>::Dict(const Dict& other)
    {
        *this = other;
    }

    template<typename Key, typename Value>
    Dict<Key, Value>& Dict<Key, Value>::operator=(const Dict& other)
    {
        if (this != &other)
        {
            clear();
            for (const auto& [key, value] : other.items())
            {
                insert(key, value);
            }
        }
        return *this;
    }

    template<typename Key, typename Value>
    Value& Dict<Key, Value>::operator[](const Key& key)
    {
        const auto found = lookupMap_.find(key);
        if (found != lookupMap_.end())
        {
            return found->second->second;
        }

        orderList_.push_back({key, Value{}});
        const auto listIterator = std::prev(orderList_.end());
        lookupMap_[key] = listIterator;
        return listIterator->second;
    }

    template<typename Key, typename Value>
    const Value& Dict<Key, Value>::operator[](const Key& key) const
    {
        const auto found = lookupMap_.find(key);
        if (found == lookupMap_.end())
        {
            ThrowError::showError("Key not found in dictionary");
        }
        return found->second->second;
    }

    template<typename Key, typename Value>
    Value Dict<Key, Value>::get(const Key& key, const Value& defaultValue) const
    {
        const auto found = lookupMap_.find(key);
        return found == lookupMap_.end() ? defaultValue : found->second->second;
    }

    template<typename Key, typename Value>
    void Dict<Key, Value>::insert(const Key& key, const Value& value)
    {
        (*this)[key] = value;
    }

    template<typename Key, typename Value>
    bool Dict<Key, Value>::pop(const Key& key)
    {
        const auto found = lookupMap_.find(key);
        if (found == lookupMap_.end())
        {
            return false;
        }

        orderList_.erase(found->second);
        lookupMap_.erase(found);
        return true;
    }

    template<typename Key, typename Value>
    bool Dict<Key, Value>::contains(const Key& key) const
    {
        return lookupMap_.find(key) != lookupMap_.end();
    }

    template<typename Key, typename Value>
    typename Dict<Key, Value>::ListType& Dict<Key, Value>::items()
    {
        return orderList_;
    }

    template<typename Key, typename Value>
    const typename Dict<Key, Value>::ListType& Dict<Key, Value>::items() const
    {
        return orderList_;
    }

    template<typename Key, typename Value>
    void Dict<Key, Value>::update(const Dict& other)
    {
        for (const auto& [key, value] : other.items())
        {
            insert(key, value);
        }
    }

    template<typename Key, typename Value>
    Value& Dict<Key, Value>::setDefault(const Key& key, const Value& defaultValue)
    {
        const auto found = lookupMap_.find(key);
        if (found != lookupMap_.end())
        {
            return found->second->second;
        }

        insert(key, defaultValue);
        return lookupMap_[key]->second;
    }

    template<typename Key, typename Value>
    std::vector<Key> Dict<Key, Value>::keys() const
    {
        std::vector<Key> result;
        result.reserve(orderList_.size());
        for (const auto& [key, value] : orderList_)
        {
            (void)value;
            result.push_back(key);
        }
        return result;
    }

    template<typename Key, typename Value>
    std::vector<Value> Dict<Key, Value>::values() const
    {
        std::vector<Value> result;
        result.reserve(orderList_.size());
        for (const auto& [key, value] : orderList_)
        {
            (void)key;
            result.push_back(value);
        }
        return result;
    }

    template<typename Key, typename Value>
    std::string Dict<Key, Value>::dictToString() const
    {
        std::ostringstream output;
        output << "{";
        size_t index = 0;
        for (const auto& [key, value] : orderList_)
        {
            if (index++ != 0)
            {
                output << ",";
            }
            output << detail::quoteJson(detail::scalarToString(key))
                   << ":" << detail::toJsonToken(value);
        }
        output << "}";
        return output.str();
    }

    template<typename Key, typename Value>
    std::string Dict<Key, Value>::dumps() const
    {
        return dictToString();
    }

    template<typename Key, typename Value>
    Dict<Key, Value> Dict<Key, Value>::loads(const std::string& jsonStr)
    {
        const auto parsed = stringToJson(jsonStr);
        Dict<Key, Value> result;
        for (const auto& [key, value] : parsed.items())
        {
            Key convertedKey{};
            if constexpr (std::is_same_v<Key, std::string>)
            {
                convertedKey = key;
            }
            else if constexpr (std::is_integral_v<Key>)
            {
                convertedKey = static_cast<Key>(std::stoll(key));
            }
            result.insert(
                    convertedKey,
                    detail::jsonToValue<Value>(value));
        }
        return result;
    }

    template<typename Key, typename Value>
    size_t Dict<Key, Value>::size() const
    {
        return orderList_.size();
    }

    template<typename Key, typename Value>
    bool Dict<Key, Value>::empty() const
    {
        return orderList_.empty();
    }

    template<typename Key, typename Value>
    void Dict<Key, Value>::clear()
    {
        orderList_.clear();
        lookupMap_.clear();
    }

    /**
     * @brief Format arguments using brace placeholders such as {} and {:03d}.
     * @throws std::runtime_error when the format string and arguments do not match.
     */
    template<typename... Args>
    std::string format(const std::string& fmt, Args&&... args)
    {
        return detail::Printer::format(fmt, std::forward<Args>(args)...);
    }

    /// Print values separated by spaces and append a newline.
    template<typename T, typename... Args>
    void println(const T& first, const Args&... rest)
    {
        detail::Printer::println(first, rest...);
    }

    /// Print colored values and append a newline.
    template<typename T, typename... Args>
    void println(const Color& color, const T& first, const Args&... rest)
    {
        detail::Printer::println(color, first, rest...);
    }

    /// Print values separated by spaces without appending a newline.
    template<typename T, typename... Args>
    void print(const T& first, const Args&... rest)
    {
        detail::Printer::print(first, rest...);
    }

    /// Print colored values without appending a newline.
    template<typename T, typename... Args>
    void print(const Color& color, const T& first, const Args&... rest)
    {
        detail::Printer::print(color, first, rest...);
    }

    inline void printUpdateLine()
    {
    }

    /// Clear the current line and print updated values.
    template<typename T, typename... Args>
    void printUpdateLine(const T& first, const Args&... rest)
    {
        detail::Printer::gotoXy(0, 0);
        detail::Printer::clearLine();
        print(first);
        printUpdateLine(rest...);
    }

    /// Clear the current line and print updated colored values.
    template<typename T, typename... Args>
    void printUpdateLine(const Color& color, const T& first, const Args&... rest)
    {
        detail::Printer::gotoXy(0, 0);
        detail::Printer::clearLine();
        print(color, first);
        printUpdateLine(rest...);
    }
}
