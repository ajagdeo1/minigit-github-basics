#pragma once
#include <filesystem>
#include <string>

#include "FileSystem.hpp"
#include "IndexTable.hpp"
#include "RepositoryPaths.hpp"

namespace minigit {

class MiniGitRepository {
public:
    explicit MiniGitRepository(const std::filesystem::path& projectRoot);
    void requireRepository() const;
    void initialize();
    void addFile(const std::string& argument);

private:
    RepositoryPaths PathTests_;
    FileSystem FileTests_;
    IndexTable index_;
};

}