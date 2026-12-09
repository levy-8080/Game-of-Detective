#pragma once

// Splits dialogue into small groups of words for the progressive text reveal.
//
// The frontend shows one chunk at a time and plays a short blip for each one;
// the timing belongs to the browser, but the splitting rule lives here so it is
// identical everywhere and can be unit-tested.
//
// Rules:
//   * Words are separated by whitespace (space, tab, newline...). Runs of
//     whitespace collapse to a single space inside a chunk.
//   * Punctuation attached to a word stays with that word ("Detective," "2:17").
//   * Tokens made only of punctuation (e.g. "—" or "...") do not count as words
//     and stay in the chunk of the word before them (or the first chunk).
//   * Word order is preserved and no words are lost; leftover words form the
//     final, shorter chunk.
//   * Empty or whitespace-only text produces no chunks.

#include <cstddef>
#include <string>
#include <vector>

namespace deadair {

constexpr std::size_t kDefaultWordsPerChunk = 4;

// wordsPerChunk values below 1 are treated as 1.
std::vector<std::string> chunkText(const std::string& text,
                                   std::size_t wordsPerChunk = kDefaultWordsPerChunk);

// True if the token contains no letters or digits, only punctuation such as
// "...", "—" or "?!". Exposed for testing.
bool isPunctuationOnly(const std::string& token);

} // namespace deadair
