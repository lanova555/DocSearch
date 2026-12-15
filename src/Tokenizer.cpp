
#include "Tokenizer.h"

#include <cstdint>

// Вспомогательные функции находятся в анонимном пространстве имён.
// Это означает, что они доступны только внутри данного файла.
namespace {

// Декодирует один символ UTF-8 и возвращает его Unicode-код.
// position — текущая позиция в строке.
// codePoint — результат декодирования.
bool decodeUtf8(
    const std::string& text,
    std::size_t& position,
    std::uint32_t& codePoint
) {
    // Получаем первый байт символа.
    unsigned char first = text[position];

    // Если первый байт меньше 0x80, символ состоит из одного байта (ASCII).
    if (first < 0x80) {
        codePoint = first;
        ++position;
        return true;
    }

    // Определяем количество байтов, из которых состоит символ UTF-8.
    int length = 0;

    if ((first & 0xE0) == 0xC0) {
        length = 2;
        codePoint = first & 0x1F;
    }
    else if ((first & 0xF0) == 0xE0) {
        length = 3;
        codePoint = first & 0x0F;
    }
    else if ((first & 0xF8) == 0xF0) {
        length = 4;
        codePoint = first & 0x07;
    }
    else {
        // Если первый байт не соответствует формату UTF-8, возвращаем ошибку.
        return false;
    }

    // Проверяем, хватает ли оставшихся байтов для полного символа.
    if (position + length > text.size()) {
        return false;
    }

    // Обрабатываем оставшиеся байты символа.
    for (int i = 1; i < length; ++i) {
        unsigned char next = text[position + i];

        // Проверяем, является ли байт продолжением UTF-8 символа.
        if ((next & 0xC0) != 0x80) {
            return false;
        }

        // Собираем Unicode-код из последовательности байтов.
        codePoint = (codePoint << 6) | (next & 0x3F);
    }

    // Проверяем корректность полученного Unicode-кода:
    // исключаем избыточные кодировки, недопустимые диапазоны
    // и коды суррогатных символов.
    if ((length == 2 && codePoint < 0x80) ||
        (length == 3 && codePoint < 0x800) ||
        (length == 4 && codePoint < 0x10000) ||
        codePoint > 0x10FFFF ||
        (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
        return false;
    }

    // Перемещаем позицию на следующий символ.
    position += length;
    return true;
}

// Кодирует Unicode-символ обратно в последовательность байтов UTF-8.
void encodeUtf8(
    std::uint32_t codePoint,
    std::string& result
) {
    // Для символов до U+007F используется один байт.
    if (codePoint <= 0x7F) {
        result += static_cast<char>(codePoint);
    }
    // Для символов до U+07FF используются два байта.
    else if (codePoint <= 0x7FF) {
        result += static_cast<char>(0xC0 | (codePoint >> 6));
        result += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
    // Для символов до U+FFFF используются три байта.
    else if (codePoint <= 0xFFFF) {
        result += static_cast<char>(0xE0 | (codePoint >> 12));
        result += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
    // Для остальных допустимых Unicode-символов используются четыре байта.
    else {
        result += static_cast<char>(0xF0 | (codePoint >> 18));
        result += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
        result += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
}

// Проверяет, относится ли символ к допустимым символам слова.
// Учитываются английские буквы, цифры и символы кириллицы.
bool isWordCharacter(std::uint32_t c) {
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') ||
           (c >= 0x0400 && c <= 0x052F);
}

// Преобразует заглавную английскую или русскую букву в строчную.
std::uint32_t toLower(std::uint32_t c) {
    // Преобразование английских букв A-Z.
    if (c >= 'A' && c <= 'Z') {
        return c + 32;
    }

    // Преобразование основных заглавных букв русской кириллицы.
    if (c >= 0x0410 && c <= 0x042F) {
        return c + 32;
    }

    // Преобразование дополнительных заглавных букв кириллицы.
    if (c >= 0x0400 && c <= 0x040F) {
        return c + 80;
    }

    // Если символ не является заглавной буквой из этих диапазонов,
    // оставляем его без изменений.
    return c;
}

}

// Разбивает исходный текст на отдельные слова и возвращает их в виде вектора.
std::vector<std::string> Tokenizer::tokenize(
    const std::string& text
) const {
    // Вектор для хранения найденных слов.
    std::vector<std::string> tokens;

    // Строка для накопления символов текущего слова.
    std::string currentToken;

    // Позиция текущего символа в исходной строке.
    std::size_t position = 0;

    // Обрабатываем текст, пока не достигнем его конца.
    while (position < text.size()) {
        std::uint32_t codePoint = 0;

        // Сохраняем начальную позицию на случай ошибки декодирования.
        std::size_t oldPosition = position;

        // Получаем очередной Unicode-символ из UTF-8 строки.
        if (!decodeUtf8(text, position, codePoint)) {
            // При некорректном символе пропускаем один байт.
            position = oldPosition + 1;

            // Если до ошибки уже собиралось слово, сохраняем его.
            if (!currentToken.empty()) {
                tokens.push_back(currentToken);
                currentToken.clear();
            }

            continue;
        }

        // Если символ относится к слову, добавляем его в текущую строку.
        // Перед добавлением преобразуем заглавную букву в строчную.
        if (isWordCharacter(codePoint)) {
            encodeUtf8(toLower(codePoint), currentToken);
        }
        // Если встретился разделитель (например, пробел или пунктуация),
        // сохраняем накопленное слово и начинаем собирать следующее.
        else if (!currentToken.empty()) {
            tokens.push_back(currentToken);
            currentToken.clear();
        }
    }

    // После завершения цикла сохраняем последнее слово,
    // если оно не закончилось разделителем.
    if (!currentToken.empty()) {
        tokens.push_back(currentToken);
    }

    // Возвращаем вектор обработанных слов.
    return tokens;
}
