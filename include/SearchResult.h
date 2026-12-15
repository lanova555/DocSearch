#ifndef SEARCH_RESULT_H
#define SEARCH_RESULT_H

#include <string>
#include <vector>

// Информация о совпадении, полученная из базы данных.
struct SearchMatch {
    int document_id;
    std::string filename;
    std::string content;
    int frequency;
    int document_frequency;
    int total_documents;
};

// Итоговый результат поиска.
struct SearchResult {
    int document_id;
    std::string filename;
    std::string content;
    double score = 0.0;
    double relevance = 0.0;
    std::vector<std::string> matched_words;
};

#endif