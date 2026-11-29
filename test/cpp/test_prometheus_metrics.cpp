#include "prometheus_metrics_internal.h"

#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

std::string identity(const std::string& value) {
    return value;
}

struct TestCase {
    std::string name;
    std::string existing_labels;
    std::map<std::string, std::string> added_labels;
    std::string expected;
};

} // namespace

int main() {
    const std::vector<TestCase> cases = {
        {"rename conflicting backend label",
         "tier=\"disk\",device=\"ROCm0\",kind=\"dense_weights\"",
         {{"checkpoint", "model.gguf"},
          {"device", "gpu"},
          {"model_name", "Qwen3.8-Flash-Next-Avalon"},
          {"recipe", "llamacpp"},
          {"type", "llm"}},
         "tier=\"disk\",exported_device=\"ROCm0\",kind=\"dense_weights\",checkpoint=\"model.gguf\",device=\"gpu\",model_name=\"Qwen3.8-Flash-Next-Avalon\",recipe=\"llamacpp\",type=\"llm\""},
        {"avoid an existing exported label",
         "device=\"ROCm0\",exported_device=\"backend-value\"",
         {{"device", "gpu"}},
         "exported_exported_device=\"ROCm0\",exported_device=\"backend-value\",device=\"gpu\""},
        {"leave non-conflicting labels intact",
         "zone=\"0\"",
         {{"device", "gpu"}},
         "zone=\"0\",device=\"gpu\""},
    };

    for (const auto& test_case : cases) {
        const auto actual = lemon::prometheus_metrics_internal::append_prometheus_labels(
            test_case.existing_labels, test_case.added_labels, identity);
        if (actual != test_case.expected) {
            std::cerr << test_case.name << " failed\nExpected: " << test_case.expected
                      << "\nActual:   " << actual << '\n';
            return 1;
        }
    }

    return 0;
}
