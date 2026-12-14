#include "json_logic.h"

#include <string>
#include <unordered_set>
#include <vector>

#include "nlohmann/json.hpp"

using namespace nlohmann;

namespace json_logic
{
    json JsonLogic::operation_data_missing_some(const json& values, const json& data) const
    {
        if (values.size() != 2)
            throw JsonLogicException(
				__FUNCTION__,
                "Expected 2 arguments, but received " + std::to_string(values.size())
            );

        const auto minimum_required_found_keys = Apply(values[0], data);
        const auto search_values = Apply(values[1], data);

        if (!search_values.is_array())
            throw JsonLogicException(__FUNCTION__, "Second argument must be an array");

        std::vector<std::string> missing_keys{};
        std::unordered_set<std::string> found_keys{};
        std::unordered_set<std::string> seen_missing{};

        for (const auto& value : search_values)
        {
            if (!value.is_string()) continue;

            const std::string key{value};

            // Quando o var não encontra algum membro e não tem um valor padrão, ele lança uma exceção.
            try
            {
                const auto logic = json{{"var", json{key}}};

                Apply(logic, data);

                found_keys.insert(key);
            }
            catch (...)
            {
                const auto [_, inserted] = seen_missing.insert(key);
                if (inserted)
                {
                    missing_keys.push_back(key);
                }
            }
        }

        if (found_keys.size() >= minimum_required_found_keys)
            return json::array();

        return missing_keys;
    }
}
