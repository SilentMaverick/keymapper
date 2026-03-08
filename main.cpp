#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

struct Rule {
    int fromKeycode{};
    std::string toKeysym;
};

class KeyMapper {
public:
    KeyMapper() {
        const char* home = std::getenv("HOME");
        if (!home) {
            throw std::runtime_error("HOME environment variable is not set.");
        }

        dataDir_ = fs::path(home) / ".keymapper";
        rulesFile_ = dataDir_ / "rules.conf";
        backupFile_ = dataDir_ / "original.xmodmap";

        fs::create_directories(dataDir_);
    }

    bool backupCurrentMap() const {
        return runShell("xmodmap -pke > '" + backupFile_.string() + "'");
    }

    bool restoreBackup() const {
        if (!fs::exists(backupFile_)) {
            std::cerr << "Backup file does not exist: " << backupFile_ << "\n";
            return false;
        }

        return runShell("xmodmap '" + backupFile_.string() + "'");
    }

    bool setRule(int fromKeycode, const std::string& toKeysym) {
        auto rules = loadRules();

        bool updated = false;
        for (auto& rule : rules) {
            if (rule.fromKeycode == fromKeycode) {
                rule.toKeysym = toKeysym;
                updated = true;
                break;
            }
        }

        if (!updated) {
            rules.push_back({fromKeycode, toKeysym});
        }

        return saveRules(rules);
    }

    bool removeRule(int fromKeycode) {
        auto rules = loadRules();
        std::vector<Rule> filtered;
        filtered.reserve(rules.size());

        for (const auto& rule : rules) {
            if (rule.fromKeycode != fromKeycode) {
                filtered.push_back(rule);
            }
        }

        return saveRules(filtered);
    }

    bool applyRules() const {
        auto rules = loadRules();
        bool ok = true;

        for (const auto& rule : rules) {
            std::ostringstream cmd;
            cmd << "xmodmap -e \"keycode " << rule.fromKeycode << " = " << rule.toKeysym << "\"";
            if (!runShell(cmd.str())) {
                ok = false;
            }
        }

        return ok;
    }

    void listRules() const {
        auto rules = loadRules();
        if (rules.empty()) {
            std::cout << "No saved key remapping rules.\n";
            return;
        }

        std::cout << "Saved key remapping rules:\n";
        for (const auto& rule : rules) {
            std::cout << "  keycode " << rule.fromKeycode << " -> " << rule.toKeysym << "\n";
        }
    }

    void printPaths() const {
        std::cout << "Data directory: " << dataDir_ << "\n";
        std::cout << "Rules file: " << rulesFile_ << "\n";
        std::cout << "Backup file: " << backupFile_ << "\n";
    }

private:
    fs::path dataDir_;
    fs::path rulesFile_;
    fs::path backupFile_;

    static bool runShell(const std::string& command) {
        int rc = std::system(command.c_str());
        if (rc != 0) {
            std::cerr << "Command failed: " << command << "\n";
            return false;
        }
        return true;
    }

    std::vector<Rule> loadRules() const {
        std::vector<Rule> rules;

        if (!fs::exists(rulesFile_)) {
            return rules;
        }

        std::ifstream in(rulesFile_);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') {
                continue;
            }

            std::istringstream iss(line);
            Rule rule;
            if (!(iss >> rule.fromKeycode >> rule.toKeysym)) {
                continue;
            }
            rules.push_back(rule);
        }

        return rules;
    }

    bool saveRules(const std::vector<Rule>& rules) const {
        std::ofstream out(rulesFile_, std::ios::trunc);
        if (!out) {
            std::cerr << "Could not write rules file: " << rulesFile_ << "\n";
            return false;
        }

        out << "# from_keycode to_keysym\n";
        for (const auto& rule : rules) {
            out << rule.fromKeycode << ' ' << rule.toKeysym << '\n';
        }

        return true;
    }
};

void printUsage(const char* argv0) {
    std::cout
        << "Usage:\n"
        << "  " << argv0 << " paths\n"
        << "  " << argv0 << " backup\n"
        << "  " << argv0 << " restore\n"
        << "  " << argv0 << " set <from_keycode> <to_keysym>\n"
        << "  " << argv0 << " remove <from_keycode>\n"
        << "  " << argv0 << " list\n"
        << "  " << argv0 << " apply\n\n"
        << "Examples:\n"
        << "  " << argv0 << " backup\n"
        << "  " << argv0 << " set 66 Escape\n"
        << "  " << argv0 << " apply\n"
        << "  " << argv0 << " restore\n\n"
        << "Notes:\n"
        << "  - This tool currently relies on xmodmap (Linux/X11).\n"
        << "  - Keycodes and keysyms can be inspected with: xmodmap -pke\n";
}

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            printUsage(argv[0]);
            return 1;
        }

        KeyMapper mapper;
        std::string cmd = argv[1];

        if (cmd == "paths") {
            mapper.printPaths();
            return 0;
        }

        if (cmd == "backup") {
            return mapper.backupCurrentMap() ? 0 : 2;
        }

        if (cmd == "restore") {
            return mapper.restoreBackup() ? 0 : 2;
        }

        if (cmd == "set") {
            if (argc != 4) {
                printUsage(argv[0]);
                return 1;
            }

            int fromKeycode = std::stoi(argv[2]);
            std::string toKeysym = argv[3];
            return mapper.setRule(fromKeycode, toKeysym) ? 0 : 2;
        }

        if (cmd == "remove") {
            if (argc != 3) {
                printUsage(argv[0]);
                return 1;
            }

            int fromKeycode = std::stoi(argv[2]);
            return mapper.removeRule(fromKeycode) ? 0 : 2;
        }

        if (cmd == "list") {
            mapper.listRules();
            return 0;
        }

        if (cmd == "apply") {
            return mapper.applyRules() ? 0 : 2;
        }

        printUsage(argv[0]);
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 2;
    }
}
