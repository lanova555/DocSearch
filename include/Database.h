
#ifndef DATABASE_H
#define DATABASE_H

#include "Indexer.h"
#include "SearchResult.h"

#include <sqlite3.h>
#include <string>
#include <vector>

// Информация о документе, сохранённом в базе данных.
struct StoredDocument {
    int id;
    std::string filename;
    std::string content;
};

// Статистика поисковой базы.
struct DatabaseStatistics {
    int documentCount = 0;
    int uniqueWordCount = 0;
    int postingCount = 0;
};

class Database {
public:
    explicit Database(const std::string& filename);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void saveIndex(
        const std::vector<Document>& documents,
        const InvertedIndex& index
    );

    std::vector<SearchMatch> findMatches(
        const std::string& word
    ) const;

    // Получает все документы из базы данных.
    std::vector<StoredDocument> getAllDocuments() const;

    // Удаляет документ по его ID.
    // Возвращает true, если документ был найден и удалён.
    bool deleteDocument(int documentId);

    // Получает статистику поисковой базы.
    DatabaseStatistics getStatistics() const;

private:
    sqlite3* db = nullptr;

    void initialize();
    void execute(const std::string& sql);
};

#endif
