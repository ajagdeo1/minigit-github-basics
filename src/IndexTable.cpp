#include "IndexTable.hpp"

#include <set>

namespace minigit {
    namespace{
        std::string norm(std::string path) {
            for (char& c : path){
                if(c == '\\'){
                    c = '/';
                }
            }
            return path;
        }
    }

    IndexTable::IndexTable(RepositoryPaths paths, FileSystem fileSystem) : paths_(paths), fileSystem_(fileSystem) {}

    std::vector<std::string> IndexTable::read() const {
        std::vector<std::string> entries;

        const auto bytes = fileSystem_.readBytes(paths_.indexFile());
        if(!bytes){
            return entries;
        }
        std::string line;
        for(char c : *bytes){
            if (c == '\n') {
                if (!line.empty()){
                    entries.push_back(line);
                }
                line.clear();
            } else if (c != '\r'){
                line += c;
            }
        }
        if (!line.empty()){
            entries.push_back(line);
        }
        return entries;
    }

    bool IndexTable::contains(const std::vector<std::string>& entries, const std::string& path) {
        const std::string want = norm(path);
        for (const std::string& entry : entries){
            if (entry == want){
                return true;
            }
        }
        return false;
    }

    void IndexTable::write(const std::vector<std::string>& entries) const {
        std::set<std::string> CreatedOne;
        for (const std::string& entry : entries) {
            CreatedOne.insert(norm(entry));
        }
        std::string text;
        for (const std::string& entry : CreatedOne) {
            text += entry;
            text += '\n';
        }

        fileSystem_.addDirectories(paths_.indexFile().parent_path());
        fileSystem_.writeBytes(paths_.indexFile(), text);
    }
}