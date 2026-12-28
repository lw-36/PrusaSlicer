#include "Slic3r/App/WX/EditGCodeDialog.hpp"

#include "Slic3r/App/WX/BitmapGetters.hpp"
#include "Slic3r/App/WX/ExtraRenderers.hpp"
#include "Slic3r/App/WX/I18N.hpp"
#include "Slic3r/App/WX/Scalable.hpp"
#include "Slic3r/App/WX/StringConversions.hpp"
#include "Slic3r/App/WX/WidgetsConfig.hpp"
#include "Slic3r/App/WX/format.hpp"
#include "Slic3r/Assert.hpp"

#include <wx/app.h>
#include <wx/button.h>
#include <wx/dataview.h>
#include <wx/html/htmlwin.h>
#include <wx/log.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/utils.h>

#include <algorithm>
#include <memory>
#include <vector>

namespace Slic3r::App::WX {

namespace Placeholders = Biz::GCodePlaceholders;

// ----------------------------------------------------------------------------
//                  ParamsNode: a node inside ParamsModel
// ----------------------------------------------------------------------------

namespace {

class ParamsNode;
using ParamsNodePtrArray = std::vector<std::unique_ptr<ParamsNode>>;

std::string icon_of(Placeholders::ValueShape shape)
{
    switch (shape) {
    case Placeholders::ValueShape::Scalar: return "custom-gcode_single";
    case Placeholders::ValueShape::Vector: return "custom-gcode_vector";
    case Placeholders::ValueShape::PerSlot: return "custom-gcode_vector-index";
    }
    PANIC("Unknown placeholder value shape");
}

// Text inserted into the G-code for a placeholder.
wxString insertion_text(const Placeholders::Placeholder& placeholder)
{
    wxString text = from_u8(placeholder.key);
    if (placeholder.shape == Placeholders::ValueShape::Vector) {
        text += wxS("[]");
    } else if (placeholder.shape == Placeholders::ValueShape::PerSlot) {
        text += wxS("[current_extruder]");
    }
    return text;
}

class ParamsNode
{
public:
    // Group node, or a subgroup when parent is set.
    ParamsNode(ParamsNode* parent, const wxString& group_name, const std::string& icon_name) :
        m_parent(parent), icon_name(icon_name), text(group_name)
    {}

    // Placeholder node.
    ParamsNode(ParamsNode* parent, const Placeholders::Placeholder& placeholder) :
        m_parent(parent),
        m_placeholder(&placeholder),
        m_container(false),
        icon_name(icon_of(placeholder.shape)),
        text(insertion_text(placeholder))
    {}

    bool IsContainer() const { return m_container; }
    bool IsGroupNode() const { return m_parent == nullptr; }
    void SetContainer(bool is_container) { m_container = is_container; }

    const Placeholders::Placeholder* placeholder() const { return m_placeholder; }
    ParamsNode* GetParent() { return m_parent; }
    ParamsNodePtrArray& GetChildren() { return m_children; }
    void Append(std::unique_ptr<ParamsNode> child) { m_children.emplace_back(std::move(child)); }

private:
    ParamsNode* m_parent{nullptr};
    ParamsNodePtrArray m_children;
    const Placeholders::Placeholder* m_placeholder{nullptr};
    // The GTK version of wxDataViewCtrl needs to know in advance whether a node is or will be a
    // container, so this is not derived from the children.
    bool m_container{true};

public:
    std::string icon_name;
    wxString text;
};

// ----------------------------------------------------------------------------
//                  ParamsModel
// ----------------------------------------------------------------------------

class ParamsModel : public wxDataViewModel
{
public:
    void SetAssociatedControl(wxDataViewCtrl* ctrl) { m_ctrl = ctrl; }

    wxDataViewItem AppendGroup(wxDataViewItem parent, const wxString& name, const std::string& icon_name)
    {
        ParamsNode* parent_node = static_cast<ParamsNode*>(parent.GetID());
        auto node = std::make_unique<ParamsNode>(parent_node, name, icon_name);
        const wxDataViewItem item(node.get());
        if (parent_node == nullptr) {
            m_group_nodes.emplace_back(std::move(node));
        } else {
            parent_node->Append(std::move(node));
        }
        ItemAdded(parent, item);
        return item;
    }

    wxDataViewItem AppendParam(wxDataViewItem parent, const Placeholders::Placeholder& placeholder)
    {
        ParamsNode* parent_node = static_cast<ParamsNode*>(parent.GetID());
        if (parent_node == nullptr) {
            return wxDataViewItem(nullptr);
        }
        parent_node->Append(std::make_unique<ParamsNode>(parent_node, placeholder));
        const wxDataViewItem item(parent_node->GetChildren().back().get());
        ItemAdded(parent, item);
        return item;
    }

    const Placeholders::Placeholder* GetPlaceholder(wxDataViewItem item) const
    {
        if (!item.IsOk()) {
            return nullptr;
        }
        return static_cast<ParamsNode*>(item.GetID())->placeholder();
    }

    wxDataViewItem Delete(const wxDataViewItem& item)
    {
        auto ret_item = wxDataViewItem(nullptr);
        ParamsNode* node = static_cast<ParamsNode*>(item.GetID());
        if (!node) {
            return ret_item;
        }

        ParamsNodePtrArray& children = node->GetChildren();
        while (!children.empty()) {
            Delete(wxDataViewItem(children.back().get()));
        }

        ParamsNode* node_parent = node->GetParent();
        ParamsNodePtrArray& parents_children = node_parent ? node_parent->GetChildren() : m_group_nodes;
        auto it = std::find_if(
            parents_children.begin(),
            parents_children.end(),
            [node](const std::unique_ptr<ParamsNode>& child) { return child.get() == node; }
        );
        ASSERT(it != parents_children.end());
        it = parents_children.erase(it);
        if (it != parents_children.end()) {
            ret_item = wxDataViewItem(it->get());
        }

        const wxDataViewItem parent(node_parent);
        if (node_parent) {
#ifndef __WXGTK__
            if (node_parent->GetChildren().empty()) {
                node_parent->SetContainer(false);
            }
#endif
            ret_item = parent;
        }

        ItemDeleted(parent, item);
        return ret_item;
    }

    void Clear()
    {
        while (!m_group_nodes.empty()) {
            Delete(wxDataViewItem(m_group_nodes.back().get()));
        }
    }

    void GetValue(wxVariant& variant, const wxDataViewItem& item, unsigned int col) const override
    {
        ASSERT(item.IsOk());
        ParamsNode* node = static_cast<ParamsNode*>(item.GetID());
        if (col != 0) {
            wxLogError(wxS("ParamsModel::GetValue: wrong column %d"), col);
            return;
        }
#ifdef __linux__
        variant << wxDataViewIconText(node->text, get_bmp_bundle(node->icon_name)->GetIconFor(m_ctrl->GetParent()));
#else
        variant << DataViewBitmapText(node->text, get_bmp_bundle(node->icon_name)->GetBitmapFor(m_ctrl->GetParent()));
#endif
    }

    bool SetValue(const wxVariant& variant, const wxDataViewItem& item, unsigned int col) override
    {
        // The list is read only, the renderers never write back.
        return false;
    }

    wxDataViewItem GetParent(const wxDataViewItem& item) const override
    {
        if (!item.IsOk()) {
            return wxDataViewItem(nullptr);
        }
        ParamsNode* node = static_cast<ParamsNode*>(item.GetID());
        if (node->IsGroupNode()) {
            return wxDataViewItem(nullptr);
        }
        return wxDataViewItem(node->GetParent());
    }

    bool IsContainer(const wxDataViewItem& item) const override
    {
        if (!item.IsOk()) {
            return true;
        }
        return static_cast<ParamsNode*>(item.GetID())->IsContainer();
    }

    bool HasContainerColumns(const wxDataViewItem&) const override { return true; }

    unsigned int GetChildren(const wxDataViewItem& parent, wxDataViewItemArray& array) const override
    {
        ParamsNode* parent_node = static_cast<ParamsNode*>(parent.GetID());
        if (parent_node == nullptr) {
            for (const auto& group : m_group_nodes) {
                array.Add(wxDataViewItem(group.get()));
            }
        } else {
            for (const std::unique_ptr<ParamsNode>& child : parent_node->GetChildren()) {
                array.Add(wxDataViewItem(child.get()));
            }
        }
        return array.Count();
    }

private:
    ParamsNodePtrArray m_group_nodes;
    wxDataViewCtrl* m_ctrl{nullptr};
};

} // namespace

// ----------------------------------------------------------------------------
//                  ParamsViewCtrl
// ----------------------------------------------------------------------------

class ParamsViewCtrl : public wxDataViewCtrl
{
public:
    ParamsViewCtrl(wxWindow* parent, wxSize size) :
        wxDataViewCtrl(
            parent,
            wxID_ANY,
            wxDefaultPosition,
            size,
            wxDV_SINGLE | wxDV_NO_HEADER
#ifdef _WIN32
                | wxBORDER_SIMPLE
#endif
        )
    {
        const int em = w_config()->em_unit();
        m_model = new ParamsModel();
        AssociateModel(m_model);
        m_model->SetAssociatedControl(this);

#ifdef __linux__
        wxDataViewIconTextRenderer* rd = new wxDataViewIconTextRenderer();
        wxDataViewColumn* column = new wxDataViewColumn(
            wxString(), rd, 0, 20 * em, wxALIGN_TOP, wxDATAVIEW_COL_RESIZABLE | wxDATAVIEW_CELL_INERT
        );
#else
        wxDataViewColumn* column = new wxDataViewColumn(
            wxString(), new BitmapTextRenderer(true, wxDATAVIEW_CELL_INERT), 0, 20 * em, wxALIGN_TOP,
            wxDATAVIEW_COL_RESIZABLE
        );
#endif
        AppendColumn(column);
        SetExpanderColumn(column);
    }

    ~ParamsViewCtrl() override
    {
        if (m_model) {
            m_model->Clear();
            m_model->DecRef();
        }
    }

    wxDataViewItem AppendGroup(wxDataViewItem parent, const wxString& name, const std::string& icon_name)
    {
        return m_model->AppendGroup(parent, name, icon_name);
    }

    wxDataViewItem AppendParam(wxDataViewItem parent, const Placeholders::Placeholder& placeholder)
    {
        return m_model->AppendParam(parent, placeholder);
    }

    const Placeholders::Placeholder* GetSelectedPlaceholder() const
    {
        return m_model->GetPlaceholder(GetSelection());
    }

private:
    ParamsModel* m_model{nullptr};
};

// ----------------------------------------------------------------------------
//                  EditGCodeDialog
// ----------------------------------------------------------------------------

namespace {

wxString group_name(Placeholders::GroupId id, const std::string& gcode_key)
{
    using Placeholders::GroupId;
    switch (id) {
    // TRN Group of placeholders in the Edit Custom G-code dialog: slicing state shared by all custom G-codes.
    case GroupId::GlobalSlicingState: return _L("[Global] Slicing state");
    // TRN Subgroup of placeholders in the Edit Custom G-code dialog: variables the G-code can only read.
    case GroupId::ReadOnly: return _L("Read only");
    // TRN Subgroup of placeholders in the Edit Custom G-code dialog: variables the G-code can also write.
    case GroupId::ReadWrite: return _L("Read write");
    // TRN Group of placeholders in the Edit Custom G-code dialog.
    case GroupId::SlicingState: return _L("Slicing state");
    // TRN Group of placeholders in the Edit Custom G-code dialog.
    case GroupId::PrintStatistics: return _L("Print statistics");
    // TRN Group of placeholders in the Edit Custom G-code dialog.
    case GroupId::ObjectsInfo: return _L("Objects info");
    // TRN Group of placeholders in the Edit Custom G-code dialog.
    case GroupId::Dimensions: return _L("Dimensions");
    // TRN Group of placeholders in the Edit Custom G-code dialog.
    case GroupId::Timestamps: return _L("Timestamps");
    case GroupId::Specific:
        // TRN The argument is the name of currently edited custom gcode. The string starts a section of placeholders only available in this gcode.
        return format_wxstr(_L("Specific for %1%"), gcode_key);
    // TRN Group of placeholders in the Edit Custom G-code dialog: settings of the selected presets.
    case GroupId::Presets: return _L("Presets");
    // TRN Subgroup of preset placeholders in the Edit Custom G-code dialog.
    case GroupId::PrintSettings: return _L("Print settings");
    // TRN Subgroup of preset placeholders in the Edit Custom G-code dialog.
    case GroupId::MaterialSettings: return _L("Filament settings");
    // TRN Subgroup of preset placeholders in the Edit Custom G-code dialog.
    case GroupId::PrinterSettings: return _L("Printer settings");
    }
    PANIC("Unknown placeholder group");
}

std::string group_icon(Placeholders::GroupId id)
{
    using Placeholders::GroupId;
    switch (id) {
    case GroupId::GlobalSlicingState: return "custom-gcode_slicing-state_global";
    case GroupId::ReadOnly: return "lock_closed";
    case GroupId::ReadWrite: return "lock_open";
    case GroupId::SlicingState: return "custom-gcode_slicing-state";
    case GroupId::PrintStatistics: return "custom-gcode_stats";
    case GroupId::ObjectsInfo: return "custom-gcode_object-info";
    case GroupId::Dimensions: return "custom-gcode_measure";
    case GroupId::Timestamps: return "time";
    case GroupId::Specific: return "custom-gcode_gcode";
    case GroupId::Presets: return "cog";
    case GroupId::PrintSettings: return "cog";
    case GroupId::MaterialSettings: return "spool";
    case GroupId::PrinterSettings: return "printer";
    }
    PANIC("Unknown placeholder group");
}

wxString html_color(const wxColour& color)
{
    return color.GetAsString(wxC2S_HTML_SYNTAX);
}

} // namespace

EditGCodeDialog::EditGCodeDialog(wxWindow* parent, const std::string& key, const std::string& value) :
    wxDialog(
        parent,
        wxID_ANY,
        // TRN This is title of a dialog. The argument is the name of the currently edited custom G-code.
        format_wxstr(_L("Edit Custom G-code (%1%)"), key),
        wxDefaultPosition,
        wxDefaultSize,
        wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER
    )
{
    SetFont(w_config()->normal_font());

    const int border = 10;
    const int em = w_config()->em_unit();

    // Info line with a link to the help page.
    wxHtmlWindow* html_window =
        new wxHtmlWindow(this, wxID_ANY, wxDefaultPosition, wxSize(60 * em, 5 * em), wxHW_SCROLLBAR_NEVER);
    html_window->Bind(
        wxEVT_HTML_LINK_CLICKED,
        [](wxHtmlLinkEvent& event)
        {
            wxLaunchDefaultBrowser(event.GetLinkInfo().GetHref());
            event.Skip(false);
        }
    );

    const wxString text_clr_str = html_color(w_config()->get_label_clr_default());
    const wxString bgr_clr_str = from_u8(w_config()->get_html_bg_color(parent));

    // TRN this word-combination is a part of phraze "For more information about placeholders and its use visit our help page"
    const wxString link = format_wxstr("<a href = \"%1%\">%2%</a>", "https://help.prusa3d.com/article/macros_1775", _L("help page"));
    // TRN Shown at the top of the Edit Custom G-code dialog. %1% is a link labelled "help page".
    const wxString main_text = format_wxstr(_L("For more information about placeholders and its use visit our %1%."), link);

    const wxFont& font = GetFont();
    const int fs = font.GetPointSize();
    int size[] = {fs, fs, fs, fs, fs, fs, fs};
    html_window->SetFonts(font.GetFaceName(), font.GetFaceName(), size);
    html_window->SetPage(format_wxstr(
        "<html><body bgcolor=%1% link=%2%>"
        "<font color=%2% size=\"3\">%3%</font>"
        "</body></html>",
        bgr_clr_str,
        text_clr_str,
        main_text
    ));

    // TRN Caption above the list of placeholders in the Edit Custom G-code dialog.
    wxStaticText* label_top = new wxStaticText(this, wxID_ANY, _L("Built-in placeholders (Double click item to add to G-code)") + wxS(":"));

    auto* grid_sizer = new wxFlexGridSizer(1, 3, 5, 15);
    grid_sizer->SetFlexibleDirection(wxBOTH);

    m_params_list = new ParamsViewCtrl(this, wxSize(em * 45, em * 70));
    m_params_list->SetFont(w_config()->code_font());

    m_add_btn = new ScalableButton(this, wxID_ANY, "add_copies");
    // TRN Tooltip of the button between the placeholder list and the editor in the Edit Custom G-code dialog.
    m_add_btn->SetToolTip(_L("Add selected placeholder to G-code"));

    m_gcode_editor = new wxTextCtrl(
        this, wxID_ANY, from_u8(value), wxDefaultPosition, wxSize(em * 75, em * 70),
        wxTE_MULTILINE
#ifdef _WIN32
            | wxBORDER_SIMPLE
#endif
    );
    m_gcode_editor->SetFont(w_config()->code_font());
    m_gcode_editor->SetInsertionPointEnd();

    grid_sizer->Add(m_params_list, 1, wxEXPAND);
    grid_sizer->Add(m_add_btn, 0, wxALIGN_CENTER_VERTICAL);
    grid_sizer->Add(m_gcode_editor, 2, wxEXPAND);
    grid_sizer->AddGrowableRow(0, 1);
    grid_sizer->AddGrowableCol(0, 1);
    grid_sizer->AddGrowableCol(2, 1);

    // TRN Shown in the Edit Custom G-code dialog below the list until a placeholder is selected.
    m_param_label = new wxStaticText(this, wxID_ANY, _L("Select placeholder"));
    m_param_label->SetFont(w_config()->bold_font());
    m_param_description = new wxStaticText(this, wxID_ANY, wxEmptyString);

    wxStdDialogButtonSizer* btns = CreateStdDialogButtonSizer(wxOK | wxCANCEL);
    w_config()->SetWindowVariantForButton(btns->GetAffirmativeButton());
    w_config()->SetWindowVariantForButton(btns->GetCancelButton());

    wxBoxSizer* top_sizer = new wxBoxSizer(wxVERTICAL);
    top_sizer->Add(html_window, 0, wxEXPAND | wxLEFT | wxTOP | wxRIGHT, border);
    top_sizer->Add(label_top, 0, wxEXPAND | wxLEFT | wxTOP | wxRIGHT, border);
    top_sizer->Add(grid_sizer, 1, wxEXPAND | wxLEFT | wxTOP | wxRIGHT, border);
    top_sizer->Add(m_param_label, 0, wxEXPAND | wxLEFT | wxTOP | wxRIGHT, border);
    top_sizer->Add(m_param_description, 0, wxEXPAND | wxLEFT | wxTOP | wxRIGHT, border);
    top_sizer->Add(btns, 0, wxEXPAND | wxALL, border);

    SetSizer(top_sizer);
    top_sizer->SetSizeHints(this);
    SetMinSize(wxSize(45 * em, 35 * em));
    Fit();
    Layout();
    CenterOnScreen();

    init_params_list(key);
    bind_list_and_button();
}

EditGCodeDialog::~EditGCodeDialog()
{
    // Avoid processing wxEVT_DATAVIEW_SELECTION_CHANGED while the dialog is being destroyed (seen on Linux).
    m_params_list->Unbind(wxEVT_DATAVIEW_SELECTION_CHANGED, &EditGCodeDialog::selection_changed, this);
}

std::string EditGCodeDialog::get_edited_gcode() const
{
    return into_u8(m_gcode_editor->GetValue());
}

void EditGCodeDialog::init_params_list(const std::string& key)
{
    // Custom G-code templates exist only for FFF printers.
    m_groups = Placeholders::placeholders_for(key, Domain::PrinterTechnology::FFF);

    const auto append_group = [&](const auto& self, wxDataViewItem parent, const Placeholders::Group& group) -> void
    {
        if (group.placeholders.empty() && group.subgroups.empty()) {
            return;
        }
        const wxDataViewItem item = m_params_list->AppendGroup(parent, group_name(group.id, key), group_icon(group.id));
        for (const Placeholders::Group& subgroup : group.subgroups) {
            self(self, item, subgroup);
        }
        for (const Placeholders::Placeholder& placeholder : group.placeholders) {
            m_params_list->AppendParam(item, placeholder);
        }
        if (group.id == Placeholders::GroupId::Specific) {
            m_params_list->Expand(item);
        }
    };

    for (const Placeholders::Group& group : m_groups) {
        append_group(append_group, wxDataViewItem(nullptr), group);
    }
}

void EditGCodeDialog::add_selected_value_to_gcode()
{
    const Placeholders::Placeholder* placeholder = m_params_list->GetSelectedPlaceholder();
    if (placeholder == nullptr) {
        return;
    }
    const wxString val = insertion_text(*placeholder);

    m_gcode_editor->WriteText(
        m_gcode_editor->GetInsertionPoint() == m_gcode_editor->GetLastPosition() ? wxS("\n") + val : val
    );

    if (val.Last() == ']') {
        const long new_pos = m_gcode_editor->GetInsertionPoint();
        if (val[val.Len() - 2] == '[') {
            // Put the cursor between the brackets.
            m_gcode_editor->SetInsertionPoint(new_pos - 1);
        } else {
            // Select "current_extruder".
            m_gcode_editor->SetSelection(new_pos - 17, new_pos - 1);
        }
    }

    m_gcode_editor->SetFocus();
}

void EditGCodeDialog::selection_changed(wxDataViewEvent& evt)
{
    wxString label;
    wxString description;

    if (const Placeholders::Placeholder* placeholder = m_params_list->GetSelectedPlaceholder()) {
        wxString type_str = from_u8(placeholder->type_name);
        if (placeholder->shape != Placeholders::ValueShape::Scalar) {
            type_str += wxS("[]");
        }

        if (placeholder->full_label.empty() && placeholder->label.empty()) {
            label = format_wxstr("%1%\n(%2%)", placeholder->key, type_str);
        } else if (!placeholder->full_label.empty() && !placeholder->label.empty()) {
            label = format_wxstr("%1% > %2%\n(%3%)", _(placeholder->full_label), _(placeholder->label), type_str);
        } else {
            label = format_wxstr(
                "%1%\n(%2%)",
                placeholder->label.empty() ? _(placeholder->full_label) : _(placeholder->label),
                type_str
            );
        }

        if (!placeholder->tooltip.empty()) {
            description = get_wraped_wxString(_(placeholder->tooltip), 120);
        }
    }

    m_param_label->SetLabel(label);
    m_param_description->SetLabel(description);

    Layout();
}

void EditGCodeDialog::bind_list_and_button()
{
    m_params_list->Bind(wxEVT_DATAVIEW_SELECTION_CHANGED, &EditGCodeDialog::selection_changed, this);
    m_params_list->Bind(wxEVT_DATAVIEW_ITEM_ACTIVATED, [this](wxDataViewEvent&) { add_selected_value_to_gcode(); });
    m_add_btn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { add_selected_value_to_gcode(); });
}

} // namespace Slic3r::App::WX
