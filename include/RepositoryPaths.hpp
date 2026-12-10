#pragma once
#include <string>
#include <filesystem>
namespace minigit{

    class RepositoryPaths {
        public:
            explicit RepositoryPaths(std::filesystem::path projectRoot);
        
            const std::filesystem::path& projectRoot() const;
            const std::filesystem::path& metadataRoot() const;
            std::filesystem::path commitDirectory(const std::string& id) const;
            std::filesystem::path committedFile(const std::string& id, const std::string& path) const;

            std::filesystem::path stageFile(const std::string& path) const;

            //Validates a supplied file path returning a normalized path relative to project root.
            // throws runtime_error for unsafe paths.
            std::string safeRelativeFile(const std::string& argument) const;
            //Issue 6 of Lab
            std::filesystem::path headFile() const;
            std::filesystem::path indexFile() const;
            std::filesystem::path nextIdFile() const;
            std::filesystem::path commitMetadataFile(const std::string& id) const;

        private:
            std::filesystem::path projectRoot_;
            std::filesystem::path metadataRoot_;
    };
} // namespace minigit
