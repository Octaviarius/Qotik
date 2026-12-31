#include <cmath>
#include <qotik/gui/Painter.h>
#include <qotik/gui/TextLayout.h>
#include <qotik/widgets/LineEdit.h>

namespace qotik
{
LineEdit::LineEdit(Widget* parent)
    : Widget(parent)
{
    setFocusable(true);
    setModel(nullptr);
}

LineEdit::~LineEdit()
{
    connection.disconnect();
}

void LineEdit::setModel(std::shared_ptr<TextModel> model)
{
    if (!model)
    {
        model = std::make_shared<TextModel>();
    }

    if (model->isMultiline())
    {
        throw std::invalid_argument("Incompatible text model");
    }

    if (model == source)
    {
        return;
    }

    const bool changed = source && text() != model->text();
    connection.disconnect();
    source = std::move(model);
    cursor.moveTo(text(), text().size());
    scroll     = 0;
    connection = source->changed.connect([this](std::size_t start, std::size_t removed, std::size_t inserted) {
        auto map = [=](std::size_t pos) {
            if (pos < start)
            {
                return pos;
            }

            return pos <= start + removed ? start + inserted : pos - removed + inserted;
        };

        setSelection(map(cursor.anchor()), map(cursor.position()));
        textChanged(text());
    });

    update();
    if (changed)
    {
        textChanged(text());
    }
}

void LineEdit::setText(const std::string& value)
{
    auto model = source;
    if (value == text())
    {
        setSelection(value.size(), value.size());
    }

    model->setText(value);
}

void LineEdit::replace(const std::string& value)
{
    auto model = source;
    if (text().compare(cursor.start(), cursor.end() - cursor.start(), value) == 0)
    {
        setSelection(cursor.end(), cursor.end());
        return;
    }

    model->replace(cursor, value);
}

void LineEdit::textInputEvent(const std::string& value)
{
    if (!value.empty())
    {
        replace(value);
    }
}

void LineEdit::keyPressEvent(const KeyEvent& e)
{
    if (e.control)
    {
        auto model = source;
        switch (e.key)
        {
            case 'A':
                selectAll();
                return;
            case 'Z':
                if (e.shift)
                {
                    model->redo();
                }
                else
                {
                    model->undo();
                }

                return;
            case 'Y':
                model->redo();
                return;
            default:
                break;
        }
    }

    switch (e.key)
    {
        case KeyEvent::Enter:
            accepted();
            return;
        case KeyEvent::Escape:
            canceled();
            return;
        case KeyEvent::Delete:
        case KeyEvent::Backspace:
            if (!cursor.hasSelection())
            {
                cursor.move(text(), e.key == KeyEvent::Delete, true);
            }

            replace("");
            return;
        case KeyEvent::Home:
            cursor.moveTo(text(), 0, e.shift);
            break;
        case KeyEvent::End:
            cursor.moveTo(text(), text().size(), e.shift);
            break;
        case KeyEvent::Left:
        case KeyEvent::Right:
            cursor.move(text(), e.key == KeyEvent::Right, e.shift);
            break;
        default:
            return;
    }

    update();
}

std::size_t LineEdit::positionAt(Point point) const
{
    const auto area = style().partRect(Control::LineEdit, StylePart::Contents, styleOption());
    return TextLayout(text(), style().font).hitTest({static_cast<float>(point.x() - area.x() + scroll), 0});
}

void LineEdit::mousePressEvent(const WidgetMouseEvent& e)
{
    if (e.button == MouseButton::Left)
    {
        dragging = true;
        cursor.moveTo(text(), positionAt(e.position));
        update();
    }
}

void LineEdit::mouseMoveEvent(const WidgetMouseEvent& e)
{
    if (dragging)
    {
        cursor.moveTo(text(), positionAt(e.position), true);
        update();
    }
}

void LineEdit::paintEvent(Painter& p)
{
    auto             option = styleOption();
    const auto       area   = style().partRect(Control::LineEdit, StylePart::Contents, option);
    const TextLayout layout(text(), style().font);
    auto             advance = [&](std::size_t pos) { return static_cast<int>(std::round(layout.caret(pos).x())); };
    option.cursor            = advance(cursor.position());
    option.anchor            = advance(cursor.anchor());
    if (!area.isEmpty())
    {
        scroll = (std::max)(option.cursor - area.width() + 1, (std::min)(scroll, option.cursor));
    }

    option.scroll = scroll;
    style().drawControl(p, Control::LineEdit, option);
}
} // namespace qotik
