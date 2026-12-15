
#include "Database.h"

#include <stdexcept>

// Конструктор класса Database.
// Открывает базу данных SQLite и подготавливает её к работе.
Database::Database(const std::string& filename) {
    // Открываем базу данных по указанному имени файла.
    int result = sqlite3_open(filename.c_str(), &db);

    // Проверяем, удалось ли открыть базу данных.
    if (result != SQLITE_OK) {
        std::string error = sqlite3_errmsg(db);

        // Если соединение было частично создано, закрываем его.
        if (db != nullptr) {
            sqlite3_close(db);
            db = nullptr;
        }

        // Сообщаем об ошибке открытия базы данных.
        throw std::runtime_error(
            "Cannot open database: " + error
        );
    }

    try {
        // Включаем проверку внешних ключей SQLite.
        execute("PRAGMA foreign_keys = ON;");

        // Создаём необходимые таблицы, если их ещё нет.
        initialize();
    }
    catch (...) {
        // При ошибке закрываем соединение и передаём исключение дальше.
        sqlite3_close(db);
        db = nullptr;
        throw;
    }
}

// Деструктор класса Database.
// Закрывает соединение с базой данных при уничтожении объекта.
Database::~Database() {
    if (db != nullptr) {
        sqlite3_close(db);
    }
}

// Выполняет SQL-команду, которая не требует получения набора строк.
void Database::execute(const std::string& sql) {
    char* errorMessage = nullptr;

    // Передаём SQL-запрос SQLite для выполнения.
    int result = sqlite3_exec(
        db,
        sql.c_str(),
        nullptr,
        nullptr,
        &errorMessage
    );

    // Проверяем результат выполнения запроса.
    if (result != SQLITE_OK) {
        // Получаем текст ошибки.
        std::string error = errorMessage
            ? errorMessage
            : sqlite3_errmsg(db);

        // Освобождаем память, выделенную SQLite для сообщения об ошибке.
        sqlite3_free(errorMessage);

        throw std::runtime_error(
            "SQL error: " + error
        );
    }
}

// Создаёт структуру базы данных: три таблицы и связи между ними.
void Database::initialize() {

    // Таблица documents хранит информацию об исходных документах.
    execute(
        "CREATE TABLE IF NOT EXISTS documents ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "path TEXT NOT NULL UNIQUE,"
        "filename TEXT NOT NULL,"
        "content TEXT NOT NULL"
        ");"
    );

    // Таблица terms хранит уникальные слова из всех документов.
    execute(
        "CREATE TABLE IF NOT EXISTS terms ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "word TEXT NOT NULL UNIQUE"
        ");"
    );

    // Таблица postings связывает слова с документами
    // и хранит частоту появления каждого слова в документе.
    execute(
        "CREATE TABLE IF NOT EXISTS postings ("
        "term_id INTEGER NOT NULL,"
        "document_id INTEGER NOT NULL,"
        "frequency INTEGER NOT NULL,"
        "PRIMARY KEY (term_id, document_id),"
        "FOREIGN KEY (term_id) REFERENCES terms(id) "
        "ON DELETE CASCADE,"
        "FOREIGN KEY (document_id) REFERENCES documents(id) "
        "ON DELETE CASCADE"
        ");"
    );
}

// Сохраняет документы и построенный обратный индекс в SQLite.
void Database::saveIndex(
    const std::vector<Document>& documents,
    const InvertedIndex& index
) {
    // Начинаем транзакцию.
    // Все изменения будут сохранены вместе или отменены вместе.
    execute("BEGIN TRANSACTION;");

    // Подготавливаем указатели для SQL-запросов.
    sqlite3_stmt* documentStatement = nullptr;
    sqlite3_stmt* termStatement = nullptr;
    sqlite3_stmt* findTermStatement = nullptr;
    sqlite3_stmt* postingStatement = nullptr;

    try {
        // Удаляем старые данные перед сохранением новой индексации.
        // Благодаря внешним ключам связанные записи postings удаляются каскадно.
        execute("DELETE FROM documents;");
        execute("DELETE FROM terms;");

        // Подготавливаем запрос для добавления документов в таблицу.
        int result = sqlite3_prepare_v2(
            db,
            "INSERT INTO documents (path, filename, content) "
            "VALUES (?, ?, ?);",
            -1,
            &documentStatement,
            nullptr
        );

        if (result != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        // Сохраняем идентификаторы документов,
        // чтобы впоследствии связывать их со словами.
        std::vector<sqlite3_int64> documentIds;

        // Последовательно сохраняем все документы.
        for (const auto& document : documents) {

            // Получаем полный путь и имя файла.
            std::string path = document.path.u8string();
            std::string filename =
                document.path.filename().u8string();

            // Передаём значения в подготовленный SQL-запрос.
            sqlite3_bind_text(
                documentStatement, 1, path.c_str(),
                -1, SQLITE_TRANSIENT
            );

            sqlite3_bind_text(
                documentStatement, 2, filename.c_str(),
                -1, SQLITE_TRANSIENT
            );

            sqlite3_bind_text(
                documentStatement, 3, document.content.c_str(),
                static_cast<int>(document.content.size()),
                SQLITE_TRANSIENT
            );

            // Выполняем запрос на добавление документа.
            result = sqlite3_step(documentStatement);

            if (result != SQLITE_DONE) {
                throw std::runtime_error(sqlite3_errmsg(db));
            }

            // Получаем ID только что добавленного документа.
            documentIds.push_back(sqlite3_last_insert_rowid(db));

            // Сбрасываем запрос и очищаем переданные параметры,
            // чтобы использовать его для следующего документа.
            sqlite3_reset(documentStatement);
            sqlite3_clear_bindings(documentStatement);
        }

        // Освобождаем подготовленный запрос после сохранения документов.
        sqlite3_finalize(documentStatement);
        documentStatement = nullptr;

        // Подготавливаем запросы для работы со словами и связями.

        // Добавляем уникальное слово в таблицу terms.
        // Если такое слово уже существует, повторно оно не добавляется.
        result = sqlite3_prepare_v2(
            db,
            "INSERT INTO terms (word) VALUES (?) "
            "ON CONFLICT(word) DO NOTHING;",
            -1,
            &termStatement,
            nullptr
        );

        if (result != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        // Подготавливаем запрос для получения ID слова из таблицы terms.
        result = sqlite3_prepare_v2(
            db,
            "SELECT id FROM terms WHERE word = ?;",
            -1,
            &findTermStatement,
            nullptr
        );

        if (result != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        // Подготавливаем запрос для сохранения связи
        // между словом и документом в таблице postings.
        result = sqlite3_prepare_v2(
            db,
            "INSERT INTO postings "
            "(term_id, document_id, frequency) "
            "VALUES (?, ?, ?);",
            -1,
            &postingStatement,
            nullptr
        );

        if (result != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        // Проходим по всем словам обратного индекса.
        for (const auto& [word, postings] : index) {

            // Добавляем слово в таблицу terms.
            sqlite3_bind_text(
                termStatement, 1, word.c_str(),
                -1, SQLITE_TRANSIENT
            );

            result = sqlite3_step(termStatement);

            if (result != SQLITE_DONE) {
                throw std::runtime_error(sqlite3_errmsg(db));
            }

            // Подготавливаем запрос для следующего слова.
            sqlite3_reset(termStatement);
            sqlite3_clear_bindings(termStatement);

            // Ищем идентификатор текущего слова в таблице terms.
            sqlite3_bind_text(
                findTermStatement, 1, word.c_str(),
                -1, SQLITE_TRANSIENT
            );

            result = sqlite3_step(findTermStatement);

            if (result != SQLITE_ROW) {
                throw std::runtime_error(sqlite3_errmsg(db));
            }

            // Получаем ID найденного слова.
            sqlite3_int64 termId =
                sqlite3_column_int64(findTermStatement, 0);

            // Сбрасываем запрос перед поиском следующего слова.
            sqlite3_reset(findTermStatement);
            sqlite3_clear_bindings(findTermStatement);

            // Проходим по всем документам, в которых встречается слово.
            for (const auto& posting : postings) {

                // Проверяем, что индекс документа существует
                // в исходном векторе документов.
                if (posting.documentIndex >= documentIds.size()) {
                    throw std::runtime_error(
                        "Invalid document index in inverted index"
                    );
                }

                // Передаём ID текущего слова.
                sqlite3_bind_int64(
                    postingStatement, 1, termId
                );

                // Передаём ID документа, в котором встречается слово.
                sqlite3_bind_int64(
                    postingStatement, 2,
                    documentIds[posting.documentIndex]
                );

                // Передаём частоту появления слова в документе.
                sqlite3_bind_int(
                    postingStatement, 3, posting.frequency
                );

                // Сохраняем связь в таблице postings.
                result = sqlite3_step(postingStatement);

                if (result != SQLITE_DONE) {
                    throw std::runtime_error(sqlite3_errmsg(db));
                }

                // Подготавливаем запрос для следующей связи.
                sqlite3_reset(postingStatement);
                sqlite3_clear_bindings(postingStatement);
            }
        }

        // Освобождаем все подготовленные SQL-запросы.
        sqlite3_finalize(termStatement);
        sqlite3_finalize(findTermStatement);
        sqlite3_finalize(postingStatement);

        // Обнуляем указатели, чтобы избежать повторного освобождения памяти.
        termStatement = nullptr;
        findTermStatement = nullptr;
        postingStatement = nullptr;

        // Подтверждаем транзакцию и сохраняем все изменения.
        execute("COMMIT;");
    }
    catch (...) {
        // Если произошла ошибка, освобождаем все ещё используемые запросы.
        if (documentStatement != nullptr) {
            sqlite3_finalize(documentStatement);
        }

        if (termStatement != nullptr) {
            sqlite3_finalize(termStatement);
        }

        if (findTermStatement != nullptr) {
            sqlite3_finalize(findTermStatement);
        }

        if (postingStatement != nullptr) {
            sqlite3_finalize(postingStatement);
        }

        // Отменяем все изменения, сделанные в рамках транзакции.
        execute("ROLLBACK;");

        // Передаём исключение вызывающему коду.
        throw;
    }
}

// Ищет все документы, содержащие заданное слово.
std::vector<SearchMatch> Database::findMatches(
    const std::string& word
) const {

    std::vector<SearchMatch> matches;

    // SQL-запрос получает документы и статистику по слову.
    const char* sql =
        "SELECT "
        "d.id, "
        "d.filename, "
        "d.content, "
        "p.frequency, "
        "(SELECT COUNT(*) FROM postings "
        " WHERE term_id = p.term_id), "
        "(SELECT COUNT(*) FROM documents) "
        "FROM postings AS p "
        "JOIN terms AS t ON p.term_id = t.id "
        "JOIN documents AS d ON p.document_id = d.id "
        "WHERE t.word = ?;";

    sqlite3_stmt* statement = nullptr;

    // Подготавливаем SQL-запрос.
    int result = sqlite3_prepare_v2(
        db,
        sql,
        -1,
        &statement,
        nullptr
    );

    if (result != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    try {
        // Передаём искомое слово в SQL-запрос.
        sqlite3_bind_text(
            statement,
            1,
            word.c_str(),
            -1,
            SQLITE_TRANSIENT
        );

        // Получаем все строки, найденные запросом.
        while ((result = sqlite3_step(statement)) == SQLITE_ROW) {

            const auto* filenameText =
                sqlite3_column_text(statement, 1);

            const auto* contentText =
                sqlite3_column_text(statement, 2);

            SearchMatch match{
                sqlite3_column_int(statement, 0),
                filenameText
                    ? reinterpret_cast<const char*>(filenameText)
                    : "",
                contentText
                    ? reinterpret_cast<const char*>(contentText)
                    : "",
                sqlite3_column_int(statement, 3),
                sqlite3_column_int(statement, 4),
                sqlite3_column_int(statement, 5)
            };

            matches.push_back(match);
        }

        if (result != SQLITE_DONE) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
    }
    catch (...) {
        sqlite3_finalize(statement);
        throw;
    }

    // Освобождаем подготовленный запрос.
    sqlite3_finalize(statement);

    return matches;
}


// Получает список всех документов, сохранённых в базе данных.
std::vector<StoredDocument> Database::getAllDocuments() const {
    std::vector<StoredDocument> documents;

    const char* sql =
        "SELECT id, filename, content "
        "FROM documents "
        "ORDER BY id;";

    sqlite3_stmt* statement = nullptr;

    int result = sqlite3_prepare_v2(
        db,
        sql,
        -1,
        &statement,
        nullptr
    );

    if (result != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    try {
        // Получаем документы по одному.
        while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
            const auto* filenameText =
                sqlite3_column_text(statement, 1);

            const auto* contentText =
                sqlite3_column_text(statement, 2);

            StoredDocument document{
                sqlite3_column_int(statement, 0),
                filenameText
                    ? reinterpret_cast<const char*>(filenameText)
                    : "",
                contentText
                    ? reinterpret_cast<const char*>(contentText)
                    : ""
            };

            documents.push_back(document);
        }

        if (result != SQLITE_DONE) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
    }
    catch (...) {
        sqlite3_finalize(statement);
        throw;
    }

    sqlite3_finalize(statement);

    return documents;
}


// Удаляет документ по его идентификатору.

bool Database::deleteDocument(int documentId) {
    // Начинаем транзакцию.
    // IMMEDIATE сразу резервирует возможность записи в базу.
    execute("BEGIN IMMEDIATE;");

    sqlite3_stmt* statement = nullptr;

    try {
        const char* sql =
            "DELETE FROM documents WHERE id = ?;";

        // Подготавливаем SQL-запрос.
        int result = sqlite3_prepare_v2(
            db,
            sql,
            -1,
            &statement,
            nullptr
        );

        if (result != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        // Передаём ID документа в запрос.
        result = sqlite3_bind_int(statement, 1, documentId);

        if (result != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        // Выполняем удаление.
        result = sqlite3_step(statement);

        if (result != SQLITE_DONE) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        // Проверяем, действительно ли был удалён документ.
        bool deleted = sqlite3_changes(db) > 0;

        // Освобождаем подготовленный запрос.
        sqlite3_finalize(statement);
        statement = nullptr;

        if (deleted) {
            // Удаляем термины, которые больше не используются.
            execute(
                "DELETE FROM terms "
                "WHERE id NOT IN "
                "(SELECT term_id FROM postings);"
            );
        }

        // Подтверждаем все изменения.
        execute("COMMIT;");

        return deleted;
    }
    catch (...) {
        // Освобождаем запрос, если он ещё не был освобождён.
        if (statement != nullptr) {
            sqlite3_finalize(statement);
        }

        // Отменяем все изменения транзакции.
        try {
            execute("ROLLBACK;");
        }
        catch (...) {
            // Не заменяем первоначальную ошибку ошибкой отката.
        }

        throw;
    }
}



// Получает основные показатели поисковой базы.
DatabaseStatistics Database::getStatistics() const {
    DatabaseStatistics statistics;

    const char* sql =
        "SELECT "
        "(SELECT COUNT(*) FROM documents), "
        "(SELECT COUNT(*) FROM terms), "
        "(SELECT COUNT(*) FROM postings);";

    sqlite3_stmt* statement = nullptr;

    int result = sqlite3_prepare_v2(
        db,
        sql,
        -1,
        &statement,
        nullptr
    );

    if (result != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    try {
        result = sqlite3_step(statement);

        if (result != SQLITE_ROW) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        statistics.documentCount =
            sqlite3_column_int(statement, 0);

        statistics.uniqueWordCount =
            sqlite3_column_int(statement, 1);

        statistics.postingCount =
            sqlite3_column_int(statement, 2);
    }
    catch (...) {
        sqlite3_finalize(statement);
        throw;
    }

    sqlite3_finalize(statement);

    return statistics;
}
