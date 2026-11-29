#pragma once

#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace lemon::prometheus_metrics_internal {

template <typename EscapeLabelValue>
std::string append_prometheus_labels(const std::string& existing_labels,
                                     const std::map<std::string, std::string>& labels,
                                     EscapeLabelValue escape_label_value) {
    std::vector<std::pair<std::string, std::string>> parsed_labels;
    size_t position = 0;
    while (position < existing_labels.size()) {
        const size_t equals = existing_labels.find('=', position);
        if (equals == std::string::npos || equals == position || equals + 1 >= existing_labels.size() ||
            existing_labels[equals + 1] != '"') {
            break;
        }

        size_t value_end = equals + 2;
        bool escaped = false;
        for (; value_end < existing_labels.size(); ++value_end) {
            const char ch = existing_labels[value_end];
            if (escaped) {
                escaped = false;
            } else if (ch == '\\') {
                escaped = true;
            } else if (ch == '"') {
                break;
            }
        }
        if (value_end == existing_labels.size()) {
            break;
        }

        parsed_labels.emplace_back(existing_labels.substr(position, equals - position),
                                   existing_labels.substr(equals + 1, value_end - equals));
        position = value_end + 1;
        if (position == existing_labels.size()) {
            break;
        }
        if (existing_labels[position] != ',') {
            parsed_labels.clear();
            break;
        }
        ++position;
    }

    const bool parsed_all = existing_labels.empty() ||
                            (!parsed_labels.empty() && position == existing_labels.size());
    std::ostringstream oss;
    bool first = true;
    std::set<std::string> occupied_names;
    for (const auto& [name, value] : parsed_labels) {
        occupied_names.insert(name);
    }
    for (const auto& [name, value] : labels) {
        occupied_names.insert(name);
    }

    if (!parsed_all) {
        if (!existing_labels.empty()) {
            oss << existing_labels;
            first = false;
        }
    } else {
        for (auto& [name, value] : parsed_labels) {
            if (labels.find(name) != labels.end()) {
                std::string exported_name = "exported_" + name;
                while (occupied_names.find(exported_name) != occupied_names.end()) {
                    exported_name = "exported_" + exported_name;
                }
                occupied_names.insert(exported_name);
                name = std::move(exported_name);
            }
            if (!first) {
                oss << ",";
            }
            first = false;
            oss << name << "=" << value;
        }
    }
    for (const auto& [key, value] : labels) {
        if (!first) {
            oss << ",";
        }
        first = false;
        oss << key << "=\"" << escape_label_value(value) << "\"";
    }
    return oss.str();
}

} // namespace lemon::prometheus_metrics_internal
