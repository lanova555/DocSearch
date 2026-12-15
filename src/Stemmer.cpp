#include "Stemmer.h"

#include <libstemmer.h>

#include <stdexcept>

// Создаём стеммеры один раз при создании объекта.
Stemmer::Stemmer() {
    englishStemmer = sb_stemmer_new("english", "UTF_8");

    if (englishStemmer == nullptr) {
        throw std::runtime_error("Could not create English stemmer");
    }

    russianStemmer = sb_stemmer_new("russian", "UTF_8");

    if (russianStemmer == nullptr) {
        sb_stemmer_delete(englishStemmer);
        englishStemmer = nullptr;

        throw std::runtime_error("Could not create Russian stemmer");
    }
}


// Освобождаем память при уничтожении объекта.
Stemmer::~Stemmer() {
    sb_stemmer_delete(englishStemmer);
    sb_stemmer_delete(russianStemmer);
}


// Приводим слово к основе.
std::string Stemmer::stem(const std::string& word) const {
    if (word.empty()) {
        return "";
    }

    // Определяем язык по первому байту UTF-8.
    unsigned char firstByte =
        static_cast<unsigned char>(word[0]);

    sb_stemmer* currentStemmer = englishStemmer;

    if (firstByte == 0xD0 || firstByte == 0xD1) {
        currentStemmer = russianStemmer;
    }

    // Выполняем стемминг.
    const sb_symbol* result = sb_stemmer_stem(
        currentStemmer,
        reinterpret_cast<const sb_symbol*>(word.data()),
        static_cast<int>(word.size())
    );

    if (result == nullptr) {
        throw std::runtime_error("Could not stem word");
    }

    // Копируем результат, пока буфер стеммера не перезаписан.
    return std::string(
        reinterpret_cast<const char*>(result),
        sb_stemmer_length(currentStemmer)
    );
}