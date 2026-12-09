#include "TestHelpers.h"
#include "deadair/JsonWriter.h"

#include <limits>
#include <string>

namespace {

using deadair::JsonWriter;
using deadair::test::TestContext;

void testStringEscaping(TestContext& ctx) {
    CHECK_EQ(ctx, JsonWriter::escape(""), std::string(""));
    CHECK_EQ(ctx, JsonWriter::escape("plain text 123"), std::string("plain text 123"));
    CHECK_EQ(ctx, JsonWriter::escape("He said \"hello\""), std::string("He said \\\"hello\\\""));
    CHECK_EQ(ctx, JsonWriter::escape("C:\\audio\\tape"), std::string("C:\\\\audio\\\\tape"));
    CHECK_EQ(ctx, JsonWriter::escape("line1\nline2\r\n\tindented"),
             std::string("line1\\nline2\\r\\n\\tindented"));
    CHECK_EQ(ctx, JsonWriter::escape(std::string("a\bb\fc")), std::string("a\\bb\\fc"));

    // Control characters below 0x20 that do not have short escapes use \u00XX.
    std::string controls;
    controls.push_back('\0');
    controls.push_back('\x01');
    controls.push_back('\x07');
    controls.push_back('\x1f');
    CHECK_EQ(ctx, JsonWriter::escape(controls), std::string("\\u0000\\u0001\\u0007\\u001f"));

    // UTF-8 punctuation (em dash) should pass through unchanged.
    const std::string utf8 = "2:17 AM \xE2\x80\x94 dead air";
    CHECK_EQ(ctx, JsonWriter::escape(utf8), utf8);
}

void testBasicObjectAndValues(TestContext& ctx) {
    JsonWriter json;
    json.beginObject();
    json.key("title").value("DEAD AIR");
    json.key("quote").value("Line 1\n\"Quote\"");
    json.key("version").value(1);
    json.key("bigNumber").value(9000000000LL);
    json.key("pitch").value(1.25);
    json.key("active").value(true);
    json.key("muted").value(false);
    json.key("empty").nullValue();
    json.key("nullCStr").value(static_cast<const char*>(nullptr));
    json.endObject();

    CHECK(ctx, json.isValid());
    CHECK(ctx, json.isComplete());
    CHECK_EQ(ctx, json.str(),
             std::string("{\"title\":\"DEAD AIR\",\"quote\":\"Line 1\\n\\\"Quote\\\"\","
                         "\"version\":1,\"bigNumber\":9000000000,\"pitch\":1.25,"
                         "\"active\":true,\"muted\":false,\"empty\":null,\"nullCStr\":null}"));
}

void testNestedContainersAndSpecialNumbers(TestContext& ctx) {
    JsonWriter json;
    json.beginObject();
    json.key("emptyObj").beginObject().endObject();
    json.key("emptyArr").beginArray().endArray();
    json.key("items").beginArray();
    json.value("one").value(2).value(false).nullValue();
    json.beginObject().key("key\"with\\slash").value(-42).endObject();
    json.endArray();
    json.key("nanVal").value(std::numeric_limits<double>::quiet_NaN());
    json.key("infVal").value(std::numeric_limits<double>::infinity());
    json.endObject();

    CHECK(ctx, json.isValid());
    CHECK(ctx, json.isComplete());
    CHECK_EQ(ctx, json.str(),
             std::string("{\"emptyObj\":{},\"emptyArr\":[],"
                         "\"items\":[\"one\",2,false,null,{\"key\\\"with\\\\slash\":-42}],"
                         "\"nanVal\":null,\"infVal\":null}"));
}

void testMisuseDetection(TestContext& ctx) {
    // Nothing written yet: valid so far, but not complete.
    {
        JsonWriter json;
        CHECK(ctx, json.isValid());
        CHECK(ctx, !json.isComplete());
    }

    // Unclosed object is not complete.
    {
        JsonWriter json;
        json.beginObject().key("a").value(1);
        CHECK(ctx, json.isValid());
        CHECK(ctx, !json.isComplete());
    }

    // Writing a value inside an object without a key must fail.
    {
        JsonWriter json;
        json.beginObject().value("missing_key");
        CHECK(ctx, !json.isValid());
        CHECK(ctx, !json.isComplete());
    }

    // Closing an object while a key is still waiting for its value must fail.
    {
        JsonWriter json;
        json.beginObject().key("dangling").endObject();
        CHECK(ctx, !json.isValid());
        CHECK(ctx, !json.isComplete());
    }

    // Mismatched container close (object closed with endArray) must fail.
    {
        JsonWriter json;
        json.beginObject().endArray();
        CHECK(ctx, !json.isValid());
        CHECK(ctx, !json.isComplete());
    }

    // Two top-level values must fail.
    {
        JsonWriter json;
        json.value(1).value(2);
        CHECK(ctx, !json.isValid());
        CHECK(ctx, !json.isComplete());
    }
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testStringEscaping);
    RUN_TEST(ctx, testBasicObjectAndValues);
    RUN_TEST(ctx, testNestedContainersAndSpecialNumbers);
    RUN_TEST(ctx, testMisuseDetection);
    return ctx.exitCode();
}
