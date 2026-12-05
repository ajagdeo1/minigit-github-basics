#include "CommandLineApp.hpp"
#include "MiniGitRepository.hpp"
#include <stdexcept>

namespace minigit {
    CommandLineApp::CommandLineApp(const std::filesystem::path& projectRoot): projectRoot_(projectRoot) {
    }

    int CommandLineApp::run(const std::vector<std::string>& arguments,
                        std::ostream& out,
                        std::ostream& err) 
    {
        try {
        MiniGitRepository repository(projectRoot_);

        if (arguments.size() == 1 && arguments[0] == "init") {
            repository.initialize();
            return 0;
        }

        if (arguments.size() == 2 && arguments[0] == "add") {
            repository.addFile(arguments[1]);
            return 0;
        }

        err << "Error: invalid command\n";
        return 1;
        }
        catch (const std::exception& e) {
        err << "Error: " << e.what() << '\n';
        return 1;
        }
    }
}

