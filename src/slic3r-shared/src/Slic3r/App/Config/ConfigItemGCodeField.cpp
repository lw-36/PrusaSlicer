#include "Slic3r/App/Config/ConfigItemGCodeField.hpp"

#include "Slic3r/App/AppServices.hpp"
#include "Slic3r/App/Config/ConfigItemTextField.hpp"
#include "Slic3r/App/IDialogManager.hpp"
#include "Slic3r/App/Yoga/LayoutButton.hpp"

#include "Slic3r/Biz/I18N.hpp"

using namespace Slic3r::App::Yoga;

namespace Slic3r::App {

ConfigItemGCodeField::ConfigItemGCodeField(
    size_t index,
    const Domain::ConfigItem& data,
    Biz::IConfigBoxSetter& cb_setter,
    std::vector<size_t> cbi_index
) :
    ConfigItemControl(index, data, cb_setter, cbi_index)
{
    set_object_name("GCodeField");
    set_orientation(Orientation::Vertical);
    set_gap(5.f);

    // The text field edits the value itself; this control only passes the state on to it.
    m_text_field = emplace_back<ConfigItemTextField>(index, data, cb_setter, cbi_index);

    // TRN Button below a custom G-code text field in the printer and filament settings.
    m_edit_btn = emplace_back<LayoutButton>(Biz::_u8L("Edit Custom G-code") + "...");
    m_edit_btn->set_object_name("EditGCodeButton");
    m_edit_btn->set_background_color(Platform::Color::Button);
    m_edit_btn->set_self_align(YGAlignFlexEnd);
    m_edit_btn->set_flex_shrink(0);
    m_edit_btn->callbacks().action = [this]()
    {
        const std::string init_val = m_text_field->text();
        const std::string ret =
            AppServices::instance().dialog_manager().show_gcode_dialog(m_state->name(), init_val);
        if (ret != init_val) {
            m_text_field->set_text(ret);
            set_item_value(Domain::ConfigValue{ret});
        }
    };

    on_data_update();
}

void ConfigItemGCodeField::on_data_update()
{
    m_text_field->set_mixed(mixed());
    m_text_field->set_overriden(overriden());
    m_text_field->set_location_index(location_index());
    m_text_field->set_state_index(m_index, *m_state);

    // A mixed selection has no single template to edit.
    m_edit_btn->set_enabled(!mixed());
}

} // namespace Slic3r::App
