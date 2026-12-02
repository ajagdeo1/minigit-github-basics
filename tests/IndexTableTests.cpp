#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include "FileSystem.hpp"
#include "IndexTable.hpp"
#include "RepositoryPaths.hpp"

namespace fs = std::filesystem;
using namespace minigit;

using Entries = std::vector<std::string>;

static fs::path makeRepo(const std::string& name) {
    fs::path root = fs::temp_directory_path() / name;
    fs::remove_all(root);
    fs::create_directories(root / ".minigit");
    return root;
}

static IndexTable makeTable(const fs::path& root) {
    return IndexTable(RepositoryPaths(root), FileSystem());
}

static bool check(bool condition, const std::string& name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << "\n";
    }
    return condition;
}

int main(){
    bool ok = true;

    //Index returns the stored paths when read
    {
    fs::path root = makeRepo("Test_case_1_read");
    FileSystem files;
    files.writeBytes(root / ".minigit" / "index.txt", "Test1.txt\nTest2.txt\n");
    IndexTable table = makeTable(root);
    ok &= check(table.read() == Entries{"Test1.txt", "Test2.txt"}, "read returns stored paths");
    fs::remove_all(root);
    }

    //Index stores paths correctly when written
    {
    fs::path root = makeRepo("Test_case_2_write");
    IndexTable table = makeTable(root);
    table.write(Entries{"Test1.txt", "Test2.txt"});
    FileSystem files;
    auto bytes = files.readBytes(root / ".minigit" / "index.txt");
    ok &= check(bytes.has_value() && *bytes == "Test1.txt\nTest2.txt\n", "write stores one path per line");
    fs::remove_all(root);
    }

    //paths are sorted
    {
    fs::path root = makeRepo("Test_case_3_sort");
    IndexTable table = makeTable(root);
    table.write(Entries{"Test3.txt", "Test2.txt", "Test1.txt"});
    ok &= check(table.read() == Entries{"Test1.txt", "Test2.txt", "Test3.txt"}, "paths are sorted");
    fs::remove_all(root);
    }

    //dupes arent sorted
    {
    fs::path root = makeRepo("Test_case_4_dupes");
    IndexTable table = makeTable(root);
    table.write(Entries{"Test1.txt", "Test1.txt", "Test2.txt", "Test2.txt"});
    ok &= check(table.read() == Entries{"Test1.txt", "Test2.txt"}, "duplicates are deleted");
    fs::remove_all(root);
    }

    //subfolder paths uses / to seperate
    {
    fs::path root = makeRepo("Test_case_5_seperate");
    IndexTable table = makeTable(root);
    table.write(Entries{"src\\main.cpp"});
    ok &= check(table.read() == Entries{"src/main.cpp"}, "backslash becomes /");
    fs::remove_all(root);
    }

    //missing index reads as empty
    {
    fs::path root = makeRepo("Test_case_6_missing");
    IndexTable table = makeTable(root);
    ok &= check(table.read().empty(), "missing index reads as empty");
    fs::remove_all(root);
    }

    Entries entries{"Test1.txt", "src/main.cpp"};
    ok &= check(IndexTable::contains(entries, "Test1.txt"), "contains find a path");
    ok &= check(!IndexTable::contains(entries, "Test10.txt"), "contains misses an non-existant path");
    ok &= check(IndexTable::contains(entries, "src\\main.cpp"), "contains normalizes the seperator");

    return ok? 0 : 1;
}

