#include "deadair/JsonWriter.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace deadair {

std::string JsonWriter::escape(const std::string& text) {
    static const char kHexDigits[] = "0123456789abcdef";

    std::string result;
    result.reserve(text.size() + 8);
    for (char c : text) {
        switch (c) {
        case '"':
            result += "\\\"";
            break;
        case '\\':
            result += "\\\\";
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
        default: {
            const auto byte = static_cast<unsigned char>(c);
            if (byte < 0x20) {
                // Any other control character must use the \u00XX form.
                result += "\\u00";
                result += kHexDigits[(byte >> 4) & 0x0F];
                result += kHexDigits[byte & 0x0F];
            } else {
                // Printable ASCII and UTF-8 bytes (accents, em dashes...) are
                // valid inside JSON strings and are copied unchanged.
                result += c;
            }
        }
        }
    }
    return result;
}

bool JsonWriter::prepareForValue() {
    if (m_failed) {
        return false;
    }
    if (m_stack.empty()) {
        // JSON text holds exactly one top-level value.
        if (m_hasTopLevelValue) {
            m_failed = true;
            return false;
        }
        m_hasTopLevelValue = true;
        return true;
    }
    if (m_stack.back() == Context::Object) {
        // Inside an object every value must follow a key.
        if (!m_expectingValueForKey) {
            m_failed = true;
            return false;
        }
        m_expectingValueForKey = false;
        return true;
    }
    // Inside an array: separate items with commas.
    if (m_needsComma) {
        writeRaw(",");
    }
    return true;
}

void JsonWriter::writeRaw(const std::string& text) {
    m_output += text;
}

JsonWriter& JsonWriter::beginObject() {
    if (prepareForValue()) {
        writeRaw("{");
        m_stack.push_back(Context::Object);
        m_needsComma = false;
    }
    return *this;
}

JsonWriter& JsonWriter::endObject() {
    if (m_failed) {
        return *this;
    }
    if (m_stack.empty() || m_stack.back() != Context::Object || m_expectingValueForKey) {
        m_failed = true;
        return *this;
    }
    writeRaw("}");
    m_stack.pop_back();
    m_needsComma = true;
    return *this;
}

JsonWriter& JsonWriter::beginArray() {
    if (prepareForValue()) {
        writeRaw("[");
        m_stack.push_back(Context::Array);
        m_needsComma = false;
    }
    return *this;
}

JsonWriter& JsonWriter::endArray() {
    if (m_failed) {
        return *this;
    }
    if (m_stack.empty() || m_stack.back() != Context::Array) {
        m_failed = true;
        return *this;
    }
    writeRaw("]");
    m_stack.pop_back();
    m_needsComma = true;
    return *this;
}

JsonWriter& JsonWriter::key(const std::string& name) {
    if (m_failed) {
        return *this;
    }
    if (m_stack.empty() || m_stack.back() != Context::Object || m_expectingValueForKey) {
        m_failed = true;
        return *this;
    }
    if (m_needsComma) {
        writeRaw(",");
    }
    writeRaw("\"" + escape(name) + "\":");
    m_expectingValueForKey = true;
    return *this;
}

JsonWriter& JsonWriter::value(const std::string& text) {
    if (prepareForValue()) {
        writeRaw("\"" + escape(text) + "\"");
        m_needsComma = true;
    }
    return *this;
}

JsonWriter& JsonWriter::value(const char* text) {
    if (text == nullptr) {
        return nullValue();
    }
    return value(std::string(text));
}

JsonWriter& JsonWriter::value(bool flag) {
    if (prepareForValue()) {
        writeRaw(flag ? "true" : "false");
        m_needsComma = true;
    }
    return *this;
}

JsonWriter& JsonWriter::value(int number) {
    return value(static_cast<long long>(number));
}

JsonWriter& JsonWriter::value(long long number) {
    if (prepareForValue()) {
        writeRaw(std::to_string(number));
        m_needsComma = true;
    }
    return *this;
}

JsonWriter& JsonWriter::value(double number) {
    // JSON has no representation for NaN or infinity.
    if (!std::isfinite(number)) {
        return nullValue();
    }
    if (prepareForValue()) {
        // The classic "C" locale guarantees a '.' decimal separator regardless
        // of the user's system language.
        std::ostringstream stream;
        stream.imbue(std::locale::classic());
        stream << std::setprecision(15) << number;
        writeRaw(stream.str());
        m_needsComma = true;
    }
    return *this;
}

JsonWriter& JsonWriter::nullValue() {
    if (prepareForValue()) {
        writeRaw("null");
        m_needsComma = true;
    }
    return *this;
}

bool JsonWriter::isComplete() const {
    return !m_failed && m_stack.empty() && m_hasTopLevelValue;
}

} // namespace deadair
