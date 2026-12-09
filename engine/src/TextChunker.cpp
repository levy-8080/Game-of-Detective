#include "deadair/TextChunker.h"

namespace deadair {

namespace {

bool isWhitespace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

bool isAsciiLetterOrDigit(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// Common non-ASCII punctuation used in dialogue, encoded as UTF-8.
const char* const kUnicodePunctuation[] = {
    "\xE2\x80\x94", // — em dash
    "\xE2\x80\x93", // – en dash
    "\xE2\x80\xA6", // … ellipsis
    "\xE2\x80\x9C", // “ left double quote
    "\xE2\x80\x9D", // ” right double quote
    "\xE2\x80\x98", // ‘ left single quote
    "\xE2\x80\x99", // ’ right single quote
    "\xC2\xAB",     // « left guillemet
    "\xC2\xBB",     // » right guillemet
};

// Splits text into whitespace-separated tokens, keeping their order.
std::vector<std::string> splitIntoTokens(const std::string& text) {
    std::vector<std::string> tokens;
    std::string current;
    for (char c : text) {
        if (isWhitespace(c)) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

} // namespace

bool isPunctuationOnly(const std::string& token) {
    if (token.empty()) {
        return false;
    }
    std::size_t i = 0;
    while (i < token.size()) {
        const auto byte = static_cast<unsigned char>(token[i]);
        if (byte < 0x80) {
            // Plain ASCII: any letter or digit makes this a real word.
            if (isAsciiLetterOrDigit(token[i])) {
                return false;
            }
            ++i;
            continue;
        }
        // Non-ASCII: accept only known punctuation sequences. Anything else
        // (for example an accented letter) counts as part of a word.
        bool matched = false;
        for (const char* symbol : kUnicodePunctuation) {
            const std::string sequence(symbol);
            if (token.compare(i, sequence.size(), sequence) == 0) {
                i += sequence.size();
                matched = true;
                break;
            }
        }
        if (!matched) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> chunkText(const std::string& text, std::size_t wordsPerChunk) {
    if (wordsPerChunk < 1) {
        wordsPerChunk = 1;
    }

    std::vector<std::string> chunks;
    std::string currentChunk;
    std::size_t wordsInChunk = 0;

    for (const std::string& token : splitIntoTokens(text)) {
        const bool isWord = !isPunctuationOnly(token);

        // Start a new chunk only when the next REAL word arrives, so trailing
        // punctuation tokens stay with the words they follow.
        if (isWord && wordsInChunk == wordsPerChunk) {
            chunks.push_back(currentChunk);
            currentChunk.clear();
            wordsInChunk = 0;
        }

        if (!currentChunk.empty()) {
            currentChunk += ' ';
        }
        currentChunk += token;
        if (isWord) {
            ++wordsInChunk;
        }
    }

    if (!currentChunk.empty()) {
        chunks.push_back(currentChunk);
    }
    return chunks;
}

} // namespace deadair
