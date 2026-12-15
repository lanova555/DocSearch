#ifndef DOCUMENT_LOADER_H
#define DOCUMENT_LOADER_H

#include "Document.h"
#include <filesystem>
#include <vector>

class DocumentLoader {
    public:
        std::vector<Document> loadFromDirectory(
            const std::filesystem::path& directory
        ) const;
};

#endif