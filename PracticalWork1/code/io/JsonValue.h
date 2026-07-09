#pragma once
#include <string>
#include <vector>
#include <map>
#include <stdexcept>

// Мінімальний клас для роботи з JSON: розбір (parse) рядка/файлу
// в дерево значень та зручний доступ до полів об'єктів/елементів масивів.
class JsonValue
{
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    // За замовчуванням створює значення типу Null.
    JsonValue();
    JsonValue(bool value);
    JsonValue(double value);
    JsonValue(const std::string& value);
    JsonValue(const char* value);

    // Розбір

    // Розбирає JSON з рядка. Кидає std::runtime_error при синтаксичній помилці.
    static JsonValue parse(const std::string& text);

    // Зчитує файл повністю та розбирає його як JSON.
    // Кидає std::runtime_error, якщо файл не вдалося відкрити або JSON некоректний.
    static JsonValue parseFile(const std::string& path);

    // Кодування: CP1251 переводиться в UTF-8.
    static std::string cp1251ToUtf8(const std::string& s);

    // Тип значення

    Type type() const;
    bool isNull()   const;
    bool isBool()   const;
    bool isNumber() const;
    bool isString() const;
    bool isArray()  const;
    bool isObject() const;

    // Доступ до полів об'єкта

    // Чи є дане значення об'єктом з таким ключем.
    bool has(const std::string& key) const;

    // Повертає значення поля об'єкта за ключем.
    // Кидає std::runtime_error, якщо значення не є об'єктом або ключ відсутній.
    const JsonValue& at(const std::string& key) const;

    // Доступ до елементів масиву

    // Кількість елементів масиву / полів об'єкта (0 для інших типів).
    size_t size() const;

    // Повертає елемент масиву за індексом.
    // Кидає std::runtime_error, якщо значення не є масивом або індекс за межами.
    const JsonValue& at(size_t index) const;

    // Геттери для полів об'єкта які не кидають винятків
    // Повертають defaultValue при помилці

    std::string getString(const std::string& key, const  std::string& defaultValue = "") const;
    double      getNumber(const std::string& key, double defaultValue = 0.0)   const;
    float       getFloat (const std::string& key, float  defaultValue = 0.f)   const;
    int         getInt   (const std::string& key, int    defaultValue = 0)     const;
    bool        getBool  (const std::string& key, bool   defaultValue = false) const;

    // Масив рядків за ключем. Порожній вектор, якщо поле відсутнє або не є масивом;
    // елементи, що не є рядками, пропускаються.
    std::vector<std::string> getStringArray(const std::string& key) const;

    // Геттери для значення самого по собі

    bool        asBool(bool defaultValue = false) const;
    double      asNumber(double defaultValue = 0.0) const;
    std::string asString(const std::string& defaultValue = "") const;

    // Пряма ітерація по масиву/об'єкту

    // Кидає std::runtime_error, якщо значення не є об'єктом.
    const std::map<std::string, JsonValue>& objectItems() const;

private:
    Type type_;
    bool boolValue_;
    double numberValue_;
    std::string stringValue_;
    std::vector<JsonValue> arrayValue_;
    std::map<std::string, JsonValue> objectValue_;

    // Внутрішній рекурсивний парсер, реалізований в .cpp.
    static JsonValue parseValue  (const std::string& s, size_t& i);
    static void skipWhitespace   (const std::string& s, size_t& i);
    static JsonValue parseObject (const std::string& s, size_t& i);
    static JsonValue parseArray  (const std::string& s, size_t& i);
    static JsonValue parseString (const std::string& s, size_t& i);
    static JsonValue parseNumber (const std::string& s, size_t& i);
    static JsonValue parseLiteral(const std::string& s, size_t& i);
};
