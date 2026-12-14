#include <filesystem>
#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include "MiniGitRepository.hpp"
#include "CommandLineApp.hpp"

namespace fs = std::filesystem;

static fs::path TempFolder(const std::string& name) {
    fs::path temp = fs::temp_directory_path() / ("minigit-tests-" + name);
    fs::remove_all(temp);
    fs::create_directories(temp);
    return temp;
}

static bool isEmpty(const fs::path& path) {
    return fs::directory_iterator(path) == fs::directory_iterator();
}

static bool RepositoryLeavesFolderEmpty(){
    fs::path temp = TempFolder("Repository");
    minigit::MiniGitRepository repo(temp);
    bool check = isEmpty(temp);
    fs::remove_all(temp);
    return check;
}

static bool CommandLineAppLeavesFolderEmpty(){
    fs::path temp = TempFolder("CommandLineApp");
    minigit::CommandLineApp app(temp);
    bool check = isEmpty(temp);
    fs::remove_all(temp);
    return check;
}
static bool MissingFilenameReturnsError() {
    fs::path temp = TempFolder("MissingFilename");
    minigit::CommandLineApp app(temp);
    std::ostringstream err;
    int result = app.run({"add"}, std::cout, err);
    fs::remove_all(temp);
    return result == 1 && err.str().find("Error:") != std::string::npos;
}
static bool InvalidCommandTest() {
    fs::path temp = TempFolder("InvalidCommand");
    minigit::CommandLineApp app(temp);
    std::ostringstream err;
    int result = app.run({"test"}, std::cout, err);
    fs::remove_all(temp);
    return result == 1 && err.str().find("Error:") != std::string::npos;
}
static bool AddCommandTest() {
    fs::path temp = TempFolder("AddCommand");
    minigit::MiniGitRepository repo(temp);
    repo.initialize();
    std::ofstream file(temp / "a.txt");
    file << "Hello";
    file.close();
    minigit::CommandLineApp app(temp);
    std::ostringstream err;
    int result = app.run({"add", "a.txt"}, std::cout, err);
    fs::remove_all(temp);
    return result == 0;
}
static bool InitCommandTest() {
    fs::path temp = TempFolder("InitCommand");
    minigit::CommandLineApp app(temp);
    int result = app.run({"init"}, std::cout, std::cerr);
    bool check = result == 0 && fs::exists(temp / ".minigit");
    fs::remove_all(temp);
    return check;
}
static bool CommitCommandTest() {
    fs::path temp = TempFolder("Commit");
    minigit::CommandLineApp app(temp);
    app.run({"init"}, std::cout, std::cerr);
    std::ofstream file(temp / "a.txt");
    file << "Testfile";
    file.close();
    app.run({"add", "a.txt"}, std::cout, std::cerr);
    int result = app.run({"commit", "-m", "First commit"}, std::cout, std::cerr);
    std::ostringstream out;
    app.run({"log"}, out, std::cerr);
    
    bool check = result == 0 &&
             out.str().find("First commit") != std::string::npos;
    fs::remove_all(temp);
    return check;
}
static bool LogCommandTest() {
    fs::path temp = TempFolder("Log");
    minigit::CommandLineApp app(temp);
    app.run({"init"}, std::cout, std::cerr);
    std::ostringstream out;
    int result = app.run({"log"}, out, std::cerr);

    bool check = result == 0 && out.str() == "No commits yet\n";
    fs::remove_all(temp);
    return check;
}

int main() {
    int failures = 0;
    if(!RepositoryLeavesFolderEmpty()){
        std::cerr << "Failure: MiniGitRepository leaves folder non-empty\n";
        failures++;
    }
    if(!CommandLineAppLeavesFolderEmpty()){
        std::cerr << "Failure: CommandLineApp leaves folder non-empty\n";
        failures++;
    }
    if (!MissingFilenameReturnsError()) {
    std::cerr << "Failure: Missing filename\n";
    failures++;
    }
    if (!InvalidCommandTest()) {
    std::cerr << "Failure: Invalid command\n";
    failures++;
    }
    if (!AddCommandTest()) {
    std::cerr << "Failure: Add command\n";
    failures++;
    }
    if (!InitCommandTest()) {
    std::cerr << "Failure: Init command\n";
    failures++;
    }
    if (!CommitCommandTest()) {
    std::cerr << "Failure: Commit command\n";
    failures++;
    }
    if (!LogCommandTest()) {
    std::cerr << "Failure: Log command\n";
    failures++;
    }
    return failures == 0 ? 0 : 1;
}
