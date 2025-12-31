#include <iostream>
#include <string>
#include <cstring>
#include <memory>
#include "lua_interface.h"
#include "image_view.h"
#include "tensor_view.h"
#include "result_builder.h"

void print_help() {
    std::cout << R"(
Usage: test_basic PREPROC.lua POST.lua [OPTIONS]

Arguments:
  PREPROC.lua    预处理脚本路径
  POST.lua       后处理脚本路径

Options:
  --help, -h     显示帮助信息
  --verbose, -v  输出详细信息

Examples:
  test_basic preprocess.lua post.lua
  test_basic preprocess.lua post.lua --verbose
)";
}

int main(int argc, char* argv[]) {
    std::string preprocess_script;
    std::string post_script;
    bool verbose = false;

    int i = 1;
    while (i < argc) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_help();
            return 0;
        } else if (strcmp(argv[i], "--verbose") == 0 || strcmp(argv[i], "-v") == 0) {
            verbose = true;
            i++;
        } else if (argv[i][0] != '-' && preprocess_script.empty()) {
            preprocess_script = argv[i];
            i++;
        } else if (!preprocess_script.empty() && post_script.empty()) {
            post_script = argv[i];
            i++;
        } else {
            std::cerr << "Unknown argument: " << argv[i] << std::endl;
            print_help();
            return 1;
        }
    }

    if (preprocess_script.empty() || post_script.empty()) {
        std::cerr << "Missing required arguments" << std::endl;
        print_help();
        return 1;
    }

    if (verbose) {
        std::cout << "=== Lua Binding Functional Test ===" << std::endl;
        std::cout << "Preprocess script: " << preprocess_script << std::endl;
        std::cout << "Postprocess script: " << post_script << std::endl;
    }

    LuaInterface lua;
    if (!lua.initialize()) {
        std::cerr << "Failed to initialize Lua interface" << std::endl;
        return 1;
    }

    if (verbose) {
        std::cout << "[OK] Lua VM initialized" << std::endl;
    }

    std::cout << "Test: Load preprocess script..." << std::endl;

    if (!lua.loadScript(preprocess_script, LuaInterface::ScriptType::PREPROCESS)) {
        std::cerr << "Failed to load preprocess script: " << lua.getLastError() << std::endl;
        return 1;
    }

    if (verbose) {
        std::cout << "[OK] Preprocess script loaded" << std::endl;
    }

    uint8_t dummy_data[640 * 480 * 3] = {0};
    ImageView dummy_image(dummy_data, 640, 480, 3, ImageFormat::RGB);

    std::cout << "Test: Execute preprocess..." << std::endl;

    auto tensor = lua.callPreprocess(&dummy_image);
    if (!tensor) {
        std::cerr << "Preprocess call failed: " << lua.getLastError() << std::endl;
        return 1;
    }

    if (verbose) {
        std::cout << "[OK] Preprocess completed, output shape: ";
        auto shape = tensor->shape();
        for (int j = 0; j < 4; j++) {
            if (shape[j] > 0) std::cout << shape[j] << (j < 3 ? "x" : "");
        }
        std::cout << std::endl;
    }

    std::cout << "Test: Load postprocess script..." << std::endl;

    if (!lua.loadScript(post_script, LuaInterface::ScriptType::POSTPROCESS)) {
        std::cerr << "Failed to load postprocess script: " << lua.getLastError() << std::endl;
        return 1;
    }

    if (verbose) {
        std::cout << "[OK] Postprocess script loaded" << std::endl;
    }

    ResultBuilder result_builder;

    std::cout << "Test: Execute postprocess..." << std::endl;

    int postprocess_ok = lua.callPostprocess(tensor.get(), &result_builder);
    if (postprocess_ok != 0) {
        std::cerr << "Postprocess call failed: " << lua.getLastError() << std::endl;
        return 1;
    }

    if (verbose) {
        std::cout << "[OK] Postprocess completed, detected " << result_builder.get_count() << " objects" << std::endl;
    }

    std::cout << "=== Test PASSED ===" << std::endl;

    return 0;
}
