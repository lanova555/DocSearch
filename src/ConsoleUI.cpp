#include "Stemmer.h"
#include "Database.h"
#include "ConsoleUI.h"
#include "DocumentLoader.h"
#include "Tokenizer.h"
#include "Indexer.h"
#include "SearchEngine.h"
#include <cctype>
#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <vector>

// Выводит главное меню программы.
void ConsoleUI::showMenu() {
    std::cout << "\n -----DocSearch-----\n";
    std::cout << "1. Index documents\n";
    std::cout << "2. Search documents\n";
    std::cout << "3. Show all documents\n";
    std::cout << "4. Delete document\n";
    std::cout << "5. Show index statistics\n";
    std::cout << "0. Exit\n";
}


// Загружает документы, строит обратный индекс и сохраняет его в базу данных.

void ConsoleUI::indexDocuments() {
    try {
        Stemmer stemmer;
        DocumentLoader loader;
        Tokenizer tokenizer;
        Indexer indexer;

        std::vector<Document> documents =
            loader.loadFromDirectory("documents");

        // Проверяем, есть ли документы для индексации.
        if (documents.empty()) {
            std::cout << "\nNo documents found in the documents folder.\n";
            std::cout << "The existing database was not changed.\n";
            return;
        }

        std::cout << "\nLoaded documents: "
                  << documents.size() << "\n";

        InvertedIndex index =
            indexer.buildIndex(documents, tokenizer, stemmer);

        std::filesystem::create_directories("database");

        Database database("database/docsearch.db");
        database.saveIndex(documents, index);

        std::cout << "Documents and index saved successfully!\n";
        std::cout << "\nDatabase initialized successfully.\n";

        std::cout << "\nUnique words: "
                  << index.size() << "\n";

        std::vector<std::string> words;

        for (const auto& [word, postings] : index) {
            words.push_back(word);
        }

        std::sort(words.begin(), words.end());

        std::cout << "\n----- Inverted Index -----\n";

        for (const auto& word : words) {
            std::cout << "\n" << word << ":\n";

            for (const auto& posting : index.at(word)) {
                std::cout << "  "
                          << documents[posting.documentIndex]
                                 .path.filename().u8string()
                          << " - "
                          << posting.frequency
                          << "\n";
            }
        }
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}



// Ищет документы по запросу пользователя.

void ConsoleUI::searchDocuments() {
    try {
        Tokenizer tokenizer;
        Stemmer stemmer;
        SearchEngine searchEngine;

        Database database("database/docsearch.db");

        std::string query;

        std::cout << "\nEnter your search query: ";
        std::getline(std::cin, query);

        // Проверяем, состоит ли запрос только из пробелов.
        bool isEmpty = true;

        for (unsigned char character : query) {
            if (!std::isspace(character)) {
                isEmpty = false;
                break;
            }
        }

        if (isEmpty) {
            std::cout << "\nSearch query cannot be empty.\n";
            return;
        }

        // Выполняем поиск только после проверки запроса.
        std::vector<SearchResult> results =
            searchEngine.search(query, database, tokenizer, stemmer);

        if (results.empty()) {
            std::cout << "\nNo documents found.\n";
            return;
        }

        std::cout << "\n----- Search Results -----\n";

        for (const auto& result : results) {
            std::cout << "\nDocument: "
                      << result.filename << "\n";

            std::cout << "Matched words: ";

            for (const auto& word : result.matched_words) {
                std::cout << word << " ";
            }

            std::cout << "\nScore: "
                      << std::fixed << std::setprecision(3)
                      << result.score;

            std::cout << "\nRelevance: "
                      << std::fixed << std::setprecision(2)
                      << result.relevance << "%\n";

            std::cout << "Content:\n"
                      << result.content << "\n";

            std::cout << "-------------------------\n";
        }
    }
    catch (const std::exception& error) {
        std::cout << "Search error: " << error.what() << "\n";
    }
}



// Выводит все документы, сохранённые в базе данных.
void ConsoleUI::showAllDocuments() {
    Stemmer stemmer;
    try {
        Database database("database/docsearch.db");

        std::vector<StoredDocument> documents =
            database.getAllDocuments();

        if (documents.empty()) {
            std::cout << "\nNo documents in database.\n";
            return;
        }

        std::cout << "\n----- All Documents -----\n";

        for (const auto& document : documents) {
            std::cout << "\nID: " << document.id << "\n";
            std::cout << "Filename: "
                      << document.filename << "\n";

            std::cout << "Content:\n"
                      << document.content << "\n";

            std::cout << "-------------------------\n";
        }

        std::cout << "\nTotal documents: "
                  << documents.size() << "\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}


// Удаляет документ из базы данных по его ID.
void ConsoleUI::deleteDocument() {

    try {
        Database database("database/docsearch.db");

        // Сначала показываем документы, чтобы пользователь видел их ID.
        std::vector<StoredDocument> documents =
            database.getAllDocuments();

        if (documents.empty()) {
            std::cout << "\nNo documents to delete.\n";
            return;
        }

        std::cout << "\n----- Documents -----\n";

        for (const auto& document : documents) {
            std::cout << "ID: " << document.id
                      << " | "
                      << document.filename << "\n";
        }

        std::cout << "\nEnter document ID to delete: ";

        int documentId;

        if (!(std::cin >> documentId)) {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );

            std::cout << "Invalid ID.\n";
            return;
        }

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        // Удаляем выбранный документ.
        bool deleted = database.deleteDocument(documentId);

        if (deleted) {
            std::cout << "\nDocument deleted successfully!\n";
            std::cout << "Related index records were deleted too.\n";
        }
        else {
            std::cout << "\nDocument with this ID was not found.\n";
        }
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}


// Выводит статистику поисковой базы.
void ConsoleUI::showStatistics() {
    
    try {
        Database database("database/docsearch.db");

        DatabaseStatistics statistics =
            database.getStatistics();

        std::cout << "\n----- Database Statistics -----\n";

        std::cout << "Total documents: "
                  << statistics.documentCount << "\n";

        std::cout << "Unique words: "
                  << statistics.uniqueWordCount << "\n";

        std::cout << "Index records: "
                  << statistics.postingCount << "\n";

        std::cout << "-------------------------------\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}


// Основной цикл работы консольного интерфейса.
void ConsoleUI::run() {
    
    int choice = -1;

    do {
        showMenu();

        std::cout << "Your choice is: ";

        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                break;
            }

            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );

            std::cout << "Invalid input.\n";
            continue;
        }

        // Удаляем символ перехода на новую строку после ввода числа.
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        switch (choice) {
            case 1:
                indexDocuments();
                break;

            case 2:
                searchDocuments();
                break;

            case 3:
                showAllDocuments();
                break;

            case 4:
                deleteDocument();
                break;

            case 5:
                showStatistics();
                break;

            case 0:
                std::cout << "Goodbye.\n";
                break;

            default:
                std::cout << "Invalid choice.\n";
        }

    } while (choice != 0);
}
