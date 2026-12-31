#include <memory>
#include <qotik/core/Application.h>
#include <qotik/widgets/ListView.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/TableView.h>
#include <qotik/widgets/TreeView.h>

using namespace qotik;

namespace
{
bool checkDefault(ItemView& view)
{
    ItemModel*                       raw      = view.model();
    const std::shared_ptr<ItemModel> original = view.sharedModel();
    if (!dynamic_cast<StringModel*>(raw) || original.get() != raw || view.rowCount())
    {
        return false;
    }

    const auto first = raw->appendRow({"first"});
    if (view.rowCount() != 1 || !view.setCurrentIndex(first))
    {
        return false;
    }

    view.setModel(nullptr);
    return dynamic_cast<StringModel*>(view.model()) && view.model() != raw && view.sharedModel().get() == view.model()
        && !view.rowCount() && !view.currentIndex().isValid() && original->data(first) == "first";
}
} // namespace

int main()
{
    Application app;
    ListView    list;
    TreeView    tree;
    TreeView    other;
    TableView   table;
    if (!checkDefault(list) || !checkDefault(tree) || !checkDefault(table))
    {
        return 1;
    }

    auto                     source   = std::make_shared<StringModel>();
    std::weak_ptr<ItemModel> lifetime = source;
    list.setModel(source);
    tree.setModel(source);
    other.setModel(source);
    table.setModel(source);
    source.reset();

    ItemModel* model = list.model();
    if (lifetime.expired() || model != lifetime.lock().get() || table.sharedModel() != list.sharedModel()
        || !model->setColumnCount(2) || table.columnCount() != 2)
    {
        return 2;
    }

    const auto group = model->appendRow({"group", "A"});
    const auto child = model->appendRow({"child"}, group);
    model->appendRow({"second", "B"});
    const auto cell = model->index(1, 1);
    tree.setExpanded(group, true);
    if (!list.setRootIndex(group) || !list.setCurrentIndex(child) || !tree.setCurrentIndex(group)
        || !table.setCurrentIndex(cell) || !table.model()->setData(group, "edited"))
    {
        return 3;
    }

    if (list.rowCount() != 1 || tree.rowCount() != 3 || other.rowCount() != 2 || table.rowCount() != 2
        || list.currentIndex() != child || tree.currentIndex() != group || table.currentIndex() != cell
        || other.isExpanded(group) || other.currentIndex().isValid() || tree.model()->data(group) != "edited")
    {
        return 4;
    }

    table.setModel(nullptr);
    if (!table.model() || table.model() == model || table.rowCount() || table.currentIndex().isValid())
    {
        return 5;
    }

    // A reset on the old model must not clear the detached view's new selection.
    const auto local = table.model()->appendRow({"local"});
    if (!table.setCurrentIndex(local) || !model->removeRow(0) || list.rootIndex().isValid()
        || list.currentIndex().isValid() || tree.currentIndex().isValid() || tree.rowCount() != 1
        || list.rowCount() != 1 || list.model()->data(model->index(0)) != "second")
    {
        return 6;
    }

    list.setModel(nullptr);
    tree.setModel(nullptr);
    if (lifetime.expired() || other.model() != model)
    {
        return 7;
    }

    other.model()->clear();
    other.setModel(nullptr);
    return lifetime.expired() && table.currentIndex() == local && table.model()->data(local) == "local" ? 0 : 8;
}
