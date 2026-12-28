#pragma once

#include "Slic3r/Biz/GCodePlaceholders/Placeholders.hpp"

#include <wx/dialog.h>

#include <string>
#include <vector>

class wxDataViewEvent;
class wxStaticText;
class wxTextCtrl;

namespace Slic3r::App::WX {

class ParamsViewCtrl;
class ScalableButton;

/**
 * @brief Modal editor of one custom G-code template, with a browsable list of the placeholders
 * available in it.
 *
 * Double-clicking a placeholder, or the add button, inserts it at the cursor.
 */
class EditGCodeDialog : public wxDialog
{
public:
    /**
     * @brief Creates the dialog for the template @p key with the initial text @p value.
     */
    EditGCodeDialog(wxWindow* parent, const std::string& key, const std::string& value);
    ~EditGCodeDialog() override;

    /**
     * @brief Returns the current text of the editor.
     */
    std::string get_edited_gcode() const;

private:
    void init_params_list(const std::string& key);
    void add_selected_value_to_gcode();
    void selection_changed(wxDataViewEvent& evt);
    void bind_list_and_button();

    // Owns the placeholders the list items point to.
    std::vector<Biz::GCodePlaceholders::Group> m_groups;

    ParamsViewCtrl* m_params_list{nullptr};
    ScalableButton* m_add_btn{nullptr};
    wxTextCtrl* m_gcode_editor{nullptr};
    wxStaticText* m_param_label{nullptr};
    wxStaticText* m_param_description{nullptr};
};

} // namespace Slic3r::App::WX
