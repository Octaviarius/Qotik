#include <algorithm>
#include <cstdio>
#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/Action.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/CheckBox.h>
#include <qotik/widgets/ComboBox.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/FormLayout.h>
#include <qotik/widgets/Frame.h>
#include <qotik/widgets/GridLayout.h>
#include <qotik/widgets/GroupBox.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/ListView.h>
#include <qotik/widgets/ProgressBar.h>
#include <qotik/widgets/RadioButton.h>
#include <qotik/widgets/ScrollArea.h>
#include <qotik/widgets/Slider.h>
#include <qotik/widgets/Spacer.h>
#include <qotik/widgets/Splitter.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/TabWidget.h>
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
    explicit Showcase(const std::string& initial = {})
    {
        setTitle("Qotik Controls");
        root().setLayout<BoxLayout>(Orientation::Vertical, 14, Margins(24, 18, 24, 16));
        area.content().setLayout<BoxLayout>(Orientation::Vertical, 16, Margins(4, 4, 4, 4));
        header.setLayout<BoxLayout>(Orientation::Horizontal, 12);
        SizePolicy naturalHeight;
        naturalHeight.vertical = Policy::Fixed;
        header.setSizePolicy(naturalHeight);
        styles.setSizePolicy(naturalHeight);
        heading.font = Font("Segoe UI", 25);
        heading.font.setBold(true);
        title.setText("Widget gallery");
        enabled.setText("Enable controls");
        enabled.setChecked(true);
        enabled.toggled.connect([this](bool on) {
            area.setEnabled(on);
            panes.setEnabled(on);
        });

        title.setStyle(&heading);
        const auto names = StyleRegistry::names();
        styles.setItems(names);
        const auto match = std::find(names.begin(), names.end(), initial);
        if (match != names.end())
        {
            styles.setCurrentIndex(int(match - names.begin()));
        }

        styles.currentIndexChanged.connect([this](int) { applyStyle(); });
        applyStyle();

        controls.setLayout<GridLayout>(3, 14, Margins(18, 16, 18, 16));
        controls.setSizePolicy(naturalHeight);
        input.setText("New project");
        submit.setText("Add project");
        submit.setMnemonic('A');
        submit.setToolTip("Add project (Alt+A)");
        styles.setToolTip("Next style (Ctrl+T)");
        input.setToolTip("Project name (Alt+N)");
        input.setMnemonic('N');
        group.setLayout<BoxLayout>(Orientation::Horizontal, 12);
        active.setText("Active");
        planned.setText("Planned");
        active.setChecked(true);
        slider.valueChanged.connect([this](int value) {
            progress.setValue(value);
            percent.setText("Completion   " + std::to_string(value) + "%");
        });

        position.setPageSize(25);
        position.valueChanged.connect([this](int value) { slider.setValue(value); });
        slider.valueChanged.connect([this](int value) { position.setValue(value); });
        slider.setValue(65);
        nextStyle.setShortcut(std::make_shared<Shortcut>('T', true));
        addShortcut(nextStyle.shortcut());
        nextStyle.triggered.connect(
            [this] { styles.setCurrentIndex((styles.currentIndex() + 1) % int(StyleRegistry::names().size())); });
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
        tabs.setSizePolicy(growing);
        tabs.addTab(area, "Controls");
        tabs.addTab(panes, "Containers");
        panes.first().setLayout<BoxLayout>(Orientation::Vertical, 0, Margins(0, 4, 12, 4));
        panes.second().setLayout<BoxLayout>(Orientation::Vertical, 0, Margins(12, 4, 0, 4));
        profile.setTitle("Project settings");
        profile.content().setLayout<FormLayout>(12);
        projectName.setText("Name");
        projectField.setText("Atlas");
        modeLabel.setText("Show");
        mode.setItems({"Summary", "Project list"});
        preview.setTitle("Preview");
        preview.content().setLayout<BoxLayout>(Orientation::Vertical, 0);
        cards.addPage(summary);
        cards.addPage(projectList);
        summary.setAlignment(Alignment::Center);
        summary.setText(projectField.text());
        mode.currentIndexChanged.connect([this](int i) { cards.setCurrentIndex(i); });
        projectField.textChanged.connect([this](const std::string& text) { summary.setText(text); });
        tabs.currentChanged.connect([this](int index) {
            hint.setText(index == 1 ? "Drag the divider.   Edit the name or change the preview." :
                                      "F2 edits a cell.   Enter saves.   Esc cancels.   Ctrl+T cycles styles.");
        });

        model = std::make_shared<StringModel>(2);
        for (const auto* name : {"Atlas", "Orion", "Vega", "Polaris", "Luna", "Gemini", "Aurora", "Artemis", "Apollo"})
        {
            auto project = model->appendRow({name, model->rowCount() < 4 ? "Active" : "Planned"});
            model->appendRow({"Design"}, project);
            model->appendRow({"Build"}, project);
            model->appendRow({"Review"}, project);
        }

        list.setModel(model);
        projectList.setModel(model);
        table.setModel(model);
        tree.setModel(model);
        tree.setExpanded(model->index(0), true);
        list.setCurrentIndex(model->index(0));
        hint.setText("F2 edits a cell.   Enter saves.   Esc cancels.   Ctrl+T cycles styles.");
        fixedHeight(hint, 24);
        resize(980, 660);
    }

    void layoutWidgets() override
    {
        root().activateLayout();
        const auto viewport = area.size();
        const int  width    = (std::max)(viewport.width(), 760);
        const int  height   = (std::max)(viewport.height(),
                                         controls.preferredSize().height() + position.preferredSize().height() + 238);
        area.setContentSize({width, height});
    }

    bool verify()
    {
        const auto names = StyleRegistry::names();
        resize(980, 660);
        for (int i = 0; i < int(names.size()); ++i)
        {
            for (int page = 0; page < tabs.count(); ++page)
            {
                tabs.setCurrentIndex(page);
                styles.setCurrentIndex(i);
                layoutWidgets();
                root().activateLayout();
                if (styles.currentText() != names[i] || &list.style() != theme.get()
                    || (!page && area.verticalBar().isVisible()))
                {
                    return false;
                }

                for (int scale : {4, 5, 6, 8})
                {
                    const int w = rect().width() * scale / 4, h = rect().height() * scale / 4;
                    Image     target(Size(w + 8, h + 8));
                    {
                        Painter painter(target);
                        painter.clear(Color::Transparent);
                        painter.translate(4, 4);
                        painter.scale(scale / 4.f, scale / 4.f);
                        render(painter);
                    }

                    for (int y = 0; y < h + 8; ++y)
                    {
                        if (target.pixel({2, y}).alpha() || target.pixel({w + 5, y}).alpha())
                        {
                            return false;
                        }
                    }

                    for (int x = 0; x < w + 8; ++x)
                    {
                        if (target.pixel({x, 2}).alpha() || target.pixel({x, h + 5}).alpha())
                        {
                            return false;
                        }
                    }

                    std::vector<Widget*> samples = {&enabled,
                                                    &styles,
                                                    &input,
                                                    &active,
                                                    &planned,
                                                    &submit,
                                                    &slider,
                                                    &progress,
                                                    &position,
                                                    &list,
                                                    &table,
                                                    &tree};
                    if (page == 1)
                    {
                        samples = {&profile, &preview, &mode, &projectField, &summary};
                    }

                    for (auto* sample : samples)
                    {
                        const auto origin = sample->mapToWindow({});
                        const Rect bounds(origin, sample->size());
                        if (bounds.isEmpty() || bounds.intersected(root().rect()) != bounds)
                        {
                            return false;
                        }

                        const int  x0 = 4 + bounds.x() * scale / 4, y0 = 4 + bounds.y() * scale / 4;
                        const auto background = target.pixel({x0, y0});
                        bool       varied     = false;
                        for (int y = y0; !varied && y < 4 + bounds.bottom() * scale / 4; y += 2)
                        {
                            for (int x = x0; x < 4 + bounds.right() * scale / 4; x += 2)
                            {
                                if (target.pixel({x, y}) != background)
                                {
                                    varied = true;
                                    break;
                                }
                            }
                        }

                        if (!varied)
                        {
                            std::fprintf(stderr,
                                         "%s: blank control at %d,%d, scale %d/4\n",
                                         names[i].c_str(),
                                         x0,
                                         y0,
                                         scale);
                            return false;
                        }
                    }
                }
            }
        }

        tabs.setCurrentIndex(0);
        resize(640, 420);
        layoutWidgets();
        root().activateLayout();
        return area.horizontalBar().isVisible() && area.verticalBar().isVisible();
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
    CheckBox                     enabled {&header};
    ComboBox                     styles {&header};
    Action                       nextStyle {"Next style"};
    TabWidget                    tabs {&root()};
    ScrollArea                   area;
    Splitter                     panes;
    GroupBox                     profile {&panes.first()}, preview {&panes.second()};
    Label                        projectName {&profile.content()};
    LineEdit                     projectField {&profile.content()};
    Label                        modeLabel {&profile.content()};
    ComboBox                     mode {&profile.content()};
    StackedWidget                cards {&preview.content()};
    Label                        summary;
    ListView                     projectList;
    Frame                        controls {&area.content()};
    LineEdit                     input {&controls};
    Widget                       group {&controls};
    RadioButton                  active {status, &group}, planned {status, &group};
    Button                       submit {&controls};
    Slider                       slider {&controls};
    ProgressBar                  progress {&controls};
    Label                        percent {&controls};
    ScrollBar                    position {&area.content(), Orientation::Horizontal};
    Widget                       views {&area.content()};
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
    Showcase    window(argc == 2 ? argv[1] : "");
    if (argc == 2 && std::string(argv[1]) == "--verify")
    {
        return window.verify() ? 0 : 2;
    }

    window.show();
    if (argc == 2 && std::string(argv[1]) == "--smoke")
    {
        app.eventLoop().post([&]() { app.quit(window.check() ? 0 : 1); });
    }

    return app.exec();
}
