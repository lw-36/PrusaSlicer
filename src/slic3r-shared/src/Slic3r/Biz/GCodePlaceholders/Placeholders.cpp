#include "Slic3r/Biz/GCodePlaceholders/Placeholders.hpp"

#include "Slic3r/Biz/I18N.hpp"
#include "Slic3r/Domain/ConfigDef.hpp"
#include "Slic3r/Domain/ConfigDefsFDM.hpp"
#include "Slic3r/Domain/ConfigDefsSLA.hpp"
#include "Slic3r/Domain/ConfigValue.hpp"

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <typeindex>
#include <typeinfo>

namespace Slic3r::Biz::GCodePlaceholders {

namespace {

using Placeholders = std::vector<Placeholder>;

// The English texts below are kept identical to PrusaSlicer 2.x, so existing translations apply.

const Placeholders& read_only_slicing_states()
{
    static const Placeholders placeholders{
        {"zhop", ValueShape::Scalar, "float", L("Current z-hop"), "",
         L("Contains z-hop present at the beginning of the custom G-code block.")},
    };
    return placeholders;
}

const Placeholders& read_write_slicing_states()
{
    static const Placeholders placeholders{
        {"position", ValueShape::Vector, "float", L("Position"), "",
         L("Position of the extruder at the beginning of the custom G-code block. If the custom G-code travels somewhere else, "
           "it should write to this variable so PrusaSlicer knows where it travels from when it gets control back.")},
        {"e_retracted", ValueShape::Vector, "float", L("Retraction"), "",
         L("Retraction state at the beginning of the custom G-code block. If the custom G-code moves the extruder axis, "
           "it should write to this variable so PrusaSlicer deretracts correctly when it gets control back.")},
        {"e_restart_extra", ValueShape::Vector, "float", L("Extra deretraction"), "",
         L("Currently planned extra extruder priming after deretraction.")},
        {"e_position", ValueShape::Vector, "float", L("Absolute E position"), "",
         L("Current position of the extruder axis. Only used with absolute extruder addressing.")},
    };
    return placeholders;
}

const Placeholders& other_slicing_states()
{
    static const Placeholders placeholders{
        {"current_extruder", ValueShape::Scalar, "integer", L("Current extruder"), "",
         L("Zero-based index of currently used extruder.")},
        {"current_object_idx", ValueShape::Scalar, "integer", L("Current object index"), "",
         L("Specific for sequential printing. Zero-based index of currently printed object.")},
        {"has_single_extruder_multi_material_priming", ValueShape::Scalar, "bool",
         L("Has single extruder MM priming"), "",
         L("Are the extra multi-material priming regions used in this print?")},
        {"has_wipe_tower", ValueShape::Scalar, "bool", L("Has wipe tower"), "",
         L("Whether or not wipe tower is being generated in the print.")},
        {"initial_extruder", ValueShape::Scalar, "integer", L("Initial extruder"), "",
         L("Zero-based index of the first extruder used in the print. Same as initial_tool.")},
        // TRN Meaning 'filament type of the initial filament'
        {"initial_filament_type", ValueShape::Scalar, "string", L("Initial filament type"), "",
         L("String containing filament type of the first used extruder.")},
        {"initial_tool", ValueShape::Scalar, "integer", L("Initial tool"), "",
         L("Zero-based index of the first extruder used in the print. Same as initial_extruder.")},
        {"is_extruder_used", ValueShape::Vector, "bool", L("Is extruder used?"), "",
         L("Vector of booleans stating whether a given extruder is used in the print.")},
    };
    return placeholders;
}

const Placeholders& print_statistics()
{
    static const Placeholders placeholders{
        {"extruded_volume", ValueShape::Vector, "float", L("Volume per extruder"), "",
         L("Total filament volume extruded per extruder during the entire print.")},
        {"normal_print_time", ValueShape::Scalar, "string", L("Print time (normal mode)"), "",
         L("Estimated print time when printed in normal mode (i.e. not in silent mode). Same as print_time.")},
        {"num_printing_extruders", ValueShape::Scalar, "integer", L("Number of printing extruders"), "",
         L("Number of extruders used during the print.")},
        {"print_time", ValueShape::Scalar, "string", L("Print time (normal mode)"), "",
         L("Estimated print time when printed in normal mode (i.e. not in silent mode). Same as normal_print_time.")},
        {"printing_filament_types", ValueShape::Scalar, "string", L("Used filament types"), "",
         L("Comma-separated list of all filament types used during the print.")},
        {"silent_print_time", ValueShape::Scalar, "string", L("Print time (silent mode)"), "",
         L("Estimated print time when printed in silent mode.")},
        {"total_cost", ValueShape::Scalar, "float", L("Total cost"), "",
         L("Total cost of all material used in the print. Calculated from cost in Filament Settings.")},
        {"total_weight", ValueShape::Scalar, "float", L("Total weight"), "",
         L("Total weight of the print. Calculated from density in Filament Settings.")},
        {"total_wipe_tower_cost", ValueShape::Scalar, "float", L("Total wipe tower cost"), "",
         L("Total cost of the material wasted on the wipe tower. Calculated from cost in Filament Settings.")},
        {"total_wipe_tower_filament", ValueShape::Scalar, "float", L("Wipe tower volume"), "",
         L("Total filament volume extruded on the wipe tower.")},
        {"used_filament", ValueShape::Scalar, "float", L("Used filament"), "",
         L("Total length of filament used in the print.")},
        {"total_toolchanges", ValueShape::Scalar, "integer", L("Total number of toolchanges"), "",
         L("Number of toolchanges during the print.")},
        {"extruded_volume_total", ValueShape::Scalar, "float", L("Total volume"), "",
         L("Total volume of filament used during the entire print.")},
        {"extruded_weight", ValueShape::Vector, "float", L("Weight per extruder"), "",
         L("Weight per extruder extruded during the entire print. Calculated from density in Filament Settings.")},
        {"extruded_weight_total", ValueShape::Scalar, "float", L("Total weight"), "",
         L("Total weight of the print. Calculated from density in Filament Settings.")},
        {"total_layer_count", ValueShape::Scalar, "integer", L("Total layer count"), "",
         L("Number of layers in the entire print.")},
    };
    return placeholders;
}

const Placeholders& objects_info()
{
    static const Placeholders placeholders{
        {"num_objects", ValueShape::Scalar, "integer", L("Number of objects"), "",
         L("Total number of objects in the print.")},
        {"num_instances", ValueShape::Scalar, "integer", L("Number of instances"), "",
         L("Total number of object instances in the print, summed over all objects.")},
        {"scale", ValueShape::Vector, "string", L("Scale per object"), "",
         L("Contains a string with the information about what scaling was applied to the individual objects. "
           "Indexing of the objects is zero-based (first object has index 0).\n"
           "Example: 'x:100% y:50% z:100%'.")},
        {"input_filename_base", ValueShape::Scalar, "string", L("Input filename without extension"), "",
         L("Source filename of the first object, without extension.")},
    };
    return placeholders;
}

const Placeholders& dimensions()
{
    static const std::string point_tooltip{
        L("The vector has two elements: x and y coordinate of the point. Values in mm.")};
    static const std::string bb_size_tooltip{
        L("The vector has two elements: x and y dimension of the bounding box. Values in mm.")};
    static const Placeholders placeholders{
        {"first_layer_print_convex_hull", ValueShape::Vector, "point", L("First layer convex hull"), "",
         L("Vector of points of the first layer convex hull. Each element has the following format: "
           "'[x, y]' (x and y are floating-point numbers in mm).")},
        {"first_layer_print_min", ValueShape::Vector, "float",
         L("Bottom-left corner of first layer bounding box"), "", point_tooltip},
        {"first_layer_print_max", ValueShape::Vector, "float",
         L("Top-right corner of first layer bounding box"), "", point_tooltip},
        {"first_layer_print_size", ValueShape::Vector, "float",
         L("Size of the first layer bounding box"), "", bb_size_tooltip},
        {"print_bed_min", ValueShape::Vector, "float",
         L("Bottom-left corner of print bed bounding box"), "", point_tooltip},
        {"print_bed_max", ValueShape::Vector, "float",
         L("Top-right corner of print bed bounding box"), "", point_tooltip},
        {"print_bed_size", ValueShape::Vector, "float",
         L("Size of the print bed bounding box"), "", bb_size_tooltip},
    };
    return placeholders;
}

const Placeholders& timestamps()
{
    static const Placeholders placeholders{
        {"timestamp", ValueShape::Scalar, "string", L("Timestamp"), "",
         L("String containing current time in yyyyMMdd-hhmmss format.")},
        {"year", ValueShape::Scalar, "integer", L("Year"), "", ""},
        {"month", ValueShape::Scalar, "integer", L("Month"), "", ""},
        {"day", ValueShape::Scalar, "integer", L("Day"), "", ""},
        {"hour", ValueShape::Scalar, "integer", L("Hour"), "", ""},
        {"minute", ValueShape::Scalar, "integer", L("Minute"), "", ""},
        {"second", ValueShape::Scalar, "integer", L("Second"), "", ""},
    };
    return placeholders;
}

const Placeholders& other_presets()
{
    static const Placeholders placeholders{
        {"num_extruders", ValueShape::Scalar, "integer", L("Number of extruders"), "",
         L("Total number of extruders, regardless of whether they are used in the current print.")},
        {"print_preset", ValueShape::Scalar, "string", L("Print preset name"), "",
         L("Name of the print preset used for slicing.")},
        {"filament_preset", ValueShape::Vector, "string", L("Filament preset name"), "",
         L("Names of the filament presets used for slicing. The variable is a vector "
           "containing one name for each extruder.")},
        {"printer_preset", ValueShape::Scalar, "string", L("Printer preset name"), "",
         L("Name of the printer preset used for slicing.")},
        {"physical_printer_preset", ValueShape::Scalar, "string", L("Physical printer name"), "",
         L("Name of the physical printer used for slicing.")},
    };
    return placeholders;
}

const Placeholders& specific_placeholders()
{
    static const Placeholders placeholders{
        {"layer_num", ValueShape::Scalar, "integer", L("Layer number"), "",
         L("Zero-based index of the current layer (i.e. first layer is number 0).")},
        {"layer_z", ValueShape::Scalar, "float", L("Layer Z"), "",
         L("Height of the current layer above the print bed, measured to the top of the layer.")},
        {"max_layer_z", ValueShape::Scalar, "float", L("Maximal layer Z"), "",
         L("Height of the last layer above the print bed.")},
        {"filament_extruder_id", ValueShape::Scalar, "integer", L("Current extruder index"), "",
         L("Zero-based index of currently used extruder (i.e. first extruder has index 0).")},
        {"previous_extruder", ValueShape::Scalar, "integer", L("Previous extruder"), "",
         L("Index of the extruder that is being unloaded. The index is zero based (first extruder has index 0).")},
        {"next_extruder", ValueShape::Scalar, "integer", L("Next extruder"), "",
         L("Index of the extruder that is being loaded. The index is zero based (first extruder has index 0).")},
        {"toolchange_z", ValueShape::Scalar, "float", L("Toolchange Z"), "",
         L("Height above the print bed when the toolchange takes place. Usually the same as layer_z, but can be different.")},
        // TRN Label of a placeholder variable available in the toolchange G-code: how many toolchanges happened so far.
        {"toolchange_count", ValueShape::Scalar, "integer", L("Toolchange count"), "",
         L("Number of toolchanges performed so far in the print, the current one included. "
           "The first tool selection is not counted.")},
        // TRN Label of a placeholder variable in the color change G-code: index of the extruder for which color change is performed.
        {"color_change_extruder", ValueShape::Scalar, "integer", L("Color change extruder"), "",
         L("Index of the extruder for which color change will be performed. The index is zero based (first extruder has index 0).")},
        // TRN Label of a placeholder variable in the color change G-code: color of the filament loaded during color change.
        {"color_change_color", ValueShape::Scalar, "string", L("Color change color"), "",
         L("Color of the new filament loaded during color change, in the \"#RRGGBB\" format. "
           "Use color_to_int(color_change_color) to get the color as an RGB integer.")},
    };
    return placeholders;
}

const std::map<std::string, std::vector<std::string>, std::less<>>& specific_keys_per_template()
{
    static const std::map<std::string, std::vector<std::string>, std::less<>> keys{
        {"start_filament_gcode", {"layer_num", "layer_z", "max_layer_z", "filament_extruder_id"}},
        {"end_filament_gcode", {"layer_num", "layer_z", "max_layer_z", "filament_extruder_id"}},
        {"end_gcode", {"layer_num", "layer_z", "max_layer_z", "filament_extruder_id"}},
        {"before_layer_gcode", {"layer_num", "layer_z", "max_layer_z"}},
        {"layer_gcode", {"layer_num", "layer_z", "max_layer_z"}},
        {"toolchange_gcode",
         {"layer_num", "layer_z", "max_layer_z", "previous_extruder", "next_extruder", "toolchange_z",
          "toolchange_count"}},
        {"color_change_gcode", {"color_change_extruder", "color_change_color"}},
        {"pause_print_gcode", {"color_change_extruder"}},
    };
    return keys;
}

Placeholders sorted(Placeholders placeholders)
{
    std::ranges::sort(placeholders, {}, &Placeholder::key);
    return placeholders;
}

// Type name of a single element and whether the value type is a vector.
std::pair<std::string, bool> describe_type(const std::type_info& type)
{
    static const std::map<std::type_index, std::pair<std::string, bool>> names{
        {typeid(bool), {"bool", false}},
        {typeid(int), {"integer", false}},
        {typeid(std::optional<int>), {"integer", false}},
        {typeid(double), {"float", false}},
        {typeid(std::string), {"string", false}},
        {typeid(Domain::Vec2d), {"point", false}},
        {typeid(Domain::FloatOrPercentage), {"float or percent", false}},
        {typeid(Domain::Percentage), {"percent", false}},
        {typeid(Domain::EnumWrapper), {"enum", false}},
        {typeid(Domain::EnumVectorWrapper), {"enum", true}},
        {typeid(std::vector<bool>), {"bool", true}},
        {typeid(std::vector<int>), {"integer", true}},
        {typeid(std::vector<std::optional<int>>), {"integer", true}},
        {typeid(std::vector<double>), {"float", true}},
        {typeid(std::vector<std::string>), {"string", true}},
        {typeid(std::vector<Domain::Vec2d>), {"point", true}},
        {typeid(std::vector<Domain::FloatOrPercentage>), {"float or percent", true}},
        {typeid(std::vector<Domain::Percentage>), {"percent", true}},
    };
    const auto it{names.find(std::type_index{type})};
    ASSERT(it != names.end(), std::string{"Config value type without a placeholder type name: "} + type.name());
    return it->second;
}

std::optional<GroupId> preset_group_of(const Domain::ConfigLocation& location)
{
    using Domain::FDMConfigLocation;
    using Domain::SLAConfigLocation;
    if (location == Domain::ConfigLocation{FDMConfigLocation::Print}
        || location == Domain::ConfigLocation{SLAConfigLocation::Print})
    {
        return GroupId::PrintSettings;
    }
    if (location == Domain::ConfigLocation{FDMConfigLocation::Filament}
        || location == Domain::ConfigLocation{SLAConfigLocation::Material})
    {
        return GroupId::MaterialSettings;
    }
    if (location == Domain::ConfigLocation{FDMConfigLocation::Printer}
        || location == Domain::ConfigLocation{FDMConfigLocation::Tool}
        || location == Domain::ConfigLocation{SLAConfigLocation::Printer})
    {
        return GroupId::PrinterSettings;
    }
    return std::nullopt;
}

Group make_presets_group(Domain::PrinterTechnology technology)
{
    const Domain::ConfigDefinitions& definitions{
        technology == Domain::PrinterTechnology::FFF ? Domain::get_defs_fdm() : Domain::get_defs_sla()};

    std::map<GroupId, Placeholders> settings;
    for (const Domain::ConfigItemDef& def : definitions.defs()) {
        if (def.gui_only || def.type == nullptr) {
            continue;
        }
        const std::optional<GroupId> group{preset_group_of(def.location)};
        if (!group) {
            continue;
        }
        const auto [type_name, is_vector]{describe_type(*def.type)};
        const ValueShape shape{
            Domain::is_defined_per_material_slot(def) ? ValueShape::PerSlot
            : is_vector                               ? ValueShape::Vector
                                                      : ValueShape::Scalar};
        settings[*group].push_back({def.name, shape, type_name, def.label, def.full_label, def.tooltip});
    }

    Group presets{GroupId::Presets, {}, sorted(other_presets())};
    for (const GroupId id : {GroupId::PrintSettings, GroupId::MaterialSettings, GroupId::PrinterSettings}) {
        presets.subgroups.push_back({id, {}, sorted(std::move(settings[id]))});
    }
    return presets;
}

} // namespace

const std::vector<std::string>& specific_placeholder_keys(std::string_view gcode_key)
{
    static const std::vector<std::string> none;
    const auto& keys{specific_keys_per_template()};
    const auto it{keys.find(gcode_key)};
    return it == keys.end() ? none : it->second;
}

bool is_gcode_template(std::string_view key)
{
    static const std::set<std::string, std::less<>> templates{
        "start_gcode",          "end_gcode",          "before_layer_gcode",
        "layer_gcode",          "toolchange_gcode",   "between_objects_gcode",
        "color_change_gcode",   "pause_print_gcode",  "template_custom_gcode",
        "start_filament_gcode", "end_filament_gcode",
    };
    return templates.contains(key);
}

std::vector<Group> placeholders_for(std::string_view gcode_key, Domain::PrinterTechnology technology)
{
    std::vector<Group> groups;

    groups.push_back(
        {GroupId::GlobalSlicingState,
         {{GroupId::ReadOnly, {}, sorted(read_only_slicing_states())},
          {GroupId::ReadWrite, {}, sorted(read_write_slicing_states())}},
         {}}
    );
    groups.push_back({GroupId::SlicingState, {}, sorted(other_slicing_states())});
    groups.push_back({GroupId::PrintStatistics, {}, sorted(print_statistics())});
    groups.push_back({GroupId::ObjectsInfo, {}, sorted(objects_info())});
    groups.push_back({GroupId::Dimensions, {}, sorted(dimensions())});
    groups.push_back({GroupId::Timestamps, {}, sorted(timestamps())});

    const std::vector<std::string>& specific_keys{specific_placeholder_keys(gcode_key)};
    if (!specific_keys.empty()) {
        Group specific{GroupId::Specific, {}, {}};
        for (const std::string& key : specific_keys) {
            const auto it{std::ranges::find(specific_placeholders(), key, &Placeholder::key)};
            ASSERT(it != specific_placeholders().end(), "Unknown specific placeholder: " + key);
            specific.placeholders.push_back(*it);
        }
        groups.push_back(std::move(specific));
    }

    groups.push_back(make_presets_group(technology));
    return groups;
}

} // namespace Slic3r::Biz::GCodePlaceholders
