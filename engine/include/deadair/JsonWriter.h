#pragma once

// JsonWriter builds a JSON text step by step and escapes strings correctly.
//
// The engine only ever WRITES JSON (for the view snapshot sent to JavaScript
// and for CLI output); it never parses JSON, so no JSON library is needed.
//
// Example:
//     JsonWriter json;
//     json.beginObject();
//     json.key("phase").value("not_started");
//     json.key("choices").beginArray().endArray();
//     json.endObject();
//     std::string text = json.str(); // {"phase":"not_started","choices":[]}
//
// Misuse (for example a value without a key inside an object, or closing an
// array with endObject) does not throw: it marks the writer as failed, and
// isValid() returns false. Callers should check isValid() / isComplete().

#include <string>
#include <vector>

namespace deadair {

class JsonWriter {
public:
    JsonWriter& beginObject();
    JsonWriter& endObject();
    JsonWriter& beginArray();
    JsonWriter& endArray();

    // Writes an object key. Must be followed by exactly one value.
    JsonWriter& key(const std::string& name);

    JsonWriter& value(const std::string& text);
    JsonWriter& value(const char* text); // prevents string literals becoming bool
    JsonWriter& value(bool flag);
    JsonWriter& value(int number);
    JsonWriter& value(long long number);
    JsonWriter& value(double number); // NaN and infinity are written as null
    JsonWriter& nullValue();

    // The JSON written so far.
    const std::string& str() const { return m_output; }

    // False if the writer was used incorrectly at any point.
    bool isValid() const { return !m_failed; }

    // True when exactly one complete top-level value has been written and all
    // objects/arrays are closed.
    bool isComplete() const;

    // Escapes a string for use inside JSON double quotes (quotes not included).
    static std::string escape(const std::string& text);

private:
    enum class Context { Object, Array };

    // Checks that a value is allowed here and writes a separating comma.
    bool prepareForValue();
    void writeRaw(const std::string& text);

    std::string m_output;
    std::vector<Context> m_stack;
    bool m_expectingValueForKey = false; // a key was written, value pending
    bool m_needsComma = false;           // next item in container needs ","
    bool m_hasTopLevelValue = false;
    bool m_failed = false;
};

} // namespace deadair
