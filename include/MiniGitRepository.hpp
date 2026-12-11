#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <ostream>

#include "FileSystem.hpp"
#include "IndexTable.hpp"
#include "RepositoryPaths.hpp"

namespace minigit {

    struct CommitMetadata {
    std::optional<std::string> parent;   
    std::string time;
    std::string message;
};
    

class MiniGitRepository {
public:
    explicit MiniGitRepository(const std::filesystem::path& projectRoot);
    void requireRepository() const;
    void initialize();
    void addFile(const std::string& argument);

    std::optional<std::string> readHead() const;
    std::string nextCommitId() const;
    void advanceCommitId() const;
    void writeCommitMetadata(const std::string& id, const CommitMetadata& metadata) const;
    CommitMetadata readCommit(const std::string& id) const;  

    void log(std::ostream& out) const;

private:
    RepositoryPaths PathTests_;
    FileSystem FileTests_;
    IndexTable index_;
};

}