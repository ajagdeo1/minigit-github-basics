#include "MiniGitRepository.hpp"
#include <optional>
#include <string>
#include <stdexcept>
#include <system_error>

namespace minigit {
        namespace {
        std::string trimEnd(std::string text) {
            while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) {
                text.pop_back();
            }
            return text;
        }

        
        bool isCommitNumber(const std::string& text) {
            if (text.empty() || text.size() > 9 || text[0] == '0') {
                return false;
            }
            for (char c : text) {
                if (c < '0' || c > '9') {
                    return false;
                }
            }
            return true;
        }
            
        
        void checkMetadata(const std::string& id, const CommitMetadata& metadata) {
            if (trimEnd(metadata.time).empty() || metadata.time.find('\n') != std::string::npos) {
                throw std::runtime_error("damaged metadata for commit " + id + ": invalid time");
            }
            if (!metadata.parent) {
                return;
            }
           
            if (!isCommitNumber(id) || !isCommitNumber(*metadata.parent)
                || std::stoi(*metadata.parent) >= std::stoi(id)) {
                throw std::runtime_error("damaged metadata for commit " + id + ": invalid parent");
            }
        }
    }

    MiniGitRepository::MiniGitRepository(const std::filesystem::path& projectRoot): PathTests_(projectRoot), FileTests_(), index_(PathTests_, FileTests_) {
    }

    void MiniGitRepository::requireRepository() const {
    namespace fs = std::filesystem;
    std::error_code error;
    const fs::path metadata = PathTests_.metadataRoot();

    if (!fs::is_directory(metadata, error)) {
        throw std::runtime_error("not a MiniGit repository: " + PathTests_.projectRoot().string());
    }
    if (!fs::is_regular_file(PathTests_.headFile(), error)) {
        throw std::runtime_error("damaged repository: missing HEAD");
    }
    if (!fs::is_regular_file(PathTests_.indexFile(), error)) {
        throw std::runtime_error("damaged repository: missing index.txt");
    }
    if (!fs::is_directory(metadata / "stage", error)) {
        throw std::runtime_error("damaged repository: missing stage/");
    }
    if (!fs::is_directory(metadata / "commits", error)) {
        throw std::runtime_error("damaged repository: missing commits/");
    }
}

    void MiniGitRepository::initialize() {
        std::error_code error;
        if (std::filesystem::exists(PathTests_.metadataRoot(), error)) {
            requireRepository();
            throw std::runtime_error("repository already exists");
        }

        FileTests_.addDirectories(PathTests_.metadataRoot() / "stage");
        FileTests_.addDirectories(PathTests_.metadataRoot() / "commits");
        FileTests_.writeBytes(PathTests_.headFile(), "");
        FileTests_.writeBytes(PathTests_.indexFile(), "");
    }

       
    void MiniGitRepository::addFile(const std::string& argument) {
        requireRepository();

        // Rejects an empty name, absolute paths, paths outside the project and paths inside .minigit.
        const std::string path = PathTests_.safeRelativeFile(argument);
        const std::filesystem::path source = PathTests_.projectRoot() / path;

        std::error_code error;
        if (std::filesystem::is_directory(source, error)) {
            throw std::runtime_error("cannot add a folder: " + path);
        }
        const std::optional<std::string> bytes = FileTests_.readBytes(source);
        if (!bytes) {
            throw std::runtime_error("file does not exist: " + path);
        }
        std::vector<std::string> entries = index_.read();

        const std::filesystem::path staged = PathTests_.stageFile(path);
        FileTests_.addDirectories(staged.parent_path());
        FileTests_.writeBytes(staged, *bytes);

        if (!IndexTable::contains(entries, path)) {
            entries.push_back(path);
        }
        index_.write(entries);
    }
        
    
        // M4-1: the ID of the latest commit, or no value when there are no commits yet.
    std::optional<std::string> MiniGitRepository::readHead() const {
        const std::optional<std::string> bytes = FileTests_.readBytes(PathTests_.headFile());
        if (!bytes) {
            throw std::runtime_error("damaged repository: missing HEAD");
        }
        const std::string head = trimEnd(*bytes);
        if (head.empty()) {
            return std::nullopt;
        }
        return head;
    }

    // M4-1: the ID the next commit will use. Only reads; advanceCommitId() moves it on.
    // A repository made before M4 has no NEXT_ID: the next ID is then 1 after HEAD, or 1 with no commits.
    std::string MiniGitRepository::nextCommitId() const {
        const std::optional<std::string> bytes = FileTests_.readBytes(PathTests_.nextIdFile());
        if (!bytes) {
            const std::optional<std::string> head = readHead();
            if (!head) {
                return "1";
            }
            if (!isCommitNumber(*head)) {
                throw std::runtime_error("damaged repository: HEAD is not a commit ID");
            }
            return std::to_string(std::stoi(*head) + 1);
        }
        const std::string next = trimEnd(*bytes);
        if (!isCommitNumber(next)) {
            throw std::runtime_error("damaged repository: NEXT_ID is not a commit ID");
        }
        return next;
    }

    // M4-1: saves the ID after the current next ID.
    void MiniGitRepository::advanceCommitId() const {
        const int next = std::stoi(nextCommitId());
        FileTests_.writeBytes(PathTests_.nextIdFile(), std::to_string(next + 1) + "\n");
    }

    // M4-1: metadata.txt holds the parent on line 1 (empty for the first commit),
    // the time on line 2, and the message exactly as given from line 3 on.
    void MiniGitRepository::writeCommitMetadata(const std::string& id, const CommitMetadata& metadata) const {
        checkMetadata(id, metadata);
        FileTests_.addDirectories(PathTests_.commitDirectory(id));
        const std::string text = metadata.parent.value_or("") + "\n" + metadata.time + "\n" + metadata.message;
        FileTests_.writeBytes(PathTests_.commitMetadataFile(id), text);
    }

    CommitMetadata MiniGitRepository::readCommit(const std::string& id) const {
        const std::optional<std::string> bytes = FileTests_.readBytes(PathTests_.commitMetadataFile(id));
        if (!bytes) {
            throw std::runtime_error("missing metadata for commit " + id);
        }
        const std::size_t firstEnd = bytes->find('\n');
        const std::size_t secondEnd = firstEnd == std::string::npos ? std::string::npos : bytes->find('\n', firstEnd + 1);
        if (secondEnd == std::string::npos) {
            throw std::runtime_error("damaged metadata for commit " + id);
        }

        CommitMetadata metadata;
        const std::string parent = trimEnd(bytes->substr(0, firstEnd));
        if (!parent.empty()) {
            metadata.parent = parent;
        }
        metadata.time = trimEnd(bytes->substr(firstEnd + 1, secondEnd - firstEnd - 1));
        metadata.message = bytes->substr(secondEnd + 1);
        checkMetadata(id, metadata);
        return metadata;
    }

    //M4-3 log implimentation
    void MiniGitRepository::log(std::ostream& out) const {
        requireRepository();

        std::optional<std::string> head = readHead();
        if(!head){
            out << "No commits yet\n";
            return;
        }
        bool first = true;
        while (head) {
            const CommitMetadata commit = readCommit(*head);

            if (!first) {
                out << "\n";
            }
            out << "commit " << *head << "\n"
                << "Date: " << commit.time << "\n"
                << "\n"
                << "    " << commit.message << "\n";
            first = false;

            head = commit.parent;
        }

}
}