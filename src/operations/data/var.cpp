#include "json_logic.h"

#include <cmath>
#include <exception>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

using namespace nlohmann;

namespace json_logic
{
    static std::string key_to_string(const json& key);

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

                try
                {
                    const auto index{std::stoi(t)};

                    if (!current.is_array())
                        throw JsonLogicException(__FUNCTION__, "Data object is not an array, but index was provided");

                    if (static_cast<std::size_t>(index) >= current.size())
                        throw JsonLogicException(__FUNCTION__, "Array index out of bounds");

                    current = current[index];
                }
                catch (std::invalid_argument& ex)
                {
                    if (!current.contains(t))
                        throw JsonLogicException(__FUNCTION__, "Data object does not contain specified member " + t);

                    current = current.at(t);
                }
                catch (std::exception& ex)
                {
                    throw JsonLogicException(ex.what());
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
            index << std::fixed << std::setprecision(0) << key.get<double>();

            return index.str();
        }

        if (key.is_number()) return key.dump();

        throw JsonLogicException(__FUNCTION__, "The key must be a string or a number");
    }
}
