
#ifndef SEARCH_ENGINE_H
#define SEARCH_ENGINE_H

#include "SearchResult.h"

#include <string>
#include <vector>

class Database;
class Tokenizer;
class Stemmer;

class SearchEngine {
public:
    std::vector<SearchResult> search(
        const std::string& query,
        const Database& database,
        const Tokenizer& tokenizer,
        const Stemmer& stemmer
    ) const;
};

#endif
