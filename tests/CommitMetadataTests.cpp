#include "MiniGitRepository.hpp"
#include "RepositoryPaths.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {

int failures = 0;

void check(bool condition, const std::string& message) {
    std::cout << (condition ? "  PASS  " : "  FAIL  ") << message << '\n';
    if (!condition) {
        ++failures;
    }
}

fs::path makeTempFolder(const std::string& name) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path folder = fs::temp_directory_path() / ("minigit-m4-1-" + name + "-" + std::to_string(stamp));
    fs::create_directories(folder);
    return folder;
}

void makeFile(const fs::path& file, const std::string& bytes) {
    std::ofstream output(file, std::ios::binary);
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::string readFile(const fs::path& file) {
    std::ifstream input(file, std::ios::binary);
    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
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

} // namespace

int main() {
    const fs::path root = makeTempFolder("repo");
    const fs::path metadata = root / ".minigit";

    // Path construction: everything stays under .minigit/.
    const minigit::RepositoryPaths paths(root);
    check(paths.nextIdFile() == metadata / "NEXT_ID", "nextIdFile() is .minigit/NEXT_ID");
    check(paths.commitMetadataFile("2") == metadata / "commits" / "2" / "metadata.txt",
          "commitMetadataFile(\"2\") is .minigit/commits/2/metadata.txt");

    minigit::MiniGitRepository repository(root);
    repository.initialize();

    // Reading HEAD.
    check(!repository.readHead().has_value(), "readHead() has no value right after init");
    makeFile(metadata / "HEAD", "3\n");
    check(repository.readHead() == std::string("3"), "readHead() returns 3 for HEAD \"3\\n\"");
    check(readFile(metadata / "HEAD") == "3\n", "readHead() does not change HEAD");
    makeFile(metadata / "HEAD", "");

    // First and later IDs.
    check(!fs::exists(metadata / "NEXT_ID"), "init does not create NEXT_ID");
    check(repository.nextCommitId() == "1", "first ID is 1 when there is no NEXT_ID and no commits");
    check(repository.nextCommitId() == "1", "nextCommitId() only reads; asking twice still gives 1");
    repository.advanceCommitId();
    check(repository.nextCommitId() == "2", "after advanceCommitId() the next ID is 2");
    repository.advanceCommitId();
    check(repository.nextCommitId() == "3", "after another advance the next ID is 3");
    check(readFile(metadata / "NEXT_ID") == "3\n", "NEXT_ID holds 3");

    // Existing repository without NEXT_ID but with commits: the next ID follows HEAD.
    fs::remove(metadata / "NEXT_ID");
    makeFile(metadata / "HEAD", "4\n");
    check(repository.nextCommitId() == "5", "without NEXT_ID the next ID is HEAD + 1");
    makeFile(metadata / "HEAD", "");

    // Malformed NEXT_ID.
    makeFile(metadata / "NEXT_ID", "abc");
    check(throws([&] { repository.nextCommitId(); }), "malformed NEXT_ID throws");
    check(throws([&] { repository.advanceCommitId(); }), "advanceCommitId() throws on malformed NEXT_ID");
    check(readFile(metadata / "NEXT_ID") == "abc", "malformed NEXT_ID is left unchanged");
    fs::remove(metadata / "NEXT_ID");

    // Metadata round-trip.
    minigit::CommitMetadata first;
    first.time = "2026-12-08 18:00:00";
    first.message = "first commit";
    repository.writeCommitMetadata("1", first);
    const minigit::CommitMetadata firstBack = repository.readCommit("1");
    check(!firstBack.parent.has_value(), "first commit reads back with no parent");
    check(firstBack.time == first.time, "time reads back exactly");
    check(firstBack.message == first.message, "message reads back exactly");

    minigit::CommitMetadata second;
    second.parent = std::string("1");
    second.time = "2026-12-08 18:05:00";
    second.message = "fix: two lines\nsecond line";
    repository.writeCommitMetadata("2", second);
    const minigit::CommitMetadata secondBack = repository.readCommit("2");
    check(secondBack.parent == std::string("1"), "later commit reads back its parent");
    check(secondBack.message == second.message, "a message with a newline reads back exactly");

    // Missing or malformed metadata.
    check(throws([&] { repository.readCommit("9"); }), "missing commit metadata throws");
    makeFile(metadata / "commits" / "2" / "metadata.txt", "1");
    check(throws([&] { repository.readCommit("2"); }), "malformed commit metadata throws");

        // Malformed fields: the lines are there but a value is not valid.
    const fs::path commitTwo = metadata / "commits" / "2" / "metadata.txt";
    makeFile(commitTwo, "1\n\nmessage");
    check(throws([&] { repository.readCommit("2"); }), "an empty time throws");
    makeFile(commitTwo, "1\n   \nmessage");
    check(throws([&] { repository.readCommit("2"); }), "a time of only spaces throws");
    for (const std::string parent : {"abc", "0", "-1", "01", "1x", "../1"}) {
        makeFile(commitTwo, parent + "\n2026-12-08 18:05:00\nmessage");
        check(throws([&] { repository.readCommit("2"); }), "invalid parent \"" + parent + "\" throws");
    }
    makeFile(commitTwo, "2\n2026-12-08 18:05:00\nmessage");
    check(throws([&] { repository.readCommit("2"); }), "a commit that is its own parent throws");
    makeFile(commitTwo, "3\n2026-12-08 18:05:00\nmessage");
    check(throws([&] { repository.readCommit("2"); }), "a parent newer than the commit throws");

    // Writing checks the same fields and saves nothing when one is not valid.
    minigit::CommitMetadata invalid;
    invalid.message = "no time";
    check(throws([&] { repository.writeCommitMetadata("3", invalid); }), "writing an empty time throws");
    invalid.time = "2026-12-08\n18:10:00";
    check(throws([&] { repository.writeCommitMetadata("3", invalid); }), "writing a time with a line break throws");
    invalid.time = "2026-12-08 18:10:00";
    invalid.parent = std::string("abc");
    check(throws([&] { repository.writeCommitMetadata("3", invalid); }), "writing an invalid parent throws");
    check(!fs::exists(metadata / "commits" / "3"), "nothing is saved when the metadata is not valid");
    
    std::error_code cleanupError;
    fs::remove_all(root, cleanupError);

    std::cout << '\n' << failures << " failed\n";
    return failures == 0 ? 0 : 1;
}
