/**
 * \file
 * \brief Typed inputs to style dispatch.
 */
#pragma once
#include <qotik/gui/Font.h>
#include <qotik/gui/Icon.h>
#include <qotik/widgets/Palette.h>
#include <qotik/widgets/SizePolicy.h>
#include <qotik/widgets/WidgetEvents.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Contours shared by a style's drawing and input routines. */
enum class Primitive : unsigned
{
    Panel,               /**< Container background. */
    Button,              /**< Pressable surface. */
    Field,               /**< Input area. */
    Indicator,           /**< Toggle box. */
    Track,               /**< Slider channel. */
    Handle,              /**< Draggable thumb. */
    Progress,            /**< Filled range. */
    Frame,               /**< Panel border. */
    Text,                /**< Aligned text. */
    Focus,               /**< Focus ring. */
    Separator,           /**< Divider. */
    Arrow,               /**< Directional mark. */
    Selection,           /**< Selected item background. */
    Popup,               /**< Popup background. */
    Tab,                 /**< Page selector background, including the selected edge. */
    MenuBar,             /**< Background beneath the menu headings. */
    CustomBase = 0x10000 /**< First application primitive. */
};

/** \brief Shape of a toggle mark. */
enum class IndicatorType
{
    Check, /**< Check mark. */
    Radio  /**< Round mark. */
};

/** \brief Direction of a navigation arrow. */
enum class Direction
{
    Left,  /**< Left. */
    Right, /**< Right. */
    Up,    /**< Up. */
    Down   /**< Down. */
};

/** \brief Selects text contrast. */
enum class TextRole
{
    Normal,  /**< On a panel or field. */
    OnAccent /**< On a filled action. */
};

/** \brief Elements with a complete visual representation. IDs starting at CustomBase belong to applications. */
enum class Control : unsigned
{
    Label,               /**< Label control identifier. */
    Button,              /**< Button control identifier. */
    CheckBox,            /**< CheckBox control identifier. */
    RadioButton,         /**< RadioButton control identifier. */
    Frame,               /**< Frame control identifier. */
    ProgressBar,         /**< ProgressBar control identifier. */
    Slider,              /**< Slider control identifier. */
    ScrollBar,           /**< ScrollBar control identifier. */
    ScrollArea,          /**< ScrollArea control identifier. */
    LineEdit,            /**< LineEdit control identifier. */
    ComboBox,            /**< ComboBox control identifier. */
    Item,                /**< Item control identifier. */
    ListView,            /**< ListView control identifier. */
    TableView,           /**< TableView control identifier. */
    TreeView,            /**< TreeView control identifier. */
    Tab,                 /**< An individual page selector with TextOption. */
    ToolButton,          /**< A toolbar command with a TextOption and optional icon. */
    MenuItem,            /**< Menu heading or command with a TextOption. */
    ToolTip,             /**< Entire help bubble with a TextOption and outer bounds. */
    Switch,              /**< Two-position track and caption with a TextOption. */
    CustomBase = 0x10000 /**< CustomBase control identifier. */
};

/** \brief Dimensions in logical pixels. */
enum class Metric : unsigned
{
    Spacing,             /**< Spacing metric identifier. */
    Padding,             /**< Padding metric identifier. */
    IndicatorSize,       /**< IndicatorSize metric identifier. */
    MinimumHeight,       /**< MinimumHeight metric identifier. */
    Radius,              /**< Radius metric identifier. */
    BorderWidth,         /**< BorderWidth metric identifier. */
    FocusWidth,          /**< FocusWidth metric identifier. */
    TrackWidth,          /**< TrackWidth metric identifier. */
    CustomBase = 0x10000 /**< CustomBase metric identifier. */
};

/** \brief Shared part IDs for layout and input. */
namespace StylePart
{
    enum : PartId
    {
        None = 0,  /**< Outside. */
        Body,      /**< Entire element. */
        Track,     /**< Range channel. */
        Handle,    /**< Range thumb. */
        Indicator, /**< Toggle. */
        Contents,  /**< Text or child area. */
        Arrow,     /**< Drop-down arrow. */
        Decrement, /**< Scroll toward the minimum. */
        Increment  /**< Scroll toward the maximum. */
    };
} // namespace StylePart

/** \brief Context shared by controls and their individual primitives. */
struct StyleContext
{
    Rect           rect;                          /**< Local bounds. */
    States         states;                        /**< Effective state. */
    const Palette* palette     = nullptr;         /**< Borrowed override, null selects style defaults. */
    PartId         hoveredPart = StylePart::None; /**< Part under the pointer. */
    PartId         pressedPart = StylePart::None; /**< Part where activation started. */
};

/** \brief Common parameters. Type tags are independent of control IDs.
 * Copy the context when deriving primitive options. The full option cannot be sliced.
 */
class StyleOption : public StyleContext
{
public:
    /** \brief Kinds checked by styleOptionCast(). */
    enum class Type
    {
        Base,   /**< Plain surface. */
        Text,   /**< Text and button content. */
        Slider, /**< Numeric range. */
        Field,  /**< Editable or drop-down field. */
        Mark    /**< Focus, arrow or indicator. */
    };

    /** \brief Creates plain parameters. \param context Borrowed appearance and local geometry. */
    explicit StyleOption(const StyleContext& context = {})
        : StyleContext(context)
        , m_type(Type::Base)
    {
    }

    /** \brief Returns the immutable payload kind. */
    Type type() const noexcept
    {
        return m_type;
    }

private:
    friend struct TextOption;
    friend struct SliderOption;
    friend struct FieldOption;
    friend struct MarkOption;
    StyleOption(const StyleOption&)            = default;
    StyleOption& operator=(const StyleOption&) = delete;
    StyleOption(Type type, const StyleContext& context)
        : StyleContext(context)
        , m_type(type)
    {
    }

    const Type m_type;
};

/** \brief Position relative to a caption. */
enum class IconPosition
{
    Left,   /**< Before text. */
    Right,  /**< After text. */
    Top,    /**< Above text. */
    Bottom, /**< Below text. */
    Only    /**< Hide the caption. */
};

/** \brief Borrowed artwork and layout request. */
struct IconPlacement
{
    const Icon*  source = nullptr;              /**< Optional image variants. */
    Size         size {16, 16};                 /**< Requested logical dimensions. */
    IconPosition position = IconPosition::Left; /**< Caption placement. */

    /** \brief Returns true for nonempty artwork with positive dimensions. */
    bool isVisible() const noexcept
    {
        return source && !source->isEmpty() && !size.isEmpty();
    }
};

/** \brief Text parameters for labels, buttons, toggles and items. */
struct TextOption final : StyleOption
{
    /** \brief Creates text parameters. \param context Shared appearance. */
    explicit TextOption(const StyleContext& context = {})
        : StyleOption(Type::Text, context)
    {
    }

    IconPlacement icon; /**< Optional caption artwork. */

    const std::string* text      = nullptr;          /**< Borrowed UTF-8 string or null. */
    Alignment          alignment = Alignment::Left;  /**< Text placement. */
    TextRole           role      = TextRole::Normal; /**< Text contrast. */
};

/** \brief Text-bearing button parameters shared with labels and items. */
using ButtonOption = TextOption;

/** \brief Parameters shared by sliders, scroll bars and progress bars. */
struct SliderOption final : StyleOption
{
    /** \brief Creates a horizontal range. \param context Shared appearance. */
    explicit SliderOption(const StyleContext& context = {})
        : StyleOption(Type::Slider, context)
    {
    }

    Control     control     = Control::Slider;         /**< Owning range control when drawing a primitive. */
    Orientation orientation = Orientation::Horizontal; /**< Increasing axis. */
    int         minimum     = 0;                       /**< Inclusive lower bound. */
    int         maximum     = 100;                     /**< Inclusive upper bound. */
    int         value       = 0;                       /**< Current position. */
    int         page        = 0;                       /**< Visible units for scroll bars. */
};

/** \brief Text field or combo box presentation. */
struct FieldOption final : StyleOption
{
    /** \brief Creates field parameters. \param context Shared appearance. */
    explicit FieldOption(const StyleContext& context = {})
        : StyleOption(Type::Field, context)
    {
    }

    const std::string* text        = nullptr; /**< Borrowed UTF-8 string. */
    int                cursor      = 0;       /**< Caret advance in pixels. */
    int                anchor      = 0;       /**< Selection anchor advance. */
    int                scroll      = 0;       /**< Horizontal scroll offset. */
    bool               placeholder = false;   /**< Draw the empty field hint in muted ink. */
    bool               open        = false;   /**< Visible drop-down. */
};

/** \brief Direction, indicator variant and focus silhouette. */
struct MarkOption final : StyleOption
{
    /** \brief Creates mark parameters. \param context Shared appearance. */
    explicit MarkOption(const StyleContext& context = {})
        : StyleOption(Type::Mark, context)
    {
    }

    Direction     direction = Direction::Down;      /**< Arrow direction. */
    IndicatorType indicator = IndicatorType::Check; /**< Toggle shape. */
    Primitive     element   = Primitive::Panel;     /**< Focus target or surface underneath an arrow. */
};

namespace detail
{
    template <class T>
    struct OptionKind;
    template <>
    struct OptionKind<TextOption>
    {
        static constexpr StyleOption::Type value = StyleOption::Type::Text;
    };

    template <>
    struct OptionKind<SliderOption>
    {
        static constexpr StyleOption::Type value = StyleOption::Type::Slider;
    };

    template <>
    struct OptionKind<FieldOption>
    {
        static constexpr StyleOption::Type value = StyleOption::Type::Field;
    };

    template <>
    struct OptionKind<MarkOption>
    {
        static constexpr StyleOption::Type value = StyleOption::Type::Mark;
    };

} // namespace detail

/** \brief Checks the payload without RTTI. A mismatch returns null.
 * \tparam T Concrete option type. \param option Parameters borrowed for the style call.
 */
template <class T>
const T* styleOptionCast(const StyleOption& option) noexcept
{
    return option.type() == detail::OptionKind<T>::value ? static_cast<const T*>(&option) : nullptr;
}

/** \} */
} // namespace qotik
