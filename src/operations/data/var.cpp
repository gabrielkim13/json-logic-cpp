#include "json_logic.h"

#include <charconv>
#include <cmath>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

using namespace nlohmann;

namespace json_logic
{
    static std::string key_to_string(const json& key);
    static std::optional<std::size_t> parse_index(const std::string& token);

    json JsonLogic::operation_data_var(const json& values, const json& data) const
    {
        json current = data;

        if (values.empty() || values.size() > 2)
			throw JsonLogicException(
				__FUNCTION__,
				"Expected 1 or 2 arguments, but received " + std::to_string(values.size())
			);

        // The key can come from other logic, like {"var": {"if": [...]}}.
        const auto key = key_to_string(Apply(values.front(), data));

        if (key.empty()) return current;

        std::stringstream key_stream{key};
        std::string token{};
        std::vector<std::string> tokens{};

        while (std::getline(key_stream, token, '.')) tokens.push_back(token);

        try
        {
            for (const auto& t: tokens)
            {
                if (t.empty()) return current;

                // Only arrays have indexes. In an object "2" and "2nd" are member names.
                if (current.is_array())
                {
                    const auto index = parse_index(t);

                    if (!index)
                        throw JsonLogicException(__FUNCTION__, "Invalid array index " + t);

                    if (*index >= current.size())
                        throw JsonLogicException(__FUNCTION__, "Array index out of bounds");

                    current = current[*index];
                }
                else
                {
                    if (!current.contains(t))
                        throw JsonLogicException(__FUNCTION__, "Data object does not contain specified member " + t);

                    current = current.at(t);
                }
            }
        }
        catch (...)
        {
            if (values.size() == 2) return Apply(values[1], data);

            throw;
        }

        return current;
    }

    static std::string key_to_string(const json& key)
    {
        // {"var": null} is the whole data object, same as {"var": ""}
        if (key.is_null()) return "";

        if (key.is_string()) return key.get<std::string>();

        // Arithmetic operations return doubles, and dump() writes 2.0 as "2.0".
        // The index is "2".
        if (key.is_number_float() && std::trunc(key.get<double>()) == key.get<double>())
        {
            std::stringstream index{};
            // "+ 0.0" turns -0.0 into 0.0, so the index is "0" and not "-0".
            index << std::fixed << std::setprecision(0) << key.get<double>() + 0.0;

            return index.str();
        }

        if (key.is_number()) return key.dump();

        throw JsonLogicException(__FUNCTION__, "The key must be a string or a number");
    }

    // Accepts only plain indexes like "0" or "12", not "1st", "+1" or "01".
    static std::optional<std::size_t> parse_index(const std::string& token)
    {
        std::size_t index{};
        const auto result = std::from_chars(token.data(), token.data() + token.size(), index);

        if (result.ec != std::errc{} || std::to_string(index) != token) return std::nullopt;

        return index;
    }
}
