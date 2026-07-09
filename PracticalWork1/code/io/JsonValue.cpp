#include "JsonValue.h"
#include <fstream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#else
// Інша платформа
#endif

namespace {
    // Робить вміст файлу незалежним від кодування:
    // якщо це валідний UTF-8 (з BOM чи без) конвертує в CP1251 (кодування консолі гри), інакше лишає як є
    std::string normalizeToConsoleCp(std::string text) {
        // Прибрати UTF-8 BOM, якщо є.
        if (text.size() >= 3 &&
            static_cast<unsigned char>(text[0]) == 0xEF &&
            static_cast<unsigned char>(text[1]) == 0xBB &&
            static_cast<unsigned char>(text[2]) == 0xBF) {
            text.erase(0, 3);
        }
        if (text.empty()) return text;

#ifdef _WIN32
        // Перевірка на UTF-8. ASCII теж валідний (конвертація тотожна).
        // Файл у CP1251 з кирилицею не проходить та лишається як є.
        int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            text.data(), static_cast<int>(text.size()), nullptr, 0);
        if (wlen <= 0) return text;

        std::wstring wide(static_cast<size_t>(wlen), L'\0');
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            text.data(), static_cast<int>(text.size()), &wide[0], wlen);

        int len = WideCharToMultiByte(1251, 0, wide.data(), wlen, nullptr, 0, nullptr, nullptr);
        if (len <= 0) return text;
        std::string out(static_cast<size_t>(len), '\0');
        WideCharToMultiByte(1251, 0, wide.data(), wlen, &out[0], len, nullptr, nullptr);
        return out;
#else
        // Інша платформа
#endif
    }
}

// CP1251 -> UTF-8 (для запису файлів, що читаються зовнішніми редакторами).
std::string JsonValue::cp1251ToUtf8(const std::string& s) {
    if (s.empty()) return s;
#ifdef _WIN32
    int wlen = MultiByteToWideChar(1251, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (wlen <= 0) return s;
    std::wstring w(static_cast<size_t>(wlen), L'\0');
    MultiByteToWideChar(1251, 0, s.data(), static_cast<int>(s.size()), &w[0], wlen);
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), wlen, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return s;
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), wlen, &out[0], len, nullptr, nullptr);
    return out;
#else
    // Інша платформа
#endif
}

// Конструктори

JsonValue::JsonValue()
    : type_(Type::Null), boolValue_(false), numberValue_(0.0) {
}

JsonValue::JsonValue(bool value)
    : type_(Type::Bool), boolValue_(value), numberValue_(0.0) {
}

JsonValue::JsonValue(double value)
    : type_(Type::Number), boolValue_(false), numberValue_(value) {
}

JsonValue::JsonValue(const std::string& value)
    : type_(Type::String), boolValue_(false), numberValue_(0.0), stringValue_(value) {
}

JsonValue::JsonValue(const char* value)
    : JsonValue(std::string(value)) {
}

// Тип значення

JsonValue::Type JsonValue::type() const { return type_; }
bool JsonValue::isNull()   const { return type_ == Type::Null; }
bool JsonValue::isBool()   const { return type_ == Type::Bool; }
bool JsonValue::isNumber() const { return type_ == Type::Number; }
bool JsonValue::isString() const { return type_ == Type::String; }
bool JsonValue::isArray()  const { return type_ == Type::Array; }
bool JsonValue::isObject() const { return type_ == Type::Object; }

// Доступ до об'єкта

bool JsonValue::has(const std::string& key) const {
    return isObject() && objectValue_.find(key) != objectValue_.end();
}

const JsonValue& JsonValue::at(const std::string& key) const {
    if (!isObject())
        throw std::runtime_error("JsonValue::at: значення не є об'єктом (ключ \"" + key + "\")");

    auto it = objectValue_.find(key);
    if (it == objectValue_.end())
        throw std::runtime_error("JsonValue::at: відсутній ключ \"" + key + "\"");

    return it->second;
}

// Доступ до масиву

size_t JsonValue::size() const {
    if (isArray())  return arrayValue_.size();
    if (isObject()) return objectValue_.size();
    return 0;
}

const JsonValue& JsonValue::at(size_t index) const {
    if (!isArray())
        throw std::runtime_error("JsonValue::at: значення не є масивом");
    if (index >= arrayValue_.size())
        throw std::runtime_error("JsonValue::at: індекс за межами масиву");
    return arrayValue_[index];
}

// Геттери для полів об'єкта

std::string JsonValue::getString(const std::string& key, const std::string& defaultValue) const {
    if (!has(key)) return defaultValue;
    return objectValue_.at(key).asString(defaultValue);
}

double JsonValue::getNumber(const std::string& key, double defaultValue) const {
    if (!has(key)) return defaultValue;
    return objectValue_.at(key).asNumber(defaultValue);
}

float JsonValue::getFloat(const std::string& key, float defaultValue) const {
    return static_cast<float>(getNumber(key, static_cast<double>(defaultValue)));
}

int JsonValue::getInt(const std::string& key, int defaultValue) const {
    return static_cast<int>(getNumber(key, static_cast<double>(defaultValue)));
}

bool JsonValue::getBool(const std::string& key, bool defaultValue) const {
    if (!has(key)) return defaultValue;
    return objectValue_.at(key).asBool(defaultValue);
}

std::vector<std::string> JsonValue::getStringArray(const std::string& key) const {
    std::vector<std::string> result;
    if (!has(key)) return result;

    const JsonValue& arr = objectValue_.at(key);
    if (!arr.isArray()) return result;

    for (const JsonValue& element : arr.arrayValue_)
        if (element.isString())
            result.push_back(element.stringValue_);

    return result;
}

// Геттери для самого значення

bool JsonValue::asBool(bool defaultValue) const {
    return isBool() ? boolValue_ : defaultValue;
}

double JsonValue::asNumber(double defaultValue) const {
    return isNumber() ? numberValue_ : defaultValue;
}

std::string JsonValue::asString(const std::string& defaultValue) const {
    return isString() ? stringValue_ : defaultValue;
}

// Пряма ітерація

const std::map<std::string, JsonValue>& JsonValue::objectItems() const {
    if (!isObject())
        throw std::runtime_error("JsonValue::objectItems: значення не є об'єктом");
    return objectValue_;
}

//  Розбір (parsing)

static std::runtime_error syntaxError(const std::string& message, size_t pos) {
    return std::runtime_error("JsonValue::parse: " + message + " (позиція " + std::to_string(pos) + ")");
}

void JsonValue::skipWhitespace(const std::string& s, size_t& i) {
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i])))
        ++i;
}

JsonValue JsonValue::parse(const std::string& text) {
    size_t i = 0;
    skipWhitespace(text, i);

    if (i >= text.size())
        throw syntaxError("порожній вхідний рядок", i);

    JsonValue value = parseValue(text, i);

    skipWhitespace(text, i);
    if (i != text.size())
        throw syntaxError("зайві символи після JSON-значення", i);

    return value;
}

JsonValue JsonValue::parseFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open())
        throw std::runtime_error("JsonValue::parseFile: не вдалося відкрити файл \"" + path + "\"");

    std::ostringstream buffer;
    buffer << file.rdbuf();

    try
    {
        return parse(normalizeToConsoleCp(buffer.str()));
    }
    catch (const std::exception& e) {
        throw std::runtime_error("JsonValue::parseFile: помилка в файлі \"" + path + "\": " + e.what());
    }
}

JsonValue JsonValue::parseValue(const std::string& s, size_t& i) {
    skipWhitespace(s, i);
    if (i >= s.size())
        throw syntaxError("неочікуваний кінець вхідних даних", i);

    switch (s[i]) {
    case '{': return parseObject(s, i);
    case '[': return parseArray (s, i);
    case '"': return parseString(s, i);
    case 't':
    case 'f':
    case 'n': return parseLiteral(s, i);
    default:  return parseNumber (s, i);
    }
}

JsonValue JsonValue::parseObject(const std::string& s, size_t& i) {
    // s[i] == '{'
    ++i;
    JsonValue result;
    result.type_ = Type::Object;

    skipWhitespace(s, i);
    if (i < s.size() && s[i] == '}') {
        ++i;
        return result;
    }

    while (true) {
        skipWhitespace(s, i);
        if (i >= s.size() || s[i] != '"')
            throw syntaxError("очікувався рядковий ключ об'єкта", i);

        JsonValue keyValue = parseString(s, i);

        skipWhitespace(s, i);
        if (i >= s.size() || s[i] != ':')
            throw syntaxError("очікувався символ ':' після ключа об'єкта", i);
        ++i;

        JsonValue value = parseValue(s, i);
        result.objectValue_[keyValue.stringValue_] = value;

        skipWhitespace(s, i);
        if (i >= s.size())
            throw syntaxError("неочікуваний кінець вхідних даних в об'єкті", i);

        if (s[i] == ',') { ++i; continue; }
        if (s[i] == '}') { ++i; break; }

        throw syntaxError("очікувався ',' або '}' в об'єкті", i);
    }

    return result;
}

JsonValue JsonValue::parseArray(const std::string& s, size_t& i) {
    // s[i] == '['
    ++i;
    JsonValue result;
    result.type_ = Type::Array;

    skipWhitespace(s, i);
    if (i < s.size() && s[i] == ']') {
        ++i;
        return result;
    }

    while (true) {
        JsonValue value = parseValue(s, i);
        result.arrayValue_.push_back(value);

        skipWhitespace(s, i);
        if (i >= s.size())
            throw syntaxError("неочікуваний кінець вхідних даних в масиві", i);

        if (s[i] == ',') { ++i; continue; }
        if (s[i] == ']') { ++i; break; }

        throw syntaxError("очікувався ',' або ']' в масиві", i);
    }

    return result;
}

JsonValue JsonValue::parseString(const std::string& s, size_t& i) {
    // s[i] == '"'
    ++i;
    std::string out;

    while (true) {
        if (i >= s.size())
            throw syntaxError("незакритий рядок", i);

        char c = s[i];

        if (c == '"') { ++i; break; }

        if (c == '\\') {
            ++i;
            if (i >= s.size())
                throw syntaxError("незакрита escape-послідовність", i);

            char esc = s[i];
            switch (esc) {
            case '"':  out += '"';  break;
            case '\\': out += '\\'; break;
            case '/':  out += '/';  break;
            case 'b':  out += '\b'; break;
            case 'f':  out += '\f'; break;
            case 'n':  out += '\n'; break;
            case 'r':  out += '\r'; break;
            case 't':  out += '\t'; break;
            case 'u':
            {
                // Підтримуємо лише кодові точки в межах одного байта (ASCII/Latin-1),
                if (i + 4 >= s.size())
                    throw syntaxError("неповна \\u escape-послідовність", i);
                std::string hex = s.substr(i + 1, 4);
                for (char hc : hex)
                    if (!std::isxdigit(static_cast<unsigned char>(hc)))
                        throw syntaxError("некоректна \\u escape-послідовність", i);
                unsigned int codepoint = static_cast<unsigned int>(std::stoul(hex, nullptr, 16));
                out += static_cast<char>(codepoint & 0xFF);
                i += 4;
                break;
            }
            default:
                throw syntaxError("невідома escape-послідовність", i);
            }
            ++i;
        }
        else
        {
            out += c;
            ++i;
        }
    }

    JsonValue result;
    result.type_ = Type::String;
    result.stringValue_ = out;
    return result;
}

JsonValue JsonValue::parseNumber(const std::string& s, size_t& i) {
    size_t start = i;

    if (i < s.size() && s[i] == '-') ++i;

    if (i >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i])))
        throw syntaxError("очікувалось число", i);

    while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;

    if (i < s.size() && s[i] == '.') {
        ++i;
        if (i >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i])))
            throw syntaxError("очікувалась цифра після '.'", i);
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;
    }

    if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
        ++i;
        if (i < s.size() && (s[i] == '+' || s[i] == '-')) ++i;
        if (i >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i])))
            throw syntaxError("очікувалась цифра в показнику степеня", i);
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;
    }

    double value = std::stod(s.substr(start, i - start));

    JsonValue result;
    result.type_ = Type::Number;
    result.numberValue_ = value;
    return result;
}

JsonValue JsonValue::parseLiteral(const std::string& s, size_t& i) {
    if (s.compare(i, 4, "true") == 0) {
        i += 4;
        JsonValue result;
        result.type_ = Type::Bool;
        result.boolValue_ = true;
        return result;
    }
    if (s.compare(i, 5, "false") == 0) {
        i += 5;
        JsonValue result;
        result.type_ = Type::Bool;
        result.boolValue_ = false;
        return result;
    }
    if (s.compare(i, 4, "null") == 0) {
        i += 4;
        return JsonValue(); // Type::Null
    }

    throw syntaxError("невідомий літерал", i);
}
