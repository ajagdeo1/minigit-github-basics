#pragma once
#include <string>
#include <vector>
#include "FileSystem.hpp"
#include "RepositoryPaths.hpp"

namespace minigit {
    class IndexTable{
        private:
        RepositoryPaths paths_;
        FileSystem fileSystem_;

        public:

        IndexTable(RepositoryPaths paths, FileSystem fileSystem);
        
        std::vector<std::string> read() const;
        static bool contains(const std::vector<std::string>& entries, const std::string& path);
        void write(const std::vector<std::string>& entries) const;
    };
}