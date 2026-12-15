
#include "SearchEngine.h"

#include "Database.h"
#include "Stemmer.h"
#include "Tokenizer.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

std::vector<SearchResult> SearchEngine::search(
    const std::string& query,
    const Database& database,
    const Tokenizer& tokenizer,
    const Stemmer& stemmer
) const {

    // Разбиваем запрос на отдельные слова.
    std::vector<std::string> words = tokenizer.tokenize(query);

    if (words.empty()) {
        return {};
    }

    // Ключ — нормализованное слово.
    // Значение — исходная форма слова из запроса.
    std::unordered_map<std::string, std::string> uniqueWords;

    for (const auto& word : words) {
        std::string normalizedWord = stemmer.stem(word);

        // Не добавляем повторяющиеся основы.
        uniqueWords.try_emplace(normalizedWord, word);
    }

    // Храним результаты по ID документа.
    std::unordered_map<int, SearchResult> results;

    // Ищем каждую уникальную основу.
    for (const auto& [normalizedWord, originalWord] : uniqueWords) {

        std::vector<SearchMatch> matches =
            database.findMatches(normalizedWord);

        for (const auto& match : matches) {

            int frequency = match.frequency;
            int documentFrequency = match.document_frequency;
            int totalDocuments = match.total_documents;

            if (frequency <= 0 ||
                documentFrequency <= 0 ||
                totalDocuments <= 0) {
                continue;
            }

            // TF — частота слова в документе.
            double tf = 1.0 + std::log(frequency);

            // IDF — значимость слова во всей коллекции.
            double idf =
                std::log(
                    static_cast<double>(totalDocuments + 1) /
                    (documentFrequency + 1)
                ) + 1.0;

            double wordScore = tf * idf;

            auto [it, inserted] = results.try_emplace(
                match.document_id
            );

            SearchResult& result = it->second;

            if (inserted) {
                result.document_id = match.document_id;
                result.filename = match.filename;
                result.content = match.content;
            }

            result.score += wordScore;

            // В выдаче показываем исходное слово запроса,
            // а не внутреннюю основу стеммера.
            result.matched_words.push_back(originalWord);
        }
    }

    // Переносим результаты в вектор.
    std::vector<SearchResult> sortedResults;

    for (auto& [documentId, result] : results) {
        sortedResults.push_back(result);
    }

    // Сортируем по убыванию оценки.
    std::sort(
        sortedResults.begin(),
        sortedResults.end(),
        [](const SearchResult& first, const SearchResult& second) {
            if (first.score != second.score) {
                return first.score > second.score;
            }

            return first.filename < second.filename;
        }
    );

    // Рассчитываем относительную релевантность.
    if (!sortedResults.empty()) {
        double maxScore = sortedResults.front().score;

        if (maxScore > 0.0) {
            for (auto& result : sortedResults) {
                result.relevance =
                    result.score / maxScore * 100.0;
            }
        }
    }

    return sortedResults;
}
