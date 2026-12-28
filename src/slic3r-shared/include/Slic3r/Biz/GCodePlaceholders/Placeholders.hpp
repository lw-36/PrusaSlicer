#pragma once

#include "Slic3r/Domain/PrinterTechnology.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace Slic3r::Biz::GCodePlaceholders {

/**
 * @brief How a placeholder value is addressed inside a custom G-code template.
 */
enum class ValueShape
{
    Scalar,  ///< A single value, e.g. `[layer_z]`.
    Vector,  ///< A vector indexed explicitly, e.g. `position[0]`.
    PerSlot, ///< One value per material slot, usually indexed as `key[current_extruder]`.
};

/**
 * @brief One variable available to the placeholder parser in a custom G-code template.
 *
 * Labels and the tooltip are English source strings, marked for translation but not translated.
 * Settings of the presets keep the texts of their config definition, which may be empty for
 * settings that are not shown in the settings UI.
 */
struct Placeholder
{
    std::string key;
    ValueShape shape = ValueShape::Scalar;
    /// Type of a single element: "float", "integer", "string", "bool", "enum", "percent",
    /// "float or percent" or "point".
    std::string type_name;
    std::string label;
    std::string full_label;
    std::string tooltip;
};

/**
 * @brief Identifies a group of placeholders, so the caller can name and decorate it.
 */
enum class GroupId
{
    GlobalSlicingState, ///< Slicing state shared by all templates, split into ReadOnly and ReadWrite.
    ReadOnly,
    ReadWrite,
    SlicingState,
    PrintStatistics,
    ObjectsInfo,
    Dimensions,
    Timestamps,
    Specific, ///< Only available in the requested template.
    Presets,  ///< Settings and names of the presets used for slicing.
    PrintSettings,
    MaterialSettings,
    PrinterSettings,
};

/**
 * @brief A named group of placeholders, possibly with nested subgroups.
 */
struct Group
{
    GroupId id = GroupId::SlicingState;
    std::vector<Group> subgroups;
    std::vector<Placeholder> placeholders;
};

/**
 * @brief Returns the placeholders available in the custom G-code template @p gcode_key.
 *
 * Groups come in a fixed order: global slicing state, slicing state, print statistics, objects
 * info, dimensions, timestamps, placeholders specific to @p gcode_key (only if it has any) and
 * presets. Settings of the presets are taken from the config definitions of @p technology.
 * Placeholders inside a group are sorted by key, except the specific ones, which keep the order
 * of specific_placeholder_keys().
 */
std::vector<Group> placeholders_for(std::string_view gcode_key, Domain::PrinterTechnology technology);

/**
 * @brief Returns the keys of the placeholders that only exist in the template @p gcode_key.
 *
 * Empty for templates without specific placeholders.
 */
const std::vector<std::string>& specific_placeholder_keys(std::string_view gcode_key);

/**
 * @brief Tells whether the config option @p key holds a custom G-code template, i.e. text that the
 * G-code generator runs through the placeholder parser.
 */
bool is_gcode_template(std::string_view key);

} // namespace Slic3r::Biz::GCodePlaceholders
