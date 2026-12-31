#include "vz/scene_plan.hpp"
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "Usage: vz-scene-validate PLAN.json\n";
        return 2;
    }
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) {
        std::cerr << "Cannot open input plan.\n";
        return 2;
    }
    const std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    vz::ScenePlan plan;
    std::string error;
    if (!vz::parseScenePlan(source, &plan, &error)) {
        std::cerr << "Invalid Scene Plan: " << error << "\n";
        return 1;
    }
    std::cout << "Valid Scene Plan: style=" << plan.style_id << ", scenes=" << plan.scenes.size() << "\n";
    return 0;
}
