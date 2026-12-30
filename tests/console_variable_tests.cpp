#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include "ship/config/ConsoleVariable.h"

// ============================================================
// ConsoleVariable::LoadFromPath — the CVars block of the settings file
// ============================================================

namespace {
class LoadableConsoleVariable : public Ship::ConsoleVariable {
  public:
    using ConsoleVariable::LoadFromPath;
};

Color_RGBA8 LoadColor(LoadableConsoleVariable& variables, const char* path) {
    return variables.GetColor(path, Color_RGBA8{ 0, 0, 0, 0 });
}

void LoadJson(LoadableConsoleVariable& variables, const char* json) {
    nlohmann::json parsed = nlohmann::json::parse(json);
    variables.LoadFromPath("", parsed.items());
}
} // namespace

TEST(ConsoleVariableLoadFromPath, ObjectBlockLoadsItsKeys) {
    LoadableConsoleVariable variables;

    LoadJson(variables, R"({"gRemix": {"Toggle": {"57": 2}}})");

    EXPECT_EQ(variables.GetInteger("gRemix.Toggle.57", -1), 2);
    EXPECT_EQ(variables.GetInteger("gRemix.Toggle.0", -1), -1);
}

// nlohmann's unflatten writes a block of numeric keys as an array once key "0" exists: every Remix toggle was
// lost on the next launch while this case was skipped (BattleShip-remix issue #40).
TEST(ConsoleVariableLoadFromPath, ArrayBlockLoadsItsIndices) {
    LoadableConsoleVariable variables;

    LoadJson(variables, R"({"gRemix": {"Toggle": [1, null, 3]}})");

    EXPECT_EQ(variables.GetInteger("gRemix.Toggle.0", -1), 1);
    EXPECT_EQ(variables.GetInteger("gRemix.Toggle.1", -1), -1);
    EXPECT_EQ(variables.GetInteger("gRemix.Toggle.2", -1), 3);
}

TEST(ConsoleVariableLoadFromPath, ArrayInsideABlockLoadsLikeAnObject) {
    LoadableConsoleVariable variables;

    LoadJson(variables, R"({"a": {"b": [{"c": 7, "s": "x", "f": 1.5}, {"Type": "RGBA", "R": 1, "G": 2, "B": 3, "A": 4}]}})");

    EXPECT_EQ(variables.GetInteger("a.b.0.c", -1), 7);
    EXPECT_STREQ(variables.GetString("a.b.0.s", ""), "x");
    EXPECT_FLOAT_EQ(variables.GetFloat("a.b.0.f", 0.0f), 1.5f);
    Color_RGBA8 color = LoadColor(variables, "a.b.1");
    EXPECT_EQ(color.r, 1);
    EXPECT_EQ(color.g, 2);
    EXPECT_EQ(color.b, 3);
    EXPECT_EQ(color.a, 4);
}
