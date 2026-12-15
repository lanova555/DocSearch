
#pragma once

#include "Database.h"
#include "SearchResult.h"

#include <string>
#include <vector>

// Результат индексации документов.
struct IndexingReport {
    int documentCount = 0;
    int uniqueWordCount = 0;
};

class DocSearchService {
public:
    explicit DocSearchService(
        const std::string& databasePath = "database/docsearch.db",
        const std::string& documentsPath = "documents"
    );

    // Загружает документы, строит индекс и сохраняет его.
    IndexingReport indexDocuments() const;

    // Выполняет поиск по запросу.
    std::vector<SearchResult> search(
        const std::string& query
    ) const;

    // Возвращает все документы из базы.
    std::vector<StoredDocument> getAllDocuments() const;

    // Удаляет документ по ID.
    bool deleteDocument(int documentId) const;

    // Возвращает статистику базы.
    DatabaseStatistics getStatistics() const;

private:
    std::string databasePath;
    std::string documentsPath;
};
