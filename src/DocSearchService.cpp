
#include "DocSearchService.h"

#include "DocumentLoader.h"
#include "Tokenizer.h"
#include "Stemmer.h"
#include "Indexer.h"
#include "SearchEngine.h"

#include <filesystem>
#include <stdexcept>

DocSearchService::DocSearchService(
    const std::string& databasePath,
    const std::string& documentsPath
)
    : databasePath(databasePath),
      documentsPath(documentsPath) {
}

// Загружает документы, строит обратный индекс
// и сохраняет его в базу данных.
IndexingReport DocSearchService::indexDocuments() const {
    Stemmer stemmer;
    DocumentLoader loader;
    Tokenizer tokenizer;
    Indexer indexer;

    std::vector<Document> documents =
        loader.loadFromDirectory(documentsPath);

    if (documents.empty()) {
        throw std::runtime_error(
            "No documents found in the documents folder."
        );
    }

    InvertedIndex index =
        indexer.buildIndex(documents, tokenizer, stemmer);

    std::filesystem::path databaseDirectory =
        std::filesystem::path(databasePath).parent_path();

    if (!databaseDirectory.empty()) {
        std::filesystem::create_directories(databaseDirectory);
    }

    Database database(databasePath);
    database.saveIndex(documents, index);

    IndexingReport report;
    report.documentCount = static_cast<int>(documents.size());
    report.uniqueWordCount = static_cast<int>(index.size());

    return report;
}

// Выполняет полнотекстовый поиск.
std::vector<SearchResult> DocSearchService::search(
    const std::string& query
) const {
    if (query.empty()) {
        throw std::invalid_argument(
            "Search query cannot be empty."
        );
    }

    Tokenizer tokenizer;
    Stemmer stemmer;
    SearchEngine searchEngine;

    Database database(databasePath);

    return searchEngine.search(
        query,
        database,
        tokenizer,
        stemmer
    );
}

// Получает все документы из базы данных.
std::vector<StoredDocument> DocSearchService::getAllDocuments() const {
    Database database(databasePath);

    return database.getAllDocuments();
}

// Удаляет документ по его ID.
bool DocSearchService::deleteDocument(int documentId) const {
    Database database(databasePath);

    return database.deleteDocument(documentId);
}

// Получает статистику поисковой базы.
DatabaseStatistics DocSearchService::getStatistics() const {
    Database database(databasePath);

    return database.getStatistics();
}
