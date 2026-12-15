#ifndef INDEXER_H
#define INDEXER_H

#include "Document.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

class Tokenizer;
class Stemmer;

struct Posting {
    std::size_t documentIndex;
    int frequency;
};

using InvertedIndex =
    std::unordered_map<std::string, std::vector<Posting>>;

class Indexer {
public:
    InvertedIndex buildIndex(
        const std::vector<Document>& documents,
        const Tokenizer& tokenizer,
        const Stemmer& stemmer
    ) const;
};

#endif