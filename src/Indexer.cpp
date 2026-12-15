#include "Stemmer.h"
#include "Indexer.h"
#include "Tokenizer.h"
#include <unordered_map>

// Строит обратный индекс для переданного набора документов.
InvertedIndex Indexer::buildIndex(
    const std::vector<Document>& documents,
    const Tokenizer& tokenizer,
    const Stemmer& stemmer
) const {

    InvertedIndex index;

    // Последовательно обрабатываем каждый документ.
    for (std::size_t i = 0; i < documents.size(); ++i) {

        // Разбиваем текст документа на отдельные слова.
        std::vector<std::string> tokens =
            tokenizer.tokenize(documents[i].content);

        // Считаем частоту нормализованных слов.
        std::unordered_map<std::string, int> frequencies;

        for (const auto& token : tokens) {

            // Приводим слово к общей основе.
            std::string normalizedWord = stemmer.stem(token);

            // Увеличиваем частоту этой основы.
            ++frequencies[normalizedWord];
        }

        // Добавляем частоты в обратный индекс.
        for (const auto& [word, frequency] : frequencies) {
            index[word].push_back({i, frequency});
        }
    }

    return index;
}
