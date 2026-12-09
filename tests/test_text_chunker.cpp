#include "TestHelpers.h"
#include "deadair/TextChunker.h"

#include <string>
#include <vector>

namespace {

using deadair::chunkText;
using deadair::isPunctuationOnly;
using deadair::test::TestContext;

void testEmptyAndWhitespace(TestContext& ctx) {
    CHECK_VEC_EQ(ctx, chunkText(""), (std::vector<std::string>{}));
    CHECK_VEC_EQ(ctx, chunkText("   \t\n\r   "), (std::vector<std::string>{}));
}

void testShorterThanFourWords(TestContext& ctx) {
    CHECK_VEC_EQ(ctx, chunkText("Hello."), (std::vector<std::string>{"Hello."}));
    CHECK_VEC_EQ(ctx, chunkText("Dead air."), (std::vector<std::string>{"Dead air."}));
    CHECK_VEC_EQ(ctx, chunkText("Who called us?"), (std::vector<std::string>{"Who called us?"}));
}

void testFourWordGroupsAndRemainder(TestContext& ctx) {
    // Exact multiple of four words -> two full chunks.
    CHECK_VEC_EQ(ctx, chunkText("One two three four five six seven eight."),
                 (std::vector<std::string>{"One two three four", "five six seven eight."}));

    // Leftover words (7 words -> 4 + 3).
    CHECK_VEC_EQ(ctx, chunkText("She wasn't the only one who disappeared."),
                 (std::vector<std::string>{"She wasn't the only", "one who disappeared."}));

    // Single leftover word (5 words -> 4 + 1).
    CHECK_VEC_EQ(ctx, chunkText("The broadcast resumed at midnight."),
                 (std::vector<std::string>{"The broadcast resumed at", "midnight."}));

    // Multiple chunks with remainder (10 words -> 4 + 4 + 2).
    CHECK_VEC_EQ(ctx,
                 chunkText("At 2:17 AM the abandoned radio station started broadcasting again."),
                 (std::vector<std::string>{"At 2:17 AM the", "abandoned radio station started",
                                           "broadcasting again."}));
}

void testPunctuationAndWhitespacePreservation(TestContext& ctx) {
    // Attached punctuation stays with its word; extra whitespace collapses.
    CHECK_VEC_EQ(ctx, chunkText("  \"Detective,\"   she\tsaid,\n\"listen   carefully!\"  "),
                 (std::vector<std::string>{"\"Detective,\" she said, \"listen", "carefully!\""}));

    // Standalone ASCII dash and UTF-8 em dash do not count as words and remain
    // attached to the preceding chunk rather than starting a new one.
    CHECK(ctx, isPunctuationOnly("..."));
    CHECK(ctx, isPunctuationOnly("--"));
    CHECK(ctx, isPunctuationOnly("\xE2\x80\x94"));
    CHECK(ctx, !isPunctuationOnly("2:17"));
    CHECK(ctx, !isPunctuationOnly("wasn't"));

    CHECK_VEC_EQ(ctx, chunkText("One two three four \xE2\x80\x94 five six"),
                 (std::vector<std::string>{"One two three four \xE2\x80\x94", "five six"}));

    // Leading standalone ellipsis stays with the first chunk and does not eat
    // a word slot.
    CHECK_VEC_EQ(ctx, chunkText("... I heard something downstairs."),
                 (std::vector<std::string>{"... I heard something downstairs."}));

    // Punctuation-only dialogue is preserved instead of being dropped.
    CHECK_VEC_EQ(ctx, chunkText("..."), (std::vector<std::string>{"..."}));
}

void testCustomChunkSize(TestContext& ctx) {
    CHECK_VEC_EQ(ctx, chunkText("a b c d e", 2), (std::vector<std::string>{"a b", "c d", "e"}));
    // Zero is clamped to 1 so callers can never trigger an infinite loop.
    CHECK_VEC_EQ(ctx, chunkText("alpha beta", 0), (std::vector<std::string>{"alpha", "beta"}));
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testEmptyAndWhitespace);
    RUN_TEST(ctx, testShorterThanFourWords);
    RUN_TEST(ctx, testFourWordGroupsAndRemainder);
    RUN_TEST(ctx, testPunctuationAndWhitespacePreservation);
    RUN_TEST(ctx, testCustomChunkSize);
    return ctx.exitCode();
}
