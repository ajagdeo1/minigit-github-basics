#include "MiniGitRepository.hpp"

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
    const fs::path folder = fs::temp_directory_path() / ("minigit-m3-1-" + name + "-" + std::to_string(stamp));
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

bool addThrows(minigit::MiniGitRepository& repository, const std::string& argument) {
    try {
        repository.addFile(argument);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

} 


int main() {
    const fs::path root = makeTempFolder("repo");
    const fs::path metadata = root / ".minigit";
    minigit::MiniGitRepository repository(root);
    repository.initialize();

    // New file: copied exactly to the stage and listed once in the index.
    makeFile(root / "a.txt", std::string("line 1\nline 2\n") + '\0' + "end");
    repository.addFile("a.txt");
    check(readFile(metadata / "stage" / "a.txt") == readFile(root / "a.txt"), "new file: staged bytes match exactly");
    check(readFile(metadata / "index.txt") == "a.txt\n", "new file: index lists a.txt once");

    // Same file again after changing it: staged copy replaced, no duplicate in the index.
    makeFile(root / "a.txt", "changed");
    repository.addFile("a.txt");
    check(readFile(metadata / "stage" / "a.txt") == "changed", "same file again: staged copy has the new bytes");
    check(readFile(metadata / "index.txt") == "a.txt\n", "same file again: index has no duplicate");

    // File in a subfolder: staged at the same relative path; index uses / and stays sorted.
    fs::create_directories(root / "src");
    makeFile(root / "src" / "b.txt", "in a subfolder");
    repository.addFile("src/b.txt");
    check(readFile(metadata / "stage" / "src" / "b.txt") == "in a subfolder", "subfolder: staged at stage/src/b.txt");
    check(readFile(metadata / "index.txt") == "a.txt\nsrc/b.txt\n", "subfolder: index stores src/b.txt with /, sorted");

    // Error cases: each throws and changes nothing in .minigit.
    const std::string indexBefore = readFile(metadata / "index.txt");
    const std::string stagedBefore = readFile(metadata / "stage" / "a.txt");
    makeFile(root / "outside-check.txt", "x");

    check(addThrows(repository, ""), "empty name throws");
    check(addThrows(repository, "missing.txt"), "missing file throws");
    check(addThrows(repository, "src"), "a folder throws");
    check(addThrows(repository, "../outside.txt"), "path outside the project throws");
    check(addThrows(repository, fs::absolute(root / "outside-check.txt").string()), "absolute path throws");
    check(addThrows(repository, ".minigit/HEAD"), "path inside .minigit throws");
    check(readFile(metadata / "index.txt") == indexBefore, "error cases do not change index.txt");
    check(readFile(metadata / "stage" / "a.txt") == stagedBefore, "error cases do not change the stage");
    check(!fs::exists(metadata / "stage" / "missing.txt") && !fs::exists(metadata / "stage" / "src" / "src"),
          "error cases create nothing in the stage");

    // Not a repository: throws and creates nothing.
    const fs::path plain = makeTempFolder("plain");
    makeFile(plain / "a.txt", "hello");
    minigit::MiniGitRepository notRepository(plain);
    check(addThrows(notRepository, "a.txt"), "not a repository throws");
    check(!fs::exists(plain / ".minigit"), "not a repository: nothing is created");

    std::error_code cleanupError;
    fs::remove_all(root, cleanupError);
    fs::remove_all(plain, cleanupError);

    std::cout << '\n' << failures << " failed\n";
    return failures == 0 ? 0 : 1;
}
