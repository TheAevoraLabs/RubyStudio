#include "tools/gltf_glb.h"
#include "tools/pod_loader.h"

#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    if (argc != 3)
        return 1;
    std::ifstream source(argv[1], std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(source)), {});
    const auto model = av::pod_parse(bytes.data(), bytes.size());
    std::string error;
    if (model.nodes.empty() || !av::gltf_export_glb(model, {}, argv[2], &error, true, true)) {
        std::cerr << error << '\n';
        return 1;
    }
    std::cout << model.fps << '\n';
}
