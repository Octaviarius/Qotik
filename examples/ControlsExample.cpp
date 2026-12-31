#include <algorithm>
#include <cstdio>
#include <qotik/core/Application.h>
#include <qotik/gui/FileDialog.h>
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
#include <qotik/widgets/InputDialog.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/ListView.h>
#include <qotik/widgets/MainWindow.h>
#include <qotik/widgets/Menu.h>
#include <qotik/widgets/MessageBox.h>
#include <qotik/widgets/ProgressBar.h>
#include <qotik/widgets/RadioButton.h>
#include <qotik/widgets/ScrollArea.h>
#include <qotik/widgets/Separator.h>
#include <qotik/widgets/Slider.h>
#include <qotik/widgets/Spacer.h>
#include <qotik/widgets/SpinBox.h>
#include <qotik/widgets/Splitter.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/Switch.h>
#include <qotik/widgets/TabWidget.h>
#include <qotik/widgets/TableView.h>
#include <qotik/widgets/TextEdit.h>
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

class Showcase : public MainWindow
{
public:
    explicit Showcase(const std::string& initial = {})
    {
        setTitle("Qotik Controls");
        centralWidget().setLayout<BoxLayout>(Orientation::Vertical, 12, Margins(20, 6, 20, 8));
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
            for (int i = 0; i < tabs.count(); ++i)
            {
                tabs.page(i)->setEnabled(on);
            }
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
        nextStyle->setShortcut(std::make_shared<Shortcut>('T', true));
        addShortcut(nextStyle->shortcut());
        nextStyle->triggered.connect(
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
        SizePolicy minimum;
        minimum.minimum = {760, 410};
        area.content().setSizePolicy(minimum);
        area.setAutoFit(true);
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
            static const char*
                hints[] = {"F2 edits a cell.   Enter saves.   Esc cancels.   Ctrl+T cycles styles.",
                           "Drag the divider.   Edit the name or change the preview.",
                           "Click a button or press Space.   Toggle the check boxes to change the available actions.",
                           "Edit the fields and choose a priority to update the preview.",
                           "Type a percentage, use the arrows or drag the slider.   All four values stay in sync.",
                           "Scroll the canvas horizontally and vertically to reach the last cell.",
                           "Type a project prefix to jump to the matching row.",
                           "Select a cell and use F2 to edit the shared model.",
                           "Press Right to expand a branch and Left to collapse it.",
                           "Compare enabled and disabled controls in the current style."};
            if (index >= 0 && index < int(sizeof(hints) / sizeof(*hints)))
            {
                statusBar().setText(hints[index]);
            }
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
        buildPages();
        auto& view     = menuBar().addMenu("View", 'V');
        auto  previous = view.addAction("Previous tab");
        auto  next     = view.addAction("Next tab");
        previous->triggered.connect(
            [this] { tabs.setCurrentIndex((tabs.currentIndex() + tabs.count() - 1) % tabs.count()); });
        next->triggered.connect([this] { tabs.setCurrentIndex((tabs.currentIndex() + 1) % tabs.count()); });
        view.addAction(nextStyle);
        auto& project = menuBar().addMenu("Project", 'P');
        project.addAction("New project")->triggered.connect([this] {
            tabs.setCurrentIndex(0);
            input.setFocus();
            input.selectAll();
        });

        auto& dialogs = menuBar().addMenu("Dialogs", 'D');
        dialogs.addAction("Rename project")->triggered.connect([this] {
            rename.setTitle("Project");
            rename.open(*this, "New project name", projectField.text());
        });

        rename.finished.connect([this](bool ok) {
            if (ok)
            {
                projectField.setText(rename.text());
                tabs.setCurrentIndex(1);
            }
        });

        dialogs.addAction("Reset counter")->triggered.connect([this] {
            question.setText("Reset the button counter?");
            question.open(*this);
        });

        question.finished.connect([this](bool ok) {
            if (ok)
            {
                reset.click();
            }
        });

        dialogs.addAction("Open file")->triggered.connect([this] {
            if (!picker.open(*this, FileDialog::Mode::Open))
            {
                statusBar().showMessage("File picker unavailable");
            }
        });

        dialogs.addAction("Save as")->triggered.connect([this] {
            if (!picker.open(*this, FileDialog::Mode::Save))
            {
                statusBar().showMessage("File picker unavailable");
            }
        });

        picker.finished.connect(
            [this](const std::string& path) { statusBar().showMessage(path.empty() ? "Cancelled" : path); });

        toolBar().addAction(previous);
        toolBar().addAction(next);
        toolBar().addSeparator();
        toolBar().addAction(nextStyle);
        contextMenu.addAction(nextStyle);
        auto& pages = contextMenu.addMenu("Go to");
        pages.addAction("Controls")->triggered.connect([this] { tabs.setCurrentIndex(0); });
        pages.addAction("Containers")->triggered.connect([this] { tabs.setCurrentIndex(1); });
        contextMenuRequested.connect([this](Widget*, Point point) {
            contextMenu.showAt({
                point,
                {1, 1}
            });
        });

        statusBar().setText("F2 edits a cell.   Enter saves.   Esc cancels.   Ctrl+T cycles styles.");

        resize(1000, 740);
    }

    bool verify()
    {
        const auto names = StyleRegistry::names();
        resize(1000, 740);
        for (int i = 0; i < int(names.size()); ++i)
        {
            for (int page = 0; page < tabs.count(); ++page)
            {
                tabs.setCurrentIndex(page);
                styles.setCurrentIndex(i);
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

                    std::vector<Widget*> samples = {&input,
                                                    &active,
                                                    &planned,
                                                    &submit,
                                                    &slider,
                                                    &progress,
                                                    &position,
                                                    &list,
                                                    &table,
                                                    &tree};
                    if (page > 0)
                    {
                        samples = {tabs.page(page)};
                    }

                    if (page == 1)
                    {
                        samples = {&profile, &preview, &mode, &projectField, &summary};
                    }

                    if (page == 2)
                    {
                        samples = {&increment, &reset, &allowCount, &allowReset, &allowPresets, &presets};
                    }

                    if (page == 3)
                    {
                        samples = {&subject, &ownerField, &priority, &taskPreview};
                    }

                    if (page == 4)
                    {
                        samples = {&rangeSlider, &rangeProgress, &rangeBar, &percentage};
                    }

                    if (page == 5)
                    {
                        samples = {&canvas.horizontalBar(), &canvas.verticalBar()};
                    }

                    if (page == 10)
                    {
                        if (noteTitle.size().height() != noteTitle.sizeHint().height()
                            || noteBody.size().height() <= noteTitle.size().height())
                        {
                            return false;
                        }

                        samples = {&noteTitle, &noteBody};
                    }

                    samples.push_back(&menuBar());
                    samples.push_back(&toolBar());
                    samples.push_back(&statusBar());
                    samples.push_back(&enabled);
                    samples.push_back(&styles);
                    if (tabs.tabBar().tabRect(page).isEmpty())
                    {
                        return false;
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

        if (tabs.count() != 11)
        {
            return false;
        }

        tabs.setCurrentIndex(0);
        resize(640, 420);
        root().activateLayout();
        return area.horizontalBar().isVisible() && area.verticalBar().isVisible();
    }

    bool check()
    {
        percentage.stepUp();
        if (rangeSlider.value() != 43 || rangeProgress.value() != 43 || rangeBar.value() != 43)
        {
            return false;
        }

        rangeBar.setValue(42);
        if (percentage.value() != 42)
        {
            return false;
        }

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
    void buildPages()
    {
        tabs.addTab(buttons, "Buttons");
        tabs.addTab(fields, "Inputs");
        tabs.addTab(ranges, "Ranges");
        tabs.addTab(canvas, "Scroll");
        tabs.addTab(namesView, "List");
        tabs.addTab(dataView, "Table");
        tabs.addTab(hierarchy, "Tree");
        tabs.addTab(states, "States");

        tabs.addTab(notes, "Editor");
        notes.setLayout<BoxLayout>(Orientation::Vertical, 12, Margins(12, 12, 12, 12));
        noteTitle.setPlaceholderText("Document title");
        noteTitle.setMaxLength(80);

        SizePolicy titlePolicy;
        titlePolicy.vertical = Policy::Fixed;
        noteTitle.setSizePolicy(titlePolicy);

        noteBody.setPlaceholderText("Start writing...");
        noteBody.setText(u8"Qotik TextEdit\n\nEdit this document or select a few words with the mouse. "
                         u8"Long lines wrap automatically as you resize the window.\n\n"
                         u8"Shift + arrows    Extend selection\nCtrl + Z    Undo\nCtrl + Y    Redo\n\n"
                         u8"Unicode    \u041f\u0440\u0438\u0432\u0435\u0442   \u00b7   \u65e5\u672c\u8a9e");
        noteBody.setSelection(0, 14);

        buttons.setTitle("Actions");
        buttons.content().setLayout<FormLayout>(16, Margins(12, 12, 12, 12));
        allowCount.setText("Allow changes");
        allowCount.setChecked(true);
        allowCount.toggled.connect([this](bool on) { increment.setEnabled(on); });
        increment.setText("Increment");
        allowReset.setText("Allow reset");
        allowReset.setChecked(true);
        allowReset.toggled.connect([this](bool on) { reset.setEnabled(on); });
        reset.setText("Reset");
        allowPresets.setText("Allow presets");
        allowPresets.setChecked(true);
        allowPresets.toggled.connect([this](bool on) { presets.setEnabled(on); });
        presets.setText("Set count");
        presets.setMenu(&counts);
        for (int value : {0, 10, 100})
        {
            counts.addAction(std::to_string(value))->triggered.connect([this, value] {
                clicks = value;
                counter.setText("Count   " + std::to_string(clicks));
            });
        }

        counter.setText("Count   0");
        increment.clicked.connect([this] { counter.setText("Count   " + std::to_string(++clicks)); });
        reset.clicked.connect([this] {
            clicks = 0;
            counter.setText("Count   0");
        });

        fields.setTitle("Task details");
        fields.content().setLayout<FormLayout>(14, Margins(12, 12, 12, 12));
        subjectLabel.setText("Task");
        subject.setText("Review designs");
        ownerLabel.setText("Owner");
        ownerField.setText("Design team");
        priorityLabel.setText("Priority");
        priority.setItems({"Normal", "High", "Low"});
        subject.textChanged.connect([this](const std::string&) { updateSummary(); });
        ownerField.textChanged.connect([this](const std::string&) { updateSummary(); });
        priority.currentIndexChanged.connect([this](int) { updateSummary(); });
        updateSummary();

        ranges.setTitle("Synchronized values");
        ranges.content().setLayout<BoxLayout>(Orientation::Vertical, 18, Margins(16, 16, 16, 16));
        percentage.setRange(rangeSlider.minimum(), rangeSlider.maximum());
        percentage.valueChanged.connect([this](int value) { rangeSlider.setValue(value); });
        rangeSlider.valueChanged.connect([this](int value) {
            percentage.setValue(value);
            rangeBar.setValue(value);
            rangeProgress.setValue(value);
            rangeLabel.setText(std::to_string(value) + "%");
        });

        rangeBar.setPageSize(30);
        rangeBar.valueChanged.connect([this](int value) { rangeSlider.setValue(value); });
        rangeSlider.setValue(42);

        canvas.content().setLayout<GridLayout>(8, 14, Margins(18, 18, 18, 18));
        SizePolicy tile;
        tile.minimum = {146, 62};
        for (int row = 0; row < 12; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                auto* cell = new CheckBox(&canvas.content());
                cell->setSizePolicy(tile);
                cell->setText(std::string(1, char('A' + col)) + std::to_string(row + 1));
                cell->setChecked((col + row) % 3 == 0);
            }
        }

        canvas.setAutoFit(true);
        namesView.setModel(model);
        dataView.setModel(model);
        hierarchy.setModel(model);
        hierarchy.setExpanded(model->index(0), true);
        namesView.setCurrentIndex(model->index(1));
        dataView.setCurrentIndex(model->index(2, 1));
        hierarchy.setCurrentIndex(model->index(0));

        states.setTitle("Interaction states");
        states.content().setLayout<GridLayout>(2, 18, Margins(16, 16, 16, 16));
        for (bool disabled : {false, true})
        {
            auto* panel = new Widget(&states.content());
            panel->setLayout<BoxLayout>(Orientation::Vertical, 18, Margins(12, 12, 12, 12));
            auto* button = new Button(panel);
            button->setText(disabled ? "Disabled" : "Enabled");
            auto* check = new CheckBox(panel);
            check->setText("Checked");
            check->setChecked(true);
            auto* mixed = new CheckBox(panel);
            mixed->setText("Mixed selection");
            mixed->setCheckState(CheckState::PartiallyChecked);
            auto* field = new LineEdit(panel);
            field->setText("Sample text");
            auto* choice = new ComboBox(panel);
            choice->setItems({"First option", "Second option"});
            auto* volume = new Slider(panel);
            volume->setValue(65);
            new Spacer(Orientation::Vertical, 1, panel);
            panel->setEnabled(!disabled);
        }
    }

    void updateSummary()
    {
        taskPreview.setText(subject.text() + "   /   " + ownerField.text() + "   /   " + priority.currentText());
    }

    void applyStyle()
    {
        auto next = StyleRegistry::create(styles.currentText());
        next.swap(theme);
        root().setStyle(theme.get());
        rename.root().setStyle(theme.get());
        question.root().setStyle(theme.get());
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
        statusBar().showMessage("Project added");
    }

    Menu contextMenu {&root()};

    RadioGroup                   status;
    CommonStyle                  heading;
    std::unique_ptr<Style>       theme;
    std::shared_ptr<StringModel> model;
    InputDialog                  rename;
    MessageBox                   question {MessageBox::Kind::Question};
    FileDialog                   picker;
    Widget                       header {&centralWidget()};
    Label                        title {&header};
    Spacer                       space {Orientation::Horizontal, 1, &header};
    CheckBox                     enabled {&header};
    ComboBox                     styles {&header};
    std::shared_ptr<Action>      nextStyle = std::make_shared<Action>("Next style");
    TabWidget                    tabs {&centralWidget()};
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
    GroupBox                     buttons, fields, ranges;
    CheckBox                     allowCount {&buttons.content()};
    Button                       increment {&buttons.content()};
    CheckBox                     allowReset {&buttons.content()};
    Button                       reset {&buttons.content()};
    Switch                       allowPresets {&buttons.content()};
    Button                       presets {&buttons.content()};
    Menu                         counts {&presets};
    Label                        counter {&buttons.content()};
    int                          clicks = 0;
    Label                        subjectLabel {&fields.content()};
    LineEdit                     subject {&fields.content()};
    Label                        ownerLabel {&fields.content()};
    LineEdit                     ownerField {&fields.content()};
    Label                        priorityLabel {&fields.content()};
    ComboBox                     priority {&fields.content()};
    Label                        taskPreview {&fields.content()};
    Label                        rangeLabel {&ranges.content()};
    SpinBox<int>                 percentage {&ranges.content()};
    Slider                       rangeSlider {&ranges.content()};
    Separator                    line {&ranges.content()};
    ProgressBar                  rangeProgress {&ranges.content()};
    ScrollBar                    rangeBar {&ranges.content(), Orientation::Horizontal};
    Spacer                       rangeSpace {Orientation::Vertical, 1, &ranges.content()};
    ScrollArea                   canvas;
    ListView                     namesView;
    TableView                    dataView;
    TreeView                     hierarchy;
    GroupBox                     states;

    Widget   notes;
    LineEdit noteTitle {&notes};
    TextEdit noteBody {&notes};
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
