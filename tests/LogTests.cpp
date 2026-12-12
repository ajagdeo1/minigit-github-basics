#include "MiniGitRepository.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {
    int failures = 0;

    void check(bool condition, const std::string& message) {
        std::cout << (condition ? "PASS: " : "FAIL: ") << message << "\n";
        if (!condition) {
            ++failures;
        }
    }

    fs::path makeTempFolder(const std::string& name) {
        const fs::path folder = fs::temp_directory_path() / ("M4-3-" + name);
        std::error_code ec;
        fs::remove_all(folder, ec);
        fs::create_directory(folder, ec);
        return folder;
    }

    void makeFile(const fs::path& file, const std::string& bytes) {
        std::ofstream output(file, std::ios::binary);
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }

    std::map<std::string, std::string> snapshot(const fs::path& dir) {
        std::map<std::string, std::string> files;
        for (const auto& entry : fs::recursive_directory_iterator(dir)) {
            if (entry.is_regular_file()) {
                std::ifstream in(entry.path(), std::ios::binary);
                std::ostringstream contents;
                contents << in.rdbuf();
                files[entry.path().string()] = contents.str();
            }
        }
        return files;
    }

    template <typename Action>
    bool throws(Action action) {
        try {
            action();
        } catch (const std::runtime_error&) {
            return true;
        }
        return false;
    }
}

int main() {
    // Not a repository
    {
        const fs::path root = makeTempFolder("Not repo");
        minigit::MiniGitRepository repository(root);
        std::ostringstream out;
        check(throws([&] { repository.log(out); }), "log throws when not repository");
        check(out.str().empty(), "output is empty when not repository");
        std::error_code ec;
        fs::remove_all(root, ec);
    }

    const fs::path root = makeTempFolder("repo");
    const fs::path metadata = root / ".minigit";
    minigit::MiniGitRepository repository(root);
    repository.initialize();

    // No commits
    {
        const auto before = snapshot(metadata);
        std::ostringstream out;
        repository.log(out);
        check(out.str() == "No commits yet\n", "no commits prints \"No commits yet\"");
        check(snapshot(metadata) == before, "no commits: .minigit unchanged");
    }

    // One commit
    {
        minigit::CommitMetadata c1;
        c1.time = "2024-06-05 12:00:00";
        c1.message = "First commit";
        repository.writeCommitMetadata("1", c1);
        makeFile(metadata / "HEAD", "1\n");

        std::ostringstream out;
        repository.log(out);
        check(out.str() == "commit 1\nDate: 2024-06-05 12:00:00\n\n    First commit\n",
              "one commit: prints its ID, time and message");
    }

    // Three commits, newest first
    {
        minigit::CommitMetadata c2;
        c2.parent = std::string("1");
        c2.time = "2024-06-05 12:30:00";
        c2.message = "Second commit";
        repository.writeCommitMetadata("2", c2);

        minigit::CommitMetadata c3;
        c3.parent = std::string("2");
        c3.time = "2024-06-05 13:00:00";
        c3.message = "Third commit";
        repository.writeCommitMetadata("3", c3);
        makeFile(metadata / "HEAD", "3\n");

        const auto before = snapshot(metadata);
        std::ostringstream out;
        repository.log(out);
        const std::string text = out.str();

        const auto p3 = text.find("Third commit");
        const auto p2 = text.find("Second commit");
        const auto p1 = text.find("First commit");
        check(p3 != std::string::npos && p2 != std::string::npos && p1 != std::string::npos,
              "three commits are present");
        check(p3 < p2 && p2 < p1, "commits are in newest first order");
        check(text.find("    Third commit\n\ncommit 2") != std::string::npos,
              "blank line between commit 3 and commit 2");
        check(text.find("    Second commit\n\ncommit 1") != std::string::npos,
              "blank line between commit 2 and commit 1");
        check(text.size() < 2 || text.substr(text.size() - 2) != "\n\n",
              "three commits: no extra newlines at the end");
        check(snapshot(metadata) == before, "three commits: .minigit unchanged after log()");
    }

    std::error_code cleanupError;
    fs::remove_all(root, cleanupError);

    std::cout << '\n' << failures << " failed\n";
    return failures == 0 ? 0 : 1;
}