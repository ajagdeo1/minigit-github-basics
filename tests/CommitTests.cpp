#include "MiniGitRepository.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

void writeFile(const fs::path &path, const std::string &contents){
    
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << contents;

    if (!out){
        throw std::runtime_error("could not write test file");
    }
}

std::string readFile(const fs::path &path){

    std::ifstream in(path, std::ios::binary);

    if (!in){
        throw std::runtime_error("could not read test file");
    }

    std::ostringstream contents;
    contents << in.rdbuf();
    return contents.str();
}

void check(bool condition, const std::string &message){
    
    if (!condition){
        throw std::runtime_error(message);
    }
}

int main(){
    
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path root = fs::temp_directory_path() / ("minigit-commit-test-" + std::to_string(stamp));

    try{
        fs::create_directories(root);
        minigit::MiniGitRepository repo(root);
        repo.initialize();

        const fs::path metadata = root / ".minigit";

        // An empty stage must fail without changing HEAD.
        bool emptyStageFailed = false;
        try{
            repo.commit("empty");
        }catch (const std::runtime_error &){
            emptyStageFailed = true;
        }

        check(emptyStageFailed, "empty stage should fail");
        check(!repo.readHead(), "HEAD should still be empty");

        // First commit.
        writeFile(root / "notes.txt", "first version");
        repo.addFile("notes.txt");
        repo.commit("first commit");

        check(repo.readHead() == std::string("1"), "HEAD should be 1");
        check(repo.nextCommitId() == "2", "next ID should be 2");
        check(readFile(metadata / "commits/1/files/notes.txt") == "first version", "first snapshot should contain staged contents");
        check(readFile(metadata / "commits/1/index.txt") == "notes.txt\n", "commit should contain the index copy");

        const auto first = repo.readCommit("1");
        check(!first.parent, "first commit should have no parent");
        check(first.message == "first commit", "first message should match");
        check(!first.time.empty(), "first commit should have a time");
        check(readFile(metadata / "index.txt").empty(), "index should be empty");
        check(fs::is_empty(metadata / "stage"), "stage should be empty");

        // Stage the same unchanged file and make a later commit.
        repo.addFile("notes.txt");
        repo.commit("second commit");

        check(repo.readHead() == std::string("2"), "HEAD should be 2");
        check(repo.nextCommitId() == "3", "next ID should be 3");

        const auto second = repo.readCommit("2");
        check(second.parent == std::string("1"), "second commit should refer to the first");
        check(second.message == "second commit", "second message should match");
        check(readFile(metadata / "commits/2/files/notes.txt") == "first version", "unchanged staged file should be saved");
        check(readFile(metadata / "index.txt").empty(), "index should be empty");
        check(fs::is_empty(metadata / "stage"), "stage should be empty");

        // An empty message must leave the staged file and index intact.
        repo.addFile("notes.txt");

        const std::string indexBeforeEmptyMessage = readFile(metadata / "index.txt");

        bool emptyMessageFailed = false;
        try{
            repo.commit("");
        }catch (const std::runtime_error &){
            emptyMessageFailed = true;
        }

        check(emptyMessageFailed, "empty message should fail");
        check(repo.readHead() == std::string("2"), "HEAD should be unchanged after an empty message");
        check(readFile(metadata / "index.txt") == indexBeforeEmptyMessage, "index should be unchanged after an empty message");
        check(readFile(metadata / "stage/notes.txt") == "first version", "staged contents should be unchanged after an empty message");

        // Fail after publication and verify rollback.
        const std::string headBeforeRollback = readFile(metadata / "HEAD");
        const std::string nextIdBeforeRollback = readFile(metadata / "NEXT_ID");
        const std::string indexBeforeRollback = readFile(metadata / "index.txt");
        const std::string stageBeforeRollback = readFile(metadata / "stage/notes.txt");

        bool rollbackTestFailed = false;
        try{
            repo.commit("rollback test", []{ throw std::runtime_error("simulated failure"); });
        }catch (const std::runtime_error &){
            rollbackTestFailed = true;
        }

        check(rollbackTestFailed, "simulated failure should be reported");
        check(readFile(metadata / "HEAD") == headBeforeRollback, "rollback should restore HEAD");
        check(readFile(metadata / "NEXT_ID") == nextIdBeforeRollback, "rollback should restore NEXT_ID");
        check(readFile(metadata / "index.txt") == indexBeforeRollback, "rollback should restore the index");
        check(readFile(metadata / "stage/notes.txt") == stageBeforeRollback, "rollback should restore staged contents");
        check(!fs::exists(metadata / "commits/3"), "rollback should remove the new commit");
        check(!fs::exists(metadata / "stage-backup"), "rollback should restore the stage backup");
        
                // An exhausted ID must fail without changing repository state.
        writeFile(metadata / "NEXT_ID", "999999999\n");

        const std::string headBeforeLimit = readFile(metadata / "HEAD");
        const std::string indexBeforeLimit = readFile(metadata / "index.txt");
        const std::string stageBeforeLimit = readFile(metadata / "stage/notes.txt");

        bool limitFailed = false;
        try {
            repo.commit("ID limit test");
        } catch (const std::runtime_error&) {
            limitFailed = true;
        }

        check(limitFailed, "exhausted commit ID should fail");
        check(readFile(metadata / "HEAD") == headBeforeLimit, "HEAD should be unchanged at the ID limit");
        check(readFile(metadata / "NEXT_ID") == "999999999\n", "NEXT_ID should be unchanged at the ID limit");
        check(readFile(metadata / "index.txt") == indexBeforeLimit, "index should be unchanged at the ID limit");
        check(readFile(metadata / "stage/notes.txt") == stageBeforeLimit, "stage should be unchanged at the ID limit");
        check(!fs::exists(metadata / "commits/999999999"), "ID-limit failure should not create a commit");

        // Restore the next ID for the following test.
        writeFile(metadata / "NEXT_ID", "3\n");

        // A missing staged file must fail without changing repository state.
        repo.addFile("notes.txt");

        const std::string headBefore = readFile(metadata / "HEAD");
        const std::string nextIdBefore = readFile(metadata / "NEXT_ID");
        const std::string indexBefore = readFile(metadata / "index.txt");

        fs::remove(metadata / "stage/notes.txt");

        bool missingStageFailed = false;
        try{
            repo.commit("should fail");
        }catch (const std::runtime_error &){
            missingStageFailed = true;
        }

        check(missingStageFailed, "missing staged file should fail");
        check(readFile(metadata / "HEAD") == headBefore, "HEAD should be unchanged after failure");
        check(readFile(metadata / "NEXT_ID") == nextIdBefore, "NEXT_ID should be unchanged after failure");
        check(readFile(metadata / "index.txt") == indexBefore, "index should be unchanged after failure");
        check(!fs::exists(metadata / "commits/3"), "failure should not create commit 3");
        check(!fs::exists(metadata / "commits/3.tmp"), "failure should not leave a temporary commit");

        fs::remove_all(root);
        std::cout << "Commit tests passed\n";
        return 0;
    }
    catch (const std::exception &error){
        std::cerr << "Commit test failed: " << error.what() << '\n';
        std::error_code cleanupError;
        fs::remove_all(root, cleanupError);
        return 1;
    }
}