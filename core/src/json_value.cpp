#include "vz/json_value.hpp"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace vz {
namespace {

void appendUtf8(std::string &out, unsigned int cp) {
    if (cp <= 0x7FU) out.push_back(static_cast<char>(cp));
    else if (cp <= 0x7FFU) {
        out.push_back(static_cast<char>(0xC0U | (cp >> 6U)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
    } else if (cp <= 0xFFFFU) {
        out.push_back(static_cast<char>(0xE0U | (cp >> 12U)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
    } else {
        out.push_back(static_cast<char>(0xF0U | (cp >> 18U)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 12U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
    }
}

class Parser {
public:
    explicit Parser(const std::string &text) : text_(text) {}
    JsonValue parse() {
        skipWhitespace();
        JsonValue value = parseValue();
        skipWhitespace();
        if (position_ != text_.size()) fail("Unexpected characters after JSON value");
        return value;
    }
private:
    const std::string &text_;
    std::size_t position_ = 0;

    [[noreturn]] void fail(const std::string &message) const {
        throw std::runtime_error(message + " at byte " + std::to_string(position_));
    }
    void skipWhitespace() {
        while (position_ < text_.size()) {
            const char c = text_[position_];
            if (c == ' ' || c == '\n' || c == '\r' || c == '\t') ++position_;
            else break;
        }
    }
    bool consume(char c) {
        if (position_ < text_.size() && text_[position_] == c) { ++position_; return true; }
        return false;
    }
    void expect(char c) { if (!consume(c)) fail(std::string("Expected '") + c + "'"); }
    unsigned int parseHex4() {
        if (position_ + 4 > text_.size()) fail("Incomplete Unicode escape");
        unsigned int cp = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = text_[position_++];
            cp <<= 4U;
            if (c >= '0' && c <= '9') cp |= static_cast<unsigned int>(c - '0');
            else if (c >= 'a' && c <= 'f') cp |= static_cast<unsigned int>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') cp |= static_cast<unsigned int>(c - 'A' + 10);
            else fail("Invalid Unicode escape");
        }
        return cp;
    }
    std::string parseString() {
        expect('"');
        std::string out;
        while (position_ < text_.size()) {
            const unsigned char c = static_cast<unsigned char>(text_[position_++]);
            if (c == '"') return out;
            if (c < 0x20U) fail("Control character in JSON string");
            if (c != '\\') { out.push_back(static_cast<char>(c)); continue; }
            if (position_ >= text_.size()) fail("Incomplete escape sequence");
            const char e = text_[position_++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    unsigned int cp = parseHex4();
                    if (cp >= 0xD800U && cp <= 0xDBFFU) {
                        if (position_ + 2 > text_.size() || text_[position_] != '\\' || text_[position_ + 1] != 'u') fail("Missing low surrogate");
                        position_ += 2;
                        const unsigned int low = parseHex4();
                        if (low < 0xDC00U || low > 0xDFFFU) fail("Invalid low surrogate");
                        cp = 0x10000U + ((cp - 0xD800U) << 10U) + (low - 0xDC00U);
                    } else if (cp >= 0xDC00U && cp <= 0xDFFFU) fail("Unexpected low surrogate");
                    appendUtf8(out, cp);
                    break;
                }
                default: fail("Invalid JSON escape");
            }
        }
        fail("Unterminated JSON string");
    }
    JsonValue parseNumber() {
        const std::size_t start = position_;
        consume('-');
        if (consume('0')) {
            if (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9') fail("Leading zero in number");
        } else {
            if (position_ >= text_.size() || text_[position_] < '1' || text_[position_] > '9') fail("Invalid number");
            while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9') ++position_;
        }
        if (consume('.')) {
            if (position_ >= text_.size() || text_[position_] < '0' || text_[position_] > '9') fail("Invalid fraction");
            while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9') ++position_;
        }
        if (position_ < text_.size() && (text_[position_] == 'e' || text_[position_] == 'E')) {
            ++position_;
            if (position_ < text_.size() && (text_[position_] == '+' || text_[position_] == '-')) ++position_;
            if (position_ >= text_.size() || text_[position_] < '0' || text_[position_] > '9') fail("Invalid exponent");
            while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9') ++position_;
        }
        const std::string token = text_.substr(start, position_ - start);
        char *end = nullptr;
        const double value = std::strtod(token.c_str(), &end);
        if (end == nullptr || *end != '\0' || !std::isfinite(value)) fail("Number is not finite");
        return JsonValue(value);
    }
    JsonValue parseArray() {
        expect('['); skipWhitespace(); JsonValue::Array values;
        if (consume(']')) return JsonValue(std::move(values));
        for (;;) {
            skipWhitespace(); values.push_back(parseValue()); skipWhitespace();
            if (consume(']')) break;
            expect(','); skipWhitespace();
        }
        return JsonValue(std::move(values));
    }
    JsonValue parseObject() {
        expect('{'); skipWhitespace(); JsonValue::Object values;
        if (consume('}')) return JsonValue(std::move(values));
        for (;;) {
            skipWhitespace();
            if (position_ >= text_.size() || text_[position_] != '"') fail("Object key must be a string");
            std::string key = parseString(); skipWhitespace(); expect(':'); skipWhitespace();
            JsonValue value = parseValue();
            if (!values.emplace(std::move(key), std::move(value)).second) fail("Duplicate object key");
            skipWhitespace();
            if (consume('}')) break;
            expect(','); skipWhitespace();
        }
        return JsonValue(std::move(values));
    }
    JsonValue parseValue() {
        skipWhitespace();
        if (position_ >= text_.size()) fail("Unexpected end of JSON input");
        const char c = text_[position_];
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return JsonValue(parseString());
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();
        if (text_.compare(position_, 4, "true") == 0) { position_ += 4; return JsonValue(true); }
        if (text_.compare(position_, 5, "false") == 0) { position_ += 5; return JsonValue(false); }
        if (text_.compare(position_, 4, "null") == 0) { position_ += 4; return JsonValue(nullptr); }
        fail("Invalid JSON value");
    }
};

void appendEscaped(std::ostringstream &out, const std::string &value) {
    out << '"';
    for (unsigned char c : value) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20U) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<unsigned int>(c) << std::dec;
                else out << static_cast<char>(c);
        }
    }
    out << '"';
}

void dumpValue(std::ostringstream &out, const JsonValue &value, int indent, int depth) {
    const std::string pad = indent >= 0 ? std::string(static_cast<std::size_t>(depth * indent), ' ') : "";
    const std::string childPad = indent >= 0 ? std::string(static_cast<std::size_t>((depth + 1) * indent), ' ') : "";
    if (value.isNull()) out << "null";
    else if (value.isBool()) out << (value.asBool() ? "true" : "false");
    else if (value.isNumber()) out << std::setprecision(15) << value.asNumber();
    else if (value.isString()) appendEscaped(out, value.asString());
    else if (value.isArray()) {
        const auto &array = value.asArray(); out << '[';
        for (std::size_t i = 0; i < array.size(); ++i) {
            if (i) out << ',';
            if (indent >= 0) out << '\n' << childPad;
            dumpValue(out, array[i], indent, depth + 1);
        }
        if (!array.empty() && indent >= 0) out << '\n' << pad;
        out << ']';
    } else {
        const auto &object = value.asObject(); out << '{'; std::size_t i = 0;
        for (const auto &entry : object) {
            if (i++) out << ',';
            if (indent >= 0) out << '\n' << childPad;
            appendEscaped(out, entry.first); out << (indent >= 0 ? ": " : ":");
            dumpValue(out, entry.second, indent, depth + 1);
        }
        if (!object.empty() && indent >= 0) out << '\n' << pad;
        out << '}';
    }
}

} // namespace

JsonValue::JsonValue() : value_(nullptr) {}
JsonValue::JsonValue(std::nullptr_t) : value_(nullptr) {}
JsonValue::JsonValue(bool value) : value_(value) {}
JsonValue::JsonValue(double value) : value_(value) {}
JsonValue::JsonValue(std::string value) : value_(std::move(value)) {}
JsonValue::JsonValue(Array value) : value_(std::move(value)) {}
JsonValue::JsonValue(Object value) : value_(std::move(value)) {}
JsonValue JsonValue::parse(const std::string &input) { return Parser(input).parse(); }
std::string JsonValue::dump(int indent) const { std::ostringstream out; dumpValue(out, *this, indent, 0); return out.str(); }
bool JsonValue::isNull() const { return std::holds_alternative<std::nullptr_t>(value_); }
bool JsonValue::isBool() const { return std::holds_alternative<bool>(value_); }
bool JsonValue::isNumber() const { return std::holds_alternative<double>(value_); }
bool JsonValue::isString() const { return std::holds_alternative<std::string>(value_); }
bool JsonValue::isArray() const { return std::holds_alternative<Array>(value_); }
bool JsonValue::isObject() const { return std::holds_alternative<Object>(value_); }
bool JsonValue::asBool() const { return std::get<bool>(value_); }
double JsonValue::asNumber() const { return std::get<double>(value_); }
const std::string &JsonValue::asString() const { return std::get<std::string>(value_); }
const JsonValue::Array &JsonValue::asArray() const { return std::get<Array>(value_); }
const JsonValue::Object &JsonValue::asObject() const { return std::get<Object>(value_); }
const JsonValue *JsonValue::find(const std::string &key) const {
    if (!isObject()) return nullptr;
    const auto it = asObject().find(key);
    return it == asObject().end() ? nullptr : &it->second;
}
std::size_t utf8CodepointCount(const std::string &value) {
    std::size_t count = 0;
    for (unsigned char c : value) if ((c & 0xC0U) != 0x80U) ++count;
    return count;
}

} // namespace vz
