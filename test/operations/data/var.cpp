#include "gtest/gtest.h"

#include "nlohmann/json.hpp"

#include "fixture.h"

using namespace nlohmann;

class OperationDataVar : public JsonLogicTest
{
};

TEST_F(OperationDataVar, SimpleMemberAccessNumber)
{
    const auto logic = R"(
		{
			"var": ["foo"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": 42
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result, 42);
}

TEST_F(OperationDataVar, SimpleMemberAccessString)
{
    const auto logic = R"(
		{
			"var": ["foo"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": "bar"
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result, "bar");
}

TEST_F(OperationDataVar, SimpleMemberAccessObject)
{
    const auto logic = R"(
		{
			"var": ["foo"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": {
				"key": "value"
			}
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result.at("key"), "value");
}

TEST_F(OperationDataVar, SimpleMemberAccessArray)
{
    const auto logic = R"(
		{
			"var": ["foo"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": [1, 2, 3]
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result[0], 1);
    EXPECT_EQ(result[1], 2);
    EXPECT_EQ(result[2], 3);
}

TEST_F(OperationDataVar, SimpleMemberAccessNestedOperationOrTrue)
{
    const auto logic = R"(
		{
			"or": [
				{ "var": ["foo"] },
				{ "var": ["bar"] }
			]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": true,
			"bar": false
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_TRUE(result);
}

TEST_F(OperationDataVar, SimpleMemberAccessNestedOperationOrFalse)
{
    const auto logic = R"(
		{
			"or": [
				{ "var": ["foo"] },
				{ "var": ["bar"] }
			]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": false,
			"bar": false
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_FALSE(result);
}

TEST_F(OperationDataVar, NestedMemberAccessObject)
{
    const auto logic = R"(
		{
			"var": ["foo.bar.baz"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": {
				"bar": {
					"baz": 42
				}
			}
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result, 42);
}

TEST_F(OperationDataVar, NestedMemberAccessArray)
{
    const auto logic = R"(
		{
			"var": ["foo.1.bar.baz"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": [
				{ "bar": { "baz": 1 } },
				{ "bar": { "baz": 2 } },
				{ "bar": { "baz": 3 } }
			]
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result, 2);
}

TEST_F(OperationDataVar, ThrowExceptionWhenMemberNotFound)
{
    const auto logic = R"(
		{
			"var": ["foo.1.xyz"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": [
				{ "bar": 1 },
				{ "bar": 2 },
				{ "bar": 3 }
			]
		}
	)"_json;

    EXPECT_THROW({ json_logic_->Apply(logic, data); }, JsonLogicException);
}

TEST_F(OperationDataVar, ThrowExceptionWhenArrayIndexNotFound)
{
    const auto logic = R"(
		{
			"var": ["foo.3.bar"]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": [
				{ "bar": 1 },
				{ "bar": 2 },
				{ "bar": 3 }
			]
		}
	)"_json;

    EXPECT_THROW({ json_logic_->Apply(logic, data); }, JsonLogicException);
}

TEST_F(OperationDataVar, DefaultValueWhenMemberNotFound)
{
    const auto logic = R"(
		{
			"var": ["foo.1.xyz", 42]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": [
				{ "bar": 1 },
				{ "bar": 2 },
				{ "bar": 3 }
			]
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result, 42);
}

TEST_F(OperationDataVar, DefaultValueWhenArrayIndexNotFound)
{
    const auto logic = R"(
		{
			"var": ["foo.3.bar", 42]
		}
	)"_json;

    const auto data = R"(
		{
			"foo": [
				{ "bar": 1 },
				{ "bar": 2 },
				{ "bar": 3 }
			]
		}
	)"_json;

    const auto result = json_logic_->Apply(logic, data);

    EXPECT_EQ(result, 42);
}

TEST_F(OperationDataVar, NumberKey)
{
    const auto data = R"(["apple", "banana", "carrot"])"_json;

    EXPECT_EQ(json_logic_->Apply(R"({ "var": 1 })"_json, data), "banana");
    EXPECT_EQ(json_logic_->Apply(R"({ "var": [2] })"_json, data), "carrot");
    EXPECT_EQ(json_logic_->Apply(R"({ "var": [3, "none"] })"_json, data), "none");
    EXPECT_THROW({ json_logic_->Apply(R"({ "var": 3 })"_json, data); }, JsonLogicException);
}

TEST_F(OperationDataVar, KeyFromLogic)
{
    const auto logic = R"(
		{
			"var": [
				{ "if": [{ "<": [{ "var": "temp" }, 110] }, "pie.filling", "pie.eta"] }
			]
		}
	)"_json;

    EXPECT_EQ(
        json_logic_->Apply(logic, R"({ "temp": 100, "pie": { "filling": "apple", "eta": "60s" } })"_json),
        "apple"
    );
    EXPECT_EQ(
        json_logic_->Apply(logic, R"({ "temp": 120, "pie": { "filling": "apple", "eta": "60s" } })"_json),
        "60s"
    );
}

TEST_F(OperationDataVar, IndexFromArithmetic)
{
    const auto data = R"(["apple", "banana", "carrot"])"_json;

    EXPECT_EQ(json_logic_->Apply(R"({ "var": { "+": [1, 1] } })"_json, data), "carrot");
}

TEST_F(OperationDataVar, NullKeyIsWholeData)
{
    EXPECT_EQ(json_logic_->Apply(R"({ "var": null })"_json, 1), 1);
}

TEST_F(OperationDataVar, ThrowExceptionWhenKeyIsNotStringOrNumber)
{
    EXPECT_THROW({ json_logic_->Apply(R"({ "var": true })"_json); }, JsonLogicException);
    EXPECT_THROW({ json_logic_->Apply(R"({ "var": [["foo"]] })"_json); }, JsonLogicException);
}

TEST_F(OperationDataVar, MemberNameStartsWithDigit)
{
    const auto data = R"({ "2nd": "b", "a": { "1st": "c" } })"_json;

    EXPECT_EQ(json_logic_->Apply(R"({ "var": "2nd" })"_json, data), "b");
    EXPECT_EQ(json_logic_->Apply(R"({ "var": "a.1st" })"_json, data), "c");
}

TEST_F(OperationDataVar, MemberNameIsNumber)
{
    const auto data = R"({ "2": "x", "users": { "20261231235959": { "name": "Ann" } } })"_json;

    EXPECT_EQ(json_logic_->Apply(R"({ "var": "2" })"_json, data), "x");
    EXPECT_EQ(json_logic_->Apply(R"({ "var": 2 })"_json, data), "x");
    EXPECT_EQ(json_logic_->Apply(R"({ "var": "users.20261231235959.name" })"_json, data), "Ann");
    EXPECT_THROW({ json_logic_->Apply(R"({ "var": "3" })"_json, data); }, JsonLogicException);
}

TEST_F(OperationDataVar, ArrayIndexMustBePlainNumber)
{
    const auto data = R"(["apple", "banana", "carrot"])"_json;

    for (const auto* key : {"1st", "1 ", " 1", "+1", "01", "-1", "99999999999999999999999"})
    {
        EXPECT_EQ(json_logic_->Apply({{"var", {key, "none"}}}, data), "none") << key;
    }
}

TEST_F(OperationDataVar, NegativeZeroIndex)
{
    const auto data = R"(["apple", "banana", "carrot"])"_json;

    EXPECT_EQ(json_logic_->Apply(R"({ "var": { "*": [0, -1] } })"_json, data), "apple");
}
