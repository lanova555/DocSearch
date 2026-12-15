#pragma once

#include <string>

struct sb_stemmer;

class Stemmer {
private:
    sb_stemmer* englishStemmer;
    sb_stemmer* russianStemmer;

public:
    // Создаёт стеммеры для двух языков.
    Stemmer();

    // Освобождает память.
    ~Stemmer();

    // Запрещаем копирование объектов со стеммерами.
    Stemmer(const Stemmer&) = delete;
    Stemmer& operator=(const Stemmer&) = delete;

    // Приводит слово к общей основе.
    std::string stem(const std::string& word) const;
};