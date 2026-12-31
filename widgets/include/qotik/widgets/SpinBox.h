/**
 * \file
 * \brief Bounded numeric input with step buttons.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/Pressable.h>
#include <sstream>
#include <stdexcept>
#include <type_traits>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief An editable number with a positive step, initially zero in [0, 100].
 * \tparam T Unqualified integral type other than bool, or a floating-point type.
 *
 * Use this widget on the GUI thread. The editor accepts decimal text in the classic
 * locale, including an exponent for floating-point values. Enter and loss of focus
 * commit the edit, clamping it to the range. Invalid or unrepresentable input emits
 * inputRejected and restores the last value. Escape discards the edit.
 * Up, Down and the arrow buttons apply one step to the pending number.
 * The step buttons share the field's tab stop. Leave the numeric validator
 * installed and the text model unrestricted so all values can be displayed.
 *
 * \code
 * qotik::SpinBox<double> gain;
 * gain.setRange(-6.0, 6.0);
 * gain.setSingleStep(0.25);
 * gain.setValue(1.5);
 * \endcode
 */
template <class T>
class SpinBox : public LineEdit
{
    static_assert(std::is_arithmetic<T>::value && !std::is_same<T, bool>::value
                      && std::is_same<T, typename std::remove_cv<T>::type>::value,
                  "SpinBox requires an unqualified numeric type other than bool");

public:
    /** \brief Creates an editor with a step of one. \param parent Optional owning widget. */
    explicit SpinBox(Widget* parent = nullptr)
        : LineEdit(parent)
        , m_up(*this, true)
        , m_down(*this, false)
    {
        setText(m_display);
        setValidator([](const std::string& input) {
            T number;
            return parse(input, number);
        });

        accepted.connect([this] {
            T number;
            if (parse(text(), number))
            {
                setValue(number);
            }
        });

        inputRejected.connect([this] { setText(m_display); });
        canceled.connect([this] { setText(m_display); });
    }

    /** \brief Returns the inclusive lower limit. */
    T minimum() const noexcept
    {
        return m_min;
    }

    /** \brief Returns the inclusive upper limit. */
    T maximum() const noexcept
    {
        return m_max;
    }

    /** \brief Sets the range and clamps the committed value.
     * \param low Inclusive minimum. \param high Inclusive maximum.
     * \throws std::invalid_argument For reversed or nonfinite limits. */
    void setRange(T low, T high)
    {
        if (!std::isfinite(low) || !std::isfinite(high) || high < low)
        {
            throw std::invalid_argument("Invalid spin box range");
        }

        if (m_min == low && m_max == high)
        {
            return;
        }

        m_min = low;
        m_max = high;
        setValue(m_value);
        update();
    }

    /** \brief Returns the last committed number, independent of any pending edit. */
    T value() const noexcept
    {
        return m_value;
    }

    /** \brief Replaces any edit with a clamped number. \param next Requested value.
     * \throws std::invalid_argument For a nonfinite value. */
    void setValue(T next)
    {
        if (!std::isfinite(next))
        {
            throw std::invalid_argument("Invalid spin box value");
        }

        next               = bounded(next);
        const bool changed = next != m_value;
        if (changed)
        {
            m_display = format(next, std::is_floating_point<T>());
            m_value   = next;
        }

        setText(m_display);
        if (changed && m_value == next)
        {
            valueChanged(next);
        }
    }

    /** \brief Returns the positive increment used by the keys and buttons. */
    T singleStep() const noexcept
    {
        return m_step;
    }

    /** \brief Changes the increment. \param step Positive finite number.
     * \throws std::invalid_argument For a nonpositive or nonfinite step. */
    void setSingleStep(T step)
    {
        if (!(step > 0) || !std::isfinite(step))
        {
            throw std::invalid_argument("Invalid spin box step");
        }

        m_step = step;
    }

    /** \brief Increases the edited value by one step, stopping at the maximum. */
    void stepUp()
    {
        step(true);
    }

    /** \brief Decreases the edited value by one step, stopping at the minimum. */
    void stepDown()
    {
        step(false);
    }

    Signal<T> valueChanged; /**< Emitted once when the committed value changes. */

    /** \brief Returns the preferred field size plus a column for the two arrows. */
    Size sizeHint() const override
    {
        const auto field = LineEdit::sizeHint();
        return field + Size(field.height() / 2, 0);
    }

    /** \brief Returns the local extent of the field and its attached step buttons. */
    Rect visualBounds() const override
    {
        return rect().united(LineEdit::visualBounds());
    }

protected:
    /** \brief Reserves the trailing half-height column for the step buttons. */
    Rect editorRect() const override
    {
        const int width = (std::min)(size().width(), size().height()) / 2;
        return rect().adjusted(0, 0, -width, 0);
    }

    /** \brief Splits the button column vertically. \param event New size. */
    void resizeEvent(const ResizeEvent& event) override
    {
        const int x     = editorRect().right();
        const int width = event.size.width() - x;
        const int half  = event.size.height() / 2;
        m_up.setGeometry({x, 0, width, half});
        m_down.setGeometry({x, half, width, event.size.height() - half});
    }

    /** \brief Steps on Up and Down. Other keys edit the field. \param event Key input. */
    void keyPressEvent(const KeyEvent& event) override
    {
        if (!isReadOnly() && !event.control && !event.alt && (event.key == KeyEvent::Up || event.key == KeyEvent::Down))
        {
            step(event.key == KeyEvent::Up);
            return;
        }

        LineEdit::keyPressEvent(event);
    }

    /** \brief Commits changed text when keyboard focus leaves the field. */
    void focusOutEvent() override
    {
        if (text() != m_display)
        {
            submit();
        }
    }

private:
    class StepButton : public Pressable
    {
    public:
        StepButton(SpinBox& owner, bool increase)
            : Pressable(&owner)
            , box(owner)
            , up(increase)
        {
            setFocusable(false);
        }

        PartId hitTest(Point point) const override
        {
            return style().contains(Primitive::Button, rect(), point) ? Body : None;
        }

        bool canActivate() const override
        {
            return !box.isReadOnly()
                && (box.text() != box.m_display || (up ? box.value() < box.maximum() : box.value() > box.minimum()));
        }

        void activate() override
        {
            box.setFocus();
            box.step(up);
        }

        void paintEvent(Painter& painter) override
        {
            MarkOption arrow;
            initStyleOption(arrow);
            arrow.element   = Primitive::Button;
            arrow.direction = up ? Direction::Up : Direction::Down;
            arrow.states.setFlag(State::Enabled, isEnabled() && canActivate());
            style().drawPrimitive(painter, Primitive::Button, arrow);
            style().drawPrimitive(painter, Primitive::Arrow, arrow);
        }

    private:
        SpinBox& box;
        bool     up;
    };

    static bool parse(const std::string& input, T& result)
    {
        if (input.empty() || (std::is_unsigned<T>::value && input.front() == '-'))
        {
            return false;
        }

        // Extract narrow integers as numbers, including signed and unsigned char.
        using Integer = typename std::conditional<std::is_signed<T>::value, long long, unsigned long long>::type;
        using Number  = typename std::conditional<std::is_floating_point<T>::value, T, Integer>::type;

        Number             number;
        std::istringstream stream(input);
        stream.imbue(std::locale::classic());
        if (!(stream >> std::noskipws >> number) || !stream.eof() || !std::isfinite(number)
            || number < std::numeric_limits<T>::lowest() || number > (std::numeric_limits<T>::max)())
        {
            return false;
        }

        result = static_cast<T>(number);
        return true;
    }

    static std::string format(T value, std::false_type)
    {
        return std::to_string(+value);
    }

    static std::string format(T value, std::true_type)
    {
        // Keep ordinary decimals compact and preserve values that need extra precision.
        std::ostringstream stream;
        stream.imbue(std::locale::classic());
        stream << std::setprecision(std::numeric_limits<T>::digits10) << value;

        T roundTrip;
        if (!parse(stream.str(), roundTrip) || roundTrip != value)
        {
            stream.str("");
            stream << std::setprecision(std::numeric_limits<T>::max_digits10) << value;
        }

        return stream.str();
    }

    T bounded(T value) const
    {
        return (std::max)(m_min, (std::min)(m_max, value));
    }

    void step(bool up)
    {
        T value = m_value;
        if (text() != m_display && !parse(text(), value))
        {
            inputRejected();
            return;
        }

        // Check representable limits before arithmetic, even when both bounds are negative.
        value = bounded(value);
        if (up)
        {
            setValue(value >= (std::numeric_limits<T>::max)() - m_step ? m_max : static_cast<T>(value + m_step));
        }
        else
        {
            setValue(value <= std::numeric_limits<T>::lowest() + m_step ? m_min : static_cast<T>(value - m_step));
        }
    }

    T           m_min = 0, m_max = 100, m_value = 0, m_step = 1;
    std::string m_display = "0";
    StepButton  m_up;
    StepButton  m_down;
};

/** \} */
} // namespace qotik
