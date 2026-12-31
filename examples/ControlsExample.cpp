#include <qotik/core/Application.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/ComboBox.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/Frame.h>
#include <qotik/widgets/GridLayout.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/ListView.h>
#include <qotik/widgets/ProgressBar.h>
#include <qotik/widgets/RadioButton.h>
#include <qotik/widgets/Slider.h>
#include <qotik/widgets/Spacer.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/TableView.h>
#include <qotik/widgets/TreeView.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

namespace
{
void fixedHeight(Widget& widget, int height)
{
    SizePolicy policy;
    policy.minimum  = {0, height};
    policy.vertical = Policy::Fixed;
    policy.maximum.setHeight(height);
    widget.setSizePolicy(policy);
}

class Showcase : public WidgetWindow
{
public:
    Showcase()
    {
        setTitle("Qotik Controls");
        root().setLayout<BoxLayout>(Orientation::Vertical, 16, Margins(28, 24, 28, 20));
        header.setLayout<BoxLayout>(Orientation::Horizontal, 12);
        SizePolicy naturalHeight;
        naturalHeight.vertical = Policy::Fixed;
        header.setSizePolicy(naturalHeight);
        styles.setSizePolicy(naturalHeight);
        heading.font = Font("Segoe UI", 25);
        heading.font.setBold(true);
        title.setText("Project browser");
        title.setStyle(&heading);
        styles.setItems(StyleRegistry::names());
        styles.currentIndexChanged.connect([this](int) { applyStyle(); });
        applyStyle();

        controls.setLayout<GridLayout>(3, 14, Margins(18, 16, 18, 16));
        controls.setSizePolicy(naturalHeight);
        input.setText("New project");
        submit.setText("Add project");
        group.setLayout<BoxLayout>(Orientation::Horizontal, 12);
        active.setText("Active");
        planned.setText("Planned");
        active.setChecked(true);
        slider.valueChanged.connect([this](int value) {
            progress.setValue(value);
            percent.setText("Completion   " + std::to_string(value) + "%");
        });

        slider.setValue(65);
        submit.clicked.connect([this]() { append(); });
        input.accepted.connect([this]() { append(); });

        fixedHeight(listLabel, 24);
        fixedHeight(tableLabel, 24);
        fixedHeight(treeLabel, 24);
        listLabel.setText("Projects");
        tableLabel.setText("Name / Status");
        treeLabel.setText("Tasks");
        views.setLayout<GridLayout>(3, 14);
        SizePolicy growing;
        growing.vertical = Policy::Expanding;
        views.setSizePolicy(growing);
        model = std::make_shared<StringModel>(2);
        for (const auto* name : {"Atlas", "Orion", "Vega", "Polaris", "Luna", "Gemini", "Aurora", "Artemis", "Apollo"})
        {
            auto project = model->appendRow({name, model->rowCount() < 4 ? "Active" : "Planned"});
            model->appendRow({"Design"}, project);
            model->appendRow({"Build"}, project);
            model->appendRow({"Review"}, project);
        }

        list.setModel(model);
        table.setModel(model);
        tree.setModel(model);
        tree.setExpanded(model->index(0), true);
        list.setCurrentIndex(model->index(0));
        hint.setText(
            "Select a cell and press F2 to edit.   Enter saves, Esc cancels.   Use the arrow keys to navigate.");
        fixedHeight(hint, 24);
        resize(900, 600);
    }

    bool check()
    {
        input.setText("Test");
        submit.click();
        if (list.rowCount() != 10 || table.rowCount() != 10 || tree.rowCount() != 13 || list.size().isEmpty())
        {
            return false;
        }

        auto cell = model->index(0);
        if (!table.edit(cell))
        {
            return false;
        }

        textInputEvent("Updated");
        keyPressEvent({KeyEvent::Enter, false, false, false, false});
        return list.model()->data(cell) == "Updated" && tree.model()->data(cell) == "Updated" && progress.value() == 65;
    }

private:
    void applyStyle()
    {
        auto next = StyleRegistry::create(styles.currentText());
        next.swap(theme);
        root().setStyle(theme.get());
        title.setPalette(&theme->defaultPalette());
    }

    void append()
    {
        if (input.text().empty())
        {
            return;
        }

        auto row = model->appendRow({input.text(), active.isChecked() ? "Active" : "Planned"});
        list.setCurrentIndex(row);
        table.setCurrentIndex(row);
        tree.setCurrentIndex(row);
        input.selectAll();
    }

    RadioGroup                   status;
    CommonStyle                  heading;
    std::unique_ptr<Style>       theme;
    std::shared_ptr<StringModel> model;
    Widget                       header {&root()};
    Label                        title {&header};
    Spacer                       space {Orientation::Horizontal, 1, &header};
    ComboBox                     styles {&header};
    Frame                        controls {&root()};
    LineEdit                     input {&controls};
    Widget                       group {&controls};
    RadioButton                  active {status, &group}, planned {status, &group};
    Button                       submit {&controls};
    Slider                       slider {&controls};
    ProgressBar                  progress {&controls};
    Label                        percent {&controls};
    Widget                       views {&root()};
    Label                        listLabel {&views}, tableLabel {&views}, treeLabel {&views};
    ListView                     list {&views};
    TableView                    table {&views};
    TreeView                     tree {&views};
    Label                        hint {&root()};
};
} // namespace

int main(int argc, char** argv)
{
    Application app;
    Showcase    window;
    window.show();
    if (argc == 2 && std::string(argv[1]) == "--smoke")
    {
        app.eventLoop().post([&]() { app.quit(window.check() ? 0 : 1); });
    }

    return app.exec();
}
