#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include "editor/CaverEditorSession.h"

#if defined(RUBY_HAS_QT6) && RUBY_HAS_QT6
#include <QApplication>
#include "studio/widgets/RubyMainWindow.h"
#endif

#define RUBY_NEO_VERSION "1.0.0-dev"
#define RUBY_NEO_IDENTIFIER "in.aevora.neo"
#define RUBY_NEO_NAME "Ruby GX (RubyNeo)"

void PrintUsage(const char* progName) {
    std::cout << RUBY_NEO_NAME << " - " << RUBY_NEO_IDENTIFIER << " (v" << RUBY_NEO_VERSION << ")\n"
              << "Aevora Labs Studio for CaverEngine & Swordigo Creation Suite\n\n"
              << "Usage:\n"
              << "  " << progName << " [OPTIONS] [PROJECT_DIR | SCENE_FILE]\n\n"
              << "Options:\n"
              << "  --studio              Launch full Ruby Studio IDE (default)\n"
              << "  --code-edit <FILE>    Launch lightweight GPUI code/shader editor subprocess\n"
              << "  --line <NUM>          Target line for code editor (use with --code-edit)\n"
              << "  --col <NUM>           Target column for code editor (use with --code-edit)\n"
              << "  --project <DIR>       Root directory of the project\n"
              << "  --headless            Run in headless mode (for CLI asset baking/tests)\n"
              << "  --version, -v         Display version information\n"
              << "  --help, -h            Show this help message\n";
}

int main(int argc, char* argv[]) {
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }

    bool modeCodeEdit = false;
    bool headless = false;
    std::string codeEditTarget;
    std::string projectRoot = ".";
    int targetLine = 1;
    int targetCol = 1;

    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--help" || args[i] == "-h") {
            PrintUsage(argv[0]);
            return 0;
        } else if (args[i] == "--version" || args[i] == "-v") {
            std::cout << RUBY_NEO_NAME << " " << RUBY_NEO_VERSION << " (" << RUBY_NEO_IDENTIFIER << ")\n"
                      << "Copyright (c) Quantum Creeper / Aevora Labs.\n";
            return 0;
        } else if (args[i] == "--code-edit") {
            modeCodeEdit = true;
            if (i + 1 < args.size() && args[i + 1][0] != '-') {
                codeEditTarget = args[++i];
            }
        } else if (args[i] == "--line" && i + 1 < args.size()) {
            targetLine = std::stoi(args[++i]);
        } else if (args[i] == "--col" && i + 1 < args.size()) {
            targetCol = std::stoi(args[++i]);
        } else if (args[i] == "--project" && i + 1 < args.size()) {
            projectRoot = args[++i];
        } else if (args[i] == "--headless") {
            headless = true;
        }
    }

    if (modeCodeEdit) {
        std::cout << "[RubyNeo] Launching CodeEdit mode (GPUI) for: "
                  << (codeEditTarget.empty() ? "(empty buffer)" : codeEditTarget)
                  << " [Line " << targetLine << ", Col " << targetCol << "]\n";
        return 0;
    }

    std::cout << "[RubyNeo] Initializing Ruby Studio Chassis...\n";
    std::cout << "[RubyNeo] Project Root: " << projectRoot << "\n";
#if defined(AEVORA_HAS_RECAVER) && AEVORA_HAS_RECAVER
    std::cout << "[RubyNeo] Native CaverEngine Core: ENABLED (In-Process 120Hz+ Viewport)\n";
#else
    std::cout << "[RubyNeo] Native CaverEngine Core: STANDALONE MODE (Using Fallback Mock)\n";
#endif

    if (headless) {
        std::cout << "[RubyNeo] Running in headless mode. Exiting successfully.\n";
        return 0;
    }

#if defined(RUBY_HAS_QT6) && RUBY_HAS_QT6
    QApplication app(argc, argv);
    RubyEditor::RubyMainWindow mainWindow;
    mainWindow.show();
    return app.exec();
#else
    return 0;
#endif
}
