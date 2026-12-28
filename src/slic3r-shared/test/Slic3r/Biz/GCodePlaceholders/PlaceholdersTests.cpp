#include <catch2/catch_test_macros.hpp>

#include "Slic3r/Biz/GCodePlaceholders/Placeholders.hpp"
#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefsFDM.hpp"

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <typeinfo>
#include <vector>

using namespace Slic3r;
using namespace Slic3r::Biz::GCodePlaceholders;
using Domain::PrinterTechnology;

namespace {

void collect(const Group& group, std::vector<const Placeholder*>& out)
{
    for (const Placeholder& placeholder : group.placeholders) {
        out.push_back(&placeholder);
    }
    for (const Group& subgroup : group.subgroups) {
        collect(subgroup, out);
    }
}

std::vector<const Placeholder*> all_placeholders(const std::vector<Group>& groups)
{
    std::vector<const Placeholder*> result;
    for (const Group& group : groups) {
        collect(group, result);
    }
    return result;
}

const Group* find_group(const std::vector<Group>& groups, GroupId id)
{
    for (const Group& group : groups) {
        if (group.id == id) {
            return &group;
        }
        if (const Group* found = find_group(group.subgroups, id)) {
            return found;
        }
    }
    return nullptr;
}

std::optional<Placeholder> find_in(const Group& group, const std::string& key)
{
    const auto it{std::ranges::find(group.placeholders, key, &Placeholder::key)};
    if (it == group.placeholders.end()) {
        return std::nullopt;
    }
    return *it;
}

std::vector<std::string> keys_of(const Group& group)
{
    std::vector<std::string> keys;
    for (const Placeholder& placeholder : group.placeholders) {
        keys.push_back(placeholder.key);
    }
    return keys;
}

const std::vector<std::string> custom_gcode_keys{
    "start_gcode",          "end_gcode",          "before_layer_gcode",    "layer_gcode",
    "toolchange_gcode",     "between_objects_gcode", "color_change_gcode", "pause_print_gcode",
    "template_custom_gcode", "start_filament_gcode", "end_filament_gcode",
};

} // namespace

TEST_CASE("Specific placeholders match what the G-code generator sets", "[gcode_placeholders]")
{
    // Keys passed as dynamic config to placeholder_parser_process() in libslic3r/GCode.cpp.
    const std::map<std::string, std::set<std::string>> expected{
        {"toolchange_gcode",
         {"previous_extruder", "next_extruder", "toolchange_count", "layer_num", "layer_z", "toolchange_z",
          "max_layer_z"}},
        {"start_filament_gcode", {"layer_num", "layer_z", "max_layer_z", "filament_extruder_id"}},
        {"end_filament_gcode", {"layer_num", "layer_z", "max_layer_z", "filament_extruder_id"}},
        {"end_gcode", {"layer_num", "layer_z", "max_layer_z", "filament_extruder_id"}},
        {"before_layer_gcode", {"layer_num", "layer_z", "max_layer_z"}},
        {"layer_gcode", {"layer_num", "layer_z", "max_layer_z"}},
        {"color_change_gcode", {"color_change_extruder", "color_change_color"}},
        {"pause_print_gcode", {"color_change_extruder"}},
    };

    for (const std::string& gcode_key : custom_gcode_keys) {
        INFO(gcode_key);
        const std::vector<std::string>& keys{specific_placeholder_keys(gcode_key)};
        const std::set<std::string> key_set(keys.begin(), keys.end());
        CHECK(key_set.size() == keys.size());

        const auto it{expected.find(gcode_key)};
        const std::set<std::string> expected_keys{it == expected.end() ? std::set<std::string>{} : it->second};
        CHECK(key_set == expected_keys);

        const std::vector<Group> groups{placeholders_for(gcode_key, PrinterTechnology::FFF)};
        const Group* specific{find_group(groups, GroupId::Specific)};
        if (keys.empty()) {
            CHECK(specific == nullptr);
        } else {
            REQUIRE(specific != nullptr);
            CHECK(keys_of(*specific) == keys);
        }
    }
}

TEST_CASE("Placeholder groups come in a fixed order", "[gcode_placeholders]")
{
    const std::vector<Group> groups{placeholders_for("toolchange_gcode", PrinterTechnology::FFF)};
    std::vector<GroupId> ids;
    for (const Group& group : groups) {
        ids.push_back(group.id);
    }
    CHECK(ids == std::vector<GroupId>{
        GroupId::GlobalSlicingState, GroupId::SlicingState, GroupId::PrintStatistics, GroupId::ObjectsInfo,
        GroupId::Dimensions, GroupId::Timestamps, GroupId::Specific, GroupId::Presets});

    const Group* presets{find_group(groups, GroupId::Presets)};
    REQUIRE(presets != nullptr);
    std::vector<GroupId> preset_ids;
    for (const Group& group : presets->subgroups) {
        preset_ids.push_back(group.id);
    }
    CHECK(preset_ids == std::vector<GroupId>{
        GroupId::PrintSettings, GroupId::MaterialSettings, GroupId::PrinterSettings});
}

TEST_CASE("Every placeholder is unique and described", "[gcode_placeholders]")
{
    for (const PrinterTechnology technology : {PrinterTechnology::FFF, PrinterTechnology::SLA}) {
        for (const std::string& gcode_key : custom_gcode_keys) {
            INFO(gcode_key << (technology == PrinterTechnology::FFF ? " FFF" : " SLA"));
            const std::vector<Group> groups{placeholders_for(gcode_key, technology)};

            // Settings come from the config definitions, where hidden ones have no label.
            std::set<const Placeholder*> settings;
            for (const GroupId id : {GroupId::PrintSettings, GroupId::MaterialSettings, GroupId::PrinterSettings}) {
                const Group* group{find_group(groups, id)};
                REQUIRE(group != nullptr);
                for (const Placeholder& placeholder : group->placeholders) {
                    settings.insert(&placeholder);
                }
            }

            std::set<std::string> seen;
            for (const Placeholder* placeholder : all_placeholders(groups)) {
                INFO(placeholder->key);
                CHECK(seen.insert(placeholder->key).second);
                CHECK_FALSE(placeholder->type_name.empty());
                if (!settings.contains(placeholder)) {
                    CHECK_FALSE(placeholder->label.empty());
                }
            }
        }
    }
}

TEST_CASE("Preset settings come from the config definitions", "[gcode_placeholders]")
{
    SECTION("FFF")
    {
        const std::vector<Group> groups{placeholders_for("start_gcode", PrinterTechnology::FFF)};
        const Group* print{find_group(groups, GroupId::PrintSettings)};
        const Group* material{find_group(groups, GroupId::MaterialSettings)};
        const Group* printer{find_group(groups, GroupId::PrinterSettings)};
        REQUIRE(print != nullptr);
        REQUIRE(material != nullptr);
        REQUIRE(printer != nullptr);

        CHECK(find_in(*print, "layer_height").has_value());

        const std::optional<Placeholder> temperature{find_in(*material, "temperature")};
        REQUIRE(temperature.has_value());
        CHECK(temperature->shape == ValueShape::PerSlot);
        CHECK(temperature->type_name == "integer");

        const std::optional<Placeholder> start_gcode{find_in(*printer, "start_gcode")};
        REQUIRE(start_gcode.has_value());
        CHECK(start_gcode->shape == ValueShape::Scalar);
        CHECK(start_gcode->type_name == "string");

        CHECK_FALSE(find_in(*material, "exposure_time").has_value());
    }

    SECTION("SLA")
    {
        const std::vector<Group> groups{placeholders_for("start_gcode", PrinterTechnology::SLA)};
        const Group* print{find_group(groups, GroupId::PrintSettings)};
        const Group* material{find_group(groups, GroupId::MaterialSettings)};
        const Group* printer{find_group(groups, GroupId::PrinterSettings)};
        REQUIRE(print != nullptr);
        REQUIRE(material != nullptr);
        REQUIRE(printer != nullptr);

        CHECK(find_in(*print, "supports_enable").has_value());
        CHECK(find_in(*material, "exposure_time").has_value());
        CHECK(find_in(*printer, "display_width").has_value());
        CHECK_FALSE(find_in(*material, "temperature").has_value());
    }
}

TEST_CASE("Only custom G-code templates are recognised as templates", "[gcode_placeholders]")
{
    for (const std::string& gcode_key : custom_gcode_keys) {
        INFO(gcode_key);
        CHECK(is_gcode_template(gcode_key));
    }
    CHECK_FALSE(is_gcode_template(""));
    CHECK_FALSE(is_gcode_template("layer_height"));
    CHECK_FALSE(is_gcode_template("printer_notes"));

    // The custom G-code pages also hold text options that are not G-code.
    using OptionGroup = Domain::ConfigItemDef::OptionGroup;
    std::set<std::string> templates_on_pages;
    std::set<std::string> other_text_on_pages;
    for (const Domain::ConfigItemDef& def : Domain::get_defs_fdm().defs()) {
        if (def.type == nullptr || *def.type != typeid(std::string)
            || (def.option_group != OptionGroup::Printer_CustomGCode
                && def.option_group != OptionGroup::Filament_CustomGCode)) {
            continue;
        }
        (is_gcode_template(def.name) ? templates_on_pages : other_text_on_pages).insert(def.name);
    }
    CHECK(templates_on_pages == std::set<std::string>(custom_gcode_keys.begin(), custom_gcode_keys.end()));
    CHECK(other_text_on_pages == std::set<std::string>{"custom_parameters_filament", "custom_parameters_printer"});
}
