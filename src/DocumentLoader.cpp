
#include "DocumentLoader.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

// Загружает все текстовые документы из указанной директории.
std::vector<Document> DocumentLoader::loadFromDirectory(
    const std::filesystem::path& directory
) const {

    // Проверяем, существует ли указанная папка
    // и действительно ли она является директорией.
    if (!std::filesystem::exists(directory) || !std::filesystem::is_directory(directory)) {
        throw std::runtime_error("Invalid directory");
    }

    // Вектор для хранения загруженных документов.
    std::vector<Document> documents;

    // Рекурсивно обходим указанную директорию и все вложенные папки.
    for (const auto& entry :
        std::filesystem::recursive_directory_iterator(directory)) {

            // Пропускаем элементы, которые не являются файлами,
            // а также файлы с расширением, отличным от .txt.
            if (!entry.is_regular_file() || entry.path().extension() != ".txt") {
                continue;
            }

            // Открываем файл в бинарном режиме,
            // чтобы прочитать его содержимое без преобразования символов.
            std::ifstream file(entry.path(), std::ios::binary);

            // Проверяем, удалось ли открыть файл.
            if (!file) {
                throw std::runtime_error("Cannot open file");
            }

            // Создаём объект документа.
            Document document;

            // Сохраняем путь к исходному файлу.
            document.path = entry.path();

            // Считываем всё содержимое файла в строку.
            // istreambuf_iterator позволяет прочитать файл целиком.
            document.content = std::string(
                std::istreambuf_iterator<char>(file),
                std::istreambuf_iterator<char>()
            );

            // Добавляем загруженный документ в общий вектор.
            documents.push_back(std::move(document));
        }

    // Возвращаем список всех загруженных документов.
    return documents;
}
