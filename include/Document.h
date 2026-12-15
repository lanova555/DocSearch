#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <filesystem>
#include <string>

struct Document {
    std::filesystem::path path;
    std::string content;
};

#endif