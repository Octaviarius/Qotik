#include <qotik/gui/Painter.h>
#include <qotik/widgets/ItemView.h>
namespace qotik
{
namespace
{
    class CellEditor : public LineEdit
    {
    public:
        using LineEdit::LineEdit;

    protected:
        void focusOutEvent() override
        {
            setVisible(false);
        }
    };
} // namespace
ItemView::ItemView(Widget* parent)
    : Widget(parent)
{
    delegate = std::make_shared<ItemDelegate>();
    setFocusable(true);
}

ItemView::~ItemView() = default;
void ItemView::setModel(std::shared_ptr<ItemModel> next)
{
    if (source == next)
    {
        return;
    }

    dataConnection.disconnect();
    insertConnection.disconnect();
    resetConnection.disconnect();
    source = std::move(next);
    if (source)
    {
        dataConnection   = source->dataChanged.connect([this](ModelIndex index) { update(visualRect(index)); });
        insertConnection = source->rowsInserted.connect([this]() { refresh(false); });
        resetConnection  = source->reset.connect([this]() { refresh(true); });
    }

    refresh(true);
}

void ItemView::refresh(bool reset)
{
    if (reset)
    {
        setCurrentIndex({});
    }

    setFirstRow(reset ? 0 : first);
    update();
}

void ItemView::setFirstRow(int row)
{
    const int page = (std::max)(1, size().height() / rowHeight());
    const int next = (std::max)(0, (std::min)(row, rowCount() - page));
    if (next == first)
    {
        return;
    }

    if (input)
    {
        input->setVisible(false);
    }

    first = next;
    update();
}

void ItemView::wheelEvent(const WidgetMouseEvent& e)
{
    const long long amount = remainder + static_cast<long long>(e.wheelDelta);
    remainder              = static_cast<int>(amount % 120);
    setFirstRow(static_cast<int>((std::min<long long>)(INT_MAX, first - amount / 120)));
}

Rect ItemView::bounds(int row, int column) const
{
    const int       columns = columnCount();
    const long long width   = size().width();
    const int       left    = static_cast<int>(width * column / columns);
    return {left, (row - first) * rowHeight(), static_cast<int>(width * (column + 1) / columns) - left, rowHeight()};
}

ModelIndex ItemView::indexAt(Point p) const
{
    if (!model() || !rect().contains(p) || columnCount() < 1)
    {
        return {};
    }

    const int row    = first + p.y() / rowHeight();
    const int column = static_cast<int>(((static_cast<long long>(p.x()) + 1) * columnCount() - 1) / size().width());
    return row < rowCount() ? cell(row, column) : ModelIndex();
}

Rect ItemView::visualRect(ModelIndex index) const
{
    if (!index.isValid() || index.model != model() || index.column >= columnCount())
    {
        return {};
    }

    const int row = rowFor(index);
    if (row < first || row >= rowCount() || row - first > size().height() / rowHeight()
        || cell(row, index.column) != index)
    {
        return {};
    }

    return bounds(row, index.column).intersected(rect());
}

void ItemView::paintEvent(Painter& p)
{
    StyleOption option;
    initStyleOption(option);
    style().drawControl(p, viewControl(), option);
    for (int row = first; row < rowCount() && (row - first) * rowHeight() < size().height(); ++row)
    {
        for (int column = 0; column < columnCount(); ++column)
        {
            const auto area = bounds(row, column);
            if (!p.clipRect().intersected(RectF(area)).isEmpty())
            {
                drawCell(p, area, cell(row, column));
            }
        }
    }
}

void ItemView::drawCell(Painter& p, Rect area, ModelIndex index) const
{
    auto flags = states();
    flags.setFlag(State::Selected, current == index);
    flags.setFlag(State::Focused, current == index && hasFocus());
    p.save();
    p.intersectClipRect(area);
    StyleContext context;
    initStyleOption(context);
    context.rect   = area;
    context.states = flags;
    delegate->paint(p, style(), context, index);
    p.restore();
}

bool ItemView::setCurrentIndex(ModelIndex index)
{
    if (index != ModelIndex())
    {
        if (!index.isValid() || index.model != model() || index.column >= columnCount())
        {
            return false;
        }

        const int row = rowFor(index);
        if (row < 0 || row >= rowCount() || cell(row, index.column) != index)
        {
            return false;
        }

        const int page = (std::max)(1, size().height() / rowHeight());
        if (row < first)
        {
            setFirstRow(row);
        }
        else if (row - first >= page)
        {
            setFirstRow(row - page + 1);
        }
    }

    if (current != index)
    {
        if (input)
        {
            input->setVisible(false);
        }

        current = index;
        update();
        currentChanged(current);
    }

    return true;
}

void ItemView::mousePressEvent(const WidgetMouseEvent& event)
{
    if (event.button == MouseButton::Left)
    {
        setCurrentIndex(indexAt(event.position));
    }
}

void ItemView::keyPressEvent(const KeyEvent& event)
{
    if (!rowCount() || !columnCount())
    {
        return;
    }

    int row    = current.isValid() ? rowFor(current) : 0;
    int column = current.isValid() ? current.column : 0;
    switch (event.key)
    {
        case KeyEvent::Up:
            --row;
            break;
        case KeyEvent::Down:
            if (current.isValid())
            {
                ++row;
            }

            break;
        case KeyEvent::Left:
            --column;
            break;
        case KeyEvent::Right:
            ++column;
            break;
        case KeyEvent::Home:
            row = 0;
            break;
        case KeyEvent::End:
            row = rowCount() - 1;
            break;
        case KeyEvent::F2:
            edit(current);
            return;
        case KeyEvent::Enter:
            if (current.isValid())
            {
                activated(current);
            }

            return;
        default:
            return;
    }

    setCurrentIndex(
        cell((std::max)(0, (std::min)(row, rowCount() - 1)), (std::max)(0, (std::min)(column, columnCount() - 1))));
}

void ItemView::setDelegate(std::shared_ptr<ItemDelegate> value)
{
    if (input)
    {
        input->setVisible(false);
    }

    delegate = value ? std::move(value) : std::make_shared<ItemDelegate>();
    update();
}

bool ItemView::edit(ModelIndex index)
{
    if (!index.isValid() || !isEnabled() || !isVisible() || !setCurrentIndex(index) || current != index)
    {
        return false;
    }

    const Rect area = visualRect(index);
    if (area.isEmpty())
    {
        return false;
    }

    const auto text = delegate->editorText(index);
    if (text.find_first_of("\r\n") != std::string::npos)
    {
        return false;
    }

    if (!input)
    {
        input = new CellEditor(this);
        input->setVisible(false);
        input->accepted.connect([this]() {
            const auto target = source;
            const auto policy = delegate;
            if (target && policy->commit(*target, current, input->text()))
            {
                input->setVisible(false);
                setFocus();
            }
        });

        input->canceled.connect([this]() {
            input->setVisible(false);
            setFocus();
        });
    }

    input->setGeometry(area);
    input->setText(text);
    input->selectAll();
    input->setVisible(true);
    input->raise();
    input->setFocus();
    return true;
}
} // namespace qotik
