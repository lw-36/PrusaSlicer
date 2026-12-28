#pragma once

#include "Slic3r/App/Config/ConfigItemControl.hpp"
#include "Slic3r/App/Yoga/Item.hpp"

namespace Slic3r::App {

namespace Yoga {
class LayoutButton;
} // namespace Yoga

class ConfigItemTextField;

/**
 * @brief Multiline text field for a custom G-code template with a button below it that opens the
 * template in the G-code editor dialog.
 */
class ConfigItemGCodeField : public ConfigItemControl, public Yoga::Item
{
public:
    ConfigItemGCodeField(
        size_t index,
        const Domain::ConfigItem& data,
        Biz::IConfigBoxSetter& cb_setter,
        std::vector<size_t> cbi_index
    );

protected:
    void on_data_update() override;

private:
    ConfigItemTextField* m_text_field{nullptr};
    Yoga::LayoutButton* m_edit_btn{nullptr};
};

} // namespace Slic3r::App
