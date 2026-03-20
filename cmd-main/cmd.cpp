#include <iostream>
#include <vector>
#include <sstream>
#include <filesystem>
#include <fstream>
#include <optional>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

namespace Color {
    constexpr const char* RESET = "\033[0m";
    constexpr const char* BLACK = "\033[30m";
    constexpr const char* RED = "\033[31m";
    constexpr const char* GREEN = "\033[32m";
    constexpr const char* YELLOW = "\033[33m";
    constexpr const char* BLUE = "\033[34m";
    constexpr const char* PURPLE = "\033[35m";
    constexpr const char* CYAN = "\033[36m";
    constexpr const char* WHITE = "\033[37m";
    constexpr const char* BOLD = "\033[1m";

    constexpr const char* BG_BLACK = "\033[40m";
    constexpr const char* BG_RED = "\033[41m";
    constexpr const char* BG_GREEN = "\033[42m";
    constexpr const char* BG_BLUE = "\033[44m";
}

enum class Command {
    HELP,
    PWD,
    EXIT,
    CD,
    MD,
    MF,
    READF,
    DEL,
    SEEDIR,
    UNKNOWN
};

class CommandParser {
public:
    static std::vector<std::string> tokenize(const std::string& input) {
        std::vector<std::string> tokens;
        std::string token;
        std::istringstream stream(input);

        while (stream >> token) {
            tokens.push_back(token);
        }

        return tokens;
    }

    static Command toCommand(const std::string& cmdStr) {
        static const std::unordered_map<std::string, Command> commandMap = {
            {"help", Command::HELP},
            {"pwd", Command::PWD},
            {"exit", Command::EXIT},
            {"cd", Command::CD},
            {"md", Command::MD},
            {"del", Command::DEL},
            {"mf", Command::MF},
            {"readf", Command::READF},
            {"seedir", Command::SEEDIR}
        };

        auto it = commandMap.find(cmdStr);
        return (it != commandMap.end()) ? it->second : Command::UNKNOWN;
    }
};

class FileManager {
private:
    fs::path m_currentPath;

    void printError(const std::string& message) const {
        std::cout << Color::BOLD << Color::RED << message << Color::RESET << std::endl;
    }

    void printSuccess(const std::string& message) const {
        std::cout << Color::BOLD << Color::GREEN << message << Color::RESET << std::endl;
    }

    void printInfo(const std::string& message) const {
        std::cout << Color::CYAN << message << Color::RESET << std::endl;
    }

    bool validateSingleArgument(const std::vector<std::string>& args, const std::string& entityType) {
        if (args.size() < 2) {
            printError("Please specify " + entityType + " name");
            return false;
        }
        if (args.size() > 2) {
            printError("Invalid " + entityType + " name");
            return false;
        }
        return true;
    }

public:
    FileManager() : m_currentPath(fs::current_path()) {}

    void displayWelcome() const {
        std::cout << Color::BOLD << Color::WHITE
            << "=================\n"
            << "FILE MANAGER\n"
            << "---RUNNING---\n"
            << "=================\n\n"
            << Color::RESET;
    }

    void displayHelp() const {
        std::cout << "Available commands:\n";
        std::cout << "help  - Show this help message\n";
        std::cout << "exit  - Exit the program\n";
        std::cout << "pwd   - Show current directory\n";
        std::cout << "cd [name] - Change directory\n";
        std::cout << "md [name] - Create directory\n";
        std::cout << "del [name] - Delete file or directory\n";
        std::cout << "mf [name] - Create file\n";
        std::cout << "readf [name] - Read file contents\n";
        std::cout << "seedir - Show current directory contents\n";
    }

    void showCurrentPath() const {
        printInfo(m_currentPath.string());
    }

    void changeDirectory(const std::string& target) {
        if (target == "..") {
            m_currentPath = m_currentPath.parent_path();
            if (m_currentPath.empty()) {
                m_currentPath = fs::path("/");
            }
        }
        else {
            fs::path newPath = m_currentPath / target;
            if (fs::exists(newPath) && fs::is_directory(newPath)) {
                m_currentPath = fs::canonical(newPath);
            }
            else {
                printError("Directory '" + target + "' not found");
            }
        }
    }

    void listDirectory() const {
        try {
            for (const auto& entry : fs::directory_iterator(m_currentPath)) {
                if (entry.is_directory()) {
                    std::cout << Color::BOLD << Color::GREEN << "[DIR]  ";
                }
                else {
                    std::cout << Color::GREEN << "[FILE] ";
                }
                std::cout << entry.path().filename().string() << Color::RESET << "\n";
            }
        }
        catch (const fs::filesystem_error& e) {
            printError("Failed to read directory: " + std::string(e.what()));
        }
    }

    void deleteItem(const std::string& name) {
        fs::path targetPath = m_currentPath / name;

        try {
            if (fs::exists(targetPath)) {
                fs::remove_all(targetPath);
                printSuccess("Successfully deleted: " + name);
            }
            else {
                printError("Item not found: " + name);
            }
        }
        catch (const fs::filesystem_error& e) {
            printError("Failed to delete: " + std::string(e.what()));
        }
    }

    void readFile(const std::string& filename) {
        fs::path filePath = m_currentPath / filename;
        std::ifstream file(filePath);

        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                std::cout << Color::BOLD << Color::WHITE << line << "\n";
            }
            file.close();
        }
        else {
            printError("Unable to open file: " + filename);
        }
    }

    void createFile(const std::string& filename) {
        fs::path filePath = m_currentPath / filename;
        std::ofstream file(filePath);

        if (file) {
            printSuccess("File created successfully: " + filename);
        }
        else {
            printError("Failed to create file: " + filename);
        }
    }

    void createDirectory(const std::string& dirname) {
        fs::path dirPath = m_currentPath / dirname;

        try {
            if (fs::create_directory(dirPath)) {
                printSuccess("Directory created successfully: " + dirname);
            }
            else {
                printError("Failed to create directory (may already exist): " + dirname);
            }
        }
        catch (const fs::filesystem_error& e) {
            printError("Failed to create directory: " + std::string(e.what()));
        }
    }

    void processCommand(const std::vector<std::string>& tokens) {
        if (tokens.empty()) return;

        Command cmd = CommandParser::toCommand(tokens[0]);

        switch (cmd) {
        case Command::PWD:
            showCurrentPath();
            break;

        case Command::EXIT:
            std::cout << Color::YELLOW << "Goodbye!" << Color::RESET << std::endl;
            std::exit(0);
            break;

        case Command::HELP:
            displayHelp();
            break;

        case Command::CD:
            if (validateSingleArgument(tokens, "directory")) {
                changeDirectory(tokens[1]);
            }
            break;

        case Command::SEEDIR:
            listDirectory();
            break;

        case Command::DEL:
            if (validateSingleArgument(tokens, "file/directory")) {
                deleteItem(tokens[1]);
            }
            break;

        case Command::READF:
            if (validateSingleArgument(tokens, "file")) {
                readFile(tokens[1]);
            }
            break;

        case Command::MF:
            if (validateSingleArgument(tokens, "file")) {
                createFile(tokens[1]);
            }
            break;

        case Command::MD:
            if (validateSingleArgument(tokens, "directory")) {
                createDirectory(tokens[1]);
            }
            break;

        case Command::UNKNOWN:
        default:
            printError("Unknown command: " + tokens[0]);
            std::cout << Color::WHITE << "Type 'help' for available commands\n" << Color::RESET;
            break;
        }
    }
};

int main() {
    system("chcp 1251 > nul");

    FileManager manager;
    manager.displayWelcome();

    std::string input;

    while (true) {
        std::cout << "\n" << Color::BOLD << Color::WHITE << ":" << Color::RESET;
        std::getline(std::cin, input);

        if (input.empty()) continue;

        std::vector<std::string> tokens = CommandParser::tokenize(input);
        manager.processCommand(tokens);
    }

    return 0;
}