#include <algorithm>
#include <cmath>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/StringModel.h>

namespace qotik
{
namespace
{
    // Columns partition [0, width) at floor(width * i / columns).
    // The inverse selects the nonempty column containing a pixel even when
    // several consecutive column boundaries fall on the same pixel.
    int columnEdge(int column, int width, int columns)
    {
        return static_cast<int>(static_cast<long long>(width) * column / columns);
    }

    int columnAt(int pixel, int width, int columns)
    {
        return static_cast<int>(((static_cast<long long>(pixel) + 1) * columns - 1) / width);
    }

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
    bar.setFocusable(false);
    bar.setVisible(false);
    bar.setRange(0, 0);
    bar.valueChanged.connect([this](int) {
        if (input)
        {
            input->setVisible(false);
        }

        update();
    });

    setModel(nullptr);
}

ItemView::~ItemView() = default;

void ItemView::setModel(std::shared_ptr<ItemModel> next)
{
    if (!next)
    {
        next = std::make_shared<StringModel>();
    }

    if (source == next)
    {
        return;
    }

    // Subscribe before detaching so an allocation failure preserves the current model.
    ScopedConnection data(next->dataChanged.connect([this](ModelIndex index) { update(visualRect(index)); }));
    ScopedConnection inserted(next->rowsInserted.connect([this]() { refresh(false); }));
    ScopedConnection reset(next->reset.connect([this]() { refresh(true); }));

    dataConnection   = std::move(data);
    insertConnection = std::move(inserted);
    resetConnection  = std::move(reset);
    source           = std::move(next);

    refresh(true);
}

void ItemView::refresh(bool reset)
{
    if (reset)
    {
        setCurrentIndex({});
    }

    arrange();
    if (reset)
    {
        remainder = 0;
        setFirstRow(0);
    }

    update();
}

void ItemView::resizeEvent(const ResizeEvent&)
{
    if (input)
    {
        input->setVisible(false);
    }

    arrange();
}

void ItemView::styleChangeEvent()
{
    arrange();
}

void ItemView::arrange()
{
    const int page    = (std::max)(1, size().height() / rowHeight());
    const int maximum = (std::max)(0, rowCount() - page);
    const int width   = maximum ? (std::max)(0, (std::min)({bar.sizeHint().width(), size().width(), size().height()})) :
                                  0;

    bar.setGeometry({size().width() - width, 0, width, size().height()});
    bar.setPageSize(page);
    bar.setRange(0, maximum);
    bar.setVisible(width > 0);
    if (input && input->isVisible())
    {
        const auto area = visualRect(current);
        if (area.isEmpty())
        {
            input->setVisible(false);
        }
        else
        {
            input->setGeometry(area);
        }
    }
}

void ItemView::setFirstRow(int row)
{
    bar.setValue(row);
}

void ItemView::wheelEvent(const WidgetMouseEvent& e)
{
    const long long amount = remainder + static_cast<long long>(e.wheelDelta);
    remainder              = static_cast<int>(amount % 120);
    setFirstRow(static_cast<int>((std::min<long long>)(INT_MAX, firstRow() - amount / 120)));
}

Rect ItemView::bounds(int row, int column) const
{
    const int columns = columnCount();
    const int width   = viewport().width();
    const int left    = columnEdge(column, width, columns);
    const int height  = rowHeight();
    return {left, (row - firstRow()) * height, columnEdge(column + 1, width, columns) - left, height};
}

ModelIndex ItemView::indexAt(Point p) const
{
    const Rect area = viewport();
    if (!model() || !area.contains(p))
    {
        return {};
    }

    const int  columns = columnCount();
    const auto row     = static_cast<long long>(firstRow()) + p.y() / rowHeight();
    if (columns < 1 || row >= rowCount())
    {
        return {};
    }

    return cell(static_cast<int>(row), columnAt(p.x(), area.width(), columns));
}

Rect ItemView::visualRect(ModelIndex index) const
{
    if (!index.isValid() || index.model != model() || index.column >= columnCount())
    {
        return {};
    }

    const int row   = rowFor(index);
    const int first = firstRow();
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
    const auto view = viewport();
    p.intersectClipRect(view);
    const auto clip    = p.clipRect().intersected(RectF(view));
    const int  columns = columnCount();
    if (clip.isEmpty() || columns <= 0)
    {
        return;
    }

    // Round outwards once in local coordinates. A partial cell still needs
    // its original bounds for the delegate and both table separators.
    const int       width  = view.width();
    const int       height = rowHeight();
    const long long first  = firstRow();
    const auto      begin  = first + static_cast<long long>(clip.top()) / height;
    const auto end = (std::min<long long>)(rowCount(),
                                           first + static_cast<long long>(std::ceil(double(clip.bottom()) / height)));
    const auto rightPixel  = (std::min)(double(width), std::ceil(double(clip.right()))) - 1;
    const int  firstColumn = columnAt(static_cast<int>(clip.left()), width, columns);
    const int  lastColumn  = columnAt(static_cast<int>(rightPixel), width, columns);
    const int  start       = columnEdge(firstColumn, width, columns);
    for (auto row = begin; row < end; ++row)
    {
        const int top    = static_cast<int>((row - first) * height);
        int       left   = start;
        int       column = firstColumn;
        for (;;)
        {
            const int right = columnEdge(column + 1, width, columns);
            drawCell(p, {left, top, right - left, height}, cell(static_cast<int>(row), column));
            if (column == lastColumn)
            {
                break;
            }

            left   = right;
            column = columns <= width ? column + 1 : columnAt(left, width, columns);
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

        const int first = firstRow();
        const int page  = bar.pageSize();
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
