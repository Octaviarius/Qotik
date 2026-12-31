#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/ComboBox.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/TableView.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

namespace
{
class Probe : public ComboBox
{
public:
    using ComboBox::ComboBox;
    using ComboBox::keyPressEvent;
    using ComboBox::styleOption;

    Size sizeHint() const override
    {
        return {100 + static_cast<int>(currentText().size()), 36};
    }
};

class CountingModel : public StringModel
{
public:
    std::string data(ModelIndex cell) const override
    {
        ++reads;
        return StringModel::data(cell);
    }

    mutable int reads = 0;
};

bool checkSharing()
{
    TableView table;
    Probe     box;
    if (!box.model() || box.currentIndex() != -1 || !box.currentText().empty() || box.model() == table.model())
    {
        return false;
    }

    std::vector<std::string> changes;
    box.currentIndexChanged.connect([&](int) { changes.push_back(box.currentText()); });
    box.model()->appendRow({"local"});
    const auto local = box.sharedModel();
    table.model()->setColumnCount(2);
    const auto first = table.model()->appendRow({"A", "ignored"});
    const auto child = table.model()->appendRow({"child"}, first);
    const auto last  = table.model()->appendRow({"B"});
    box.setModel(table.sharedModel());
    local->clear();
    if (box.currentText() != "A" || box.model() != table.model() || changes.size() != 1)
    {
        return false;
    }

    table.model()->setData(child, "other");
    table.model()->setData(table.model()->index(0, 1), "hidden");
    if (box.currentText() != "A" || !table.setCurrentIndex(first))
    {
        return false;
    }

    box.setCurrentIndex(1);
    const auto before = box.preferredSize();
    table.model()->setData(last, "edited");
    if (box.preferredSize().width() <= before.width())
    {
        return false;
    }

    box.setModel(box.sharedModel());
    const auto option = box.styleOption();
    if (box.currentText() != "edited" || !option.text || *option.text != "edited" || table.currentIndex() != first)
    {
        return false;
    }

    box.setCurrentIndex(-1);
    table.model()->appendRow({"C"});
    if (box.currentIndex() != -1)
    {
        return false;
    }

    box.setCurrentIndex(1);
    table.model()->removeRow(0);
    box.setItems({"private", "values"});
    if (box.model() == table.model() || table.model()->data(table.model()->index(0)) != "edited"
        || box.currentText() != "private")
    {
        return false;
    }

    table.model()->clear();
    auto shared = box.sharedModel();
    box.setModel(nullptr);
    if (!box.model() || box.model() == shared.get() || box.currentIndex() != -1 || box.model()->rowCount())
    {
        return false;
    }

    box.model()->appendRow({"new"});
    return changes == std::vector<std::string>({"local", "B", "", "edited", "edited", "", "new"});
}

bool checkPopup()
{
    WidgetWindow host;
    host.resize(320, 360);
    Probe box(&host.root());
    box.resize({160, 36});
    auto model = std::make_shared<CountingModel>();
    model->appendRows(std::vector<std::vector<std::string>>(1000, {"item"}));
    box.setModel(model);
    if (model->reads > 1)
    {
        return false;
    }

    box.setFocus();
    const KeyEvent enter {KeyEvent::Enter, false, false, false, false};
    box.keyPressEvent(enter);
    model->setData(model->index(1), "changed");
    model->appendRow({"tail"});
    model->reads = 0;
    Image output(host.size());
    {
        Painter painter(output);
        host.render(painter);
    }

    if (!box.isOpen() || model->reads == 0 || model->reads > 9)
    {
        return false;
    }

    box.keyPressEvent({KeyEvent::Down, false, false, false, false});
    box.keyPressEvent(enter);
    if (box.currentText() != "changed" || box.isOpen())
    {
        return false;
    }

    box.keyPressEvent(enter);
    model->clear();
    if (box.isOpen() || box.currentIndex() != -1 || !box.currentText().empty())
    {
        return false;
    }

    model->appendRow({"restored"});
    box.keyPressEvent(enter);
    box.setModel(nullptr);
    return !box.isOpen() && box.currentIndex() == -1;
}
} // namespace

int main()
{
    Application app;
    if (!checkSharing())
    {
        return 1;
    }

    return checkPopup() ? 0 : 2;
}
