#include <iostream>
#include <nlohmann/json.hpp>

int main() {
    nlohmann::json j = {{"status", "core ready"}};
        std::cout << j.dump() << "\n";
            return 0;
            }