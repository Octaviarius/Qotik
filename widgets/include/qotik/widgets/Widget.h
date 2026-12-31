/**
 * \file
 * \brief Lightweight nodes in a widget tree.
 */
#pragma once
#include <memory>
#include <qotik/core/ClassMacros.h>
#include <qotik/widgets/Layout.h>
#include <qotik/widgets/SizePolicy.h>
#include <qotik/widgets/State.h>
#include <qotik/widgets/Style.h>
#include <qotik/widgets/WidgetEvents.h>
#include <qotik/widgets/Widgets.h>
#include <utility>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

class Painter;

class WidgetWindow;

/**
 * \brief A GUI-thread object owned by its parent.
 *
 * The parent deletes remaining children in reverse attachment order.
 * Stack children must be destroyed before the parent. Detach with setParent(nullptr)
 * to take ownership. Keep event receivers alive until dispatch returns and defer
 * structural changes during painting and appearance notifications using the application loop.
 */
class Widget
{
public:
    /** \brief Creates a widget. \param parent Optional owner. \throws std::logic_error Outside the GUI thread. */
    QOTIK_WIDGETS_EXPORT explicit Widget(Widget* parent = nullptr);

    /** \brief Detaches and destroys the remaining subtree. */
    QOTIK_WIDGETS_EXPORT virtual ~Widget();

    /** \brief Returns the owner, or null for a root. */
    Widget* parent() const noexcept
    {
        return m_parent;
    }

    /** \brief Returns children in stacking order, valid until the tree changes. */
    const std::vector<Widget*>& children() const noexcept
    {
        return m_children;
    }

    /** \brief Transfers ownership. \param parent New owner or null.
     * \throws std::invalid_argument For a cycle or reparenting a host root.
     */
    QOTIK_WIDGETS_EXPORT void setParent(Widget* parent);

    /** \brief Returns bounds relative to the parent. */
    Rect geometry() const noexcept
    {
        return m_bounds;
    }

    /** \brief Returns local bounds at the origin. */
    Rect rect() const noexcept
    {
        return {Point(), size()};
    }

    /** \brief Returns the drawable extent. */
    Size size() const noexcept
    {
        return m_bounds.size();
    }

    /** \brief Sets parent-relative bounds. \param bounds New rectangle.
     * \throws std::invalid_argument For negative dimensions or changing the host root bounds.
     */
    QOTIK_WIDGETS_EXPORT void setGeometry(Rect bounds);

    /** \brief Moves without resizing. \param position New top left in parent coordinates. */
    void move(Point position)
    {
        setGeometry({position, size()});
    }

    /** \brief Changes the extent. \param extent Nonnegative dimensions. */
    void resize(Size extent)
    {
        setGeometry({m_bounds.topLeft(), extent});
    }

    /** \brief Maps to window coordinates. \param point Local point. */
    QOTIK_WIDGETS_EXPORT Point mapToWindow(Point point) const noexcept;

    /** \brief Maps from window coordinates. \param point Client point. */
    Point mapFromWindow(Point point) const noexcept
    {
        return point - mapToWindow({});
    }

    /** \brief Returns paint state including restrictions inherited from ancestors. */
    QOTIK_WIDGETS_EXPORT States states() const noexcept;

    /** \brief Returns whether this widget was explicitly hidden, regardless of its ancestors. */
    bool isHidden() const noexcept
    {
        return !m_states.testFlag(State::Visible);
    }

    /** \brief Returns effective visibility within the tree, independent of the native window. */
    bool isVisible() const noexcept
    {
        return states().testFlag(State::Visible);
    }

    /** \brief Returns whether all ancestors and this node allow input. */
    bool isEnabled() const noexcept
    {
        return states().testFlag(State::Enabled);
    }

    /** \brief Sets local visibility without changing child preferences. \param visible New value. */
    void setVisible(bool visible)
    {
        setState(State::Visible, visible);
    }

    /** \brief Enables or disables this subtree. \param enabled Local preference. */
    void setEnabled(bool enabled)
    {
        setState(State::Enabled, enabled);
    }

    /** \brief Returns the hosting window or null for a detached tree. */
    QOTIK_WIDGETS_EXPORT WidgetWindow* window() const noexcept;

    /** \brief Returns local paint bounds. Decorations may extend beyond rect().
     * Ancestors still clip painting to their layout area. Input uses hitTest().
     */
    virtual Rect visualBounds() const
    {
        return rect();
    }

    /** \brief Invalidates current and previously painted pixels, including external decoration. */
    QOTIK_WIDGETS_EXPORT void update() const;

    /** \brief Maps local damage into the host. Overlapping requests coalesce before painting.
     * \param area Local rectangle to invalidate. Hidden and detached nodes do nothing.
     * \throws std::system_error If the native window cannot be invalidated.
     */
    QOTIK_WIDGETS_EXPORT void update(Rect area) const;

    /** \brief Moves this node above all siblings and invalidates its area. */
    QOTIK_WIDGETS_EXPORT void raise();

    /** \brief Moves this node below all siblings and invalidates its area. */
    QOTIK_WIDGETS_EXPORT void lower();

    /** \brief Standard regions. Custom widgets can assign values above Body. */
    enum Part : PartId
    {
        None = 0, /**< Outside the input area. */
        Body = 1  /**< Default interactive region. */
    };

    /** \brief Returns a region or None. \param point Local point, possibly outside the bounds during capture. */
    virtual PartId hitTest(Point point) const
    {
        return rect().contains(point) ? Body : None;
    }

    /** \brief Returns true for the current pointer target. */
    bool isHovered() const noexcept
    {
        return m_hovered != None;
    }

    /** \brief Returns the current pointer region, or None. */
    PartId hoveredPart() const noexcept
    {
        return m_hovered;
    }

    /** \brief Returns true for the keyboard target in this tree. */
    bool hasFocus() const noexcept
    {
        return m_states.testFlag(State::Focused);
    }

    /** \brief Returns whether this node accepts keyboard focus. */
    bool isFocusable() const noexcept
    {
        return m_focusable;
    }

    /** \brief Opts into keyboard focus. \param enabled Whether focus is allowed. */
    QOTIK_WIDGETS_EXPORT void setFocusable(bool enabled);

    /** \brief Requests focus if attached, visible, enabled and focusable. */
    QOTIK_WIDGETS_EXPORT void setFocus();

    /** \brief Releases focus if held by this node. */
    QOTIK_WIDGETS_EXPORT void clearFocus();

    /** \brief Returns the nearest local override or the application default. */
    QOTIK_WIDGETS_EXPORT const Style& style() const;

    /** \brief Sets a borrowed subtree style and schedules a repaint.
     * \param style Style that outlives its use, or null to resume inheritance.
     */
    QOTIK_WIDGETS_EXPORT void setStyle(const Style* style);

    /** \brief Sets the GUI thread default and refreshes all windows.
     * \param style Borrowed until replaced or application shutdown. Null restores the built-in style.
     */
    QOTIK_WIDGETS_EXPORT static void setDefaultStyle(const Style* style);

    /** \brief Clears the local style override. */
    void resetStyle()
    {
        setStyle(nullptr);
    }

    /** \brief Returns the nearest explicit palette, application palette or resolved style defaults. */
    QOTIK_WIDGETS_EXPORT const Palette& palette() const;

    /** \brief Installs subtree colors independently of the style. Reinstall after an in-place edit.
     * \param palette Borrowed until replaced or detached. Null resumes inheritance.
     */
    QOTIK_WIDGETS_EXPORT void setPalette(const Palette* palette);

    /** \brief Clears the local palette override. */
    void resetPalette()
    {
        setPalette(nullptr);
    }

    /** \brief Sets colors on the GUI thread for trees without overrides.
     * \param palette Borrowed until replacement or shutdown. Null uses each style's defaults.
     */
    QOTIK_WIDGETS_EXPORT static void setDefaultPalette(const Palette* palette);

    /** \brief Returns the preferred extent from the installed layout or an empty size.
     * Overrides should derive this from content and style, independently of assigned geometry.
     * Call updateGeometry() whenever the preferred extent may change. */
    QOTIK_WIDGETS_EXPORT virtual Size sizeHint() const;
    /** \brief Installs an owned layout for all direct children. \param layout New layout or null for manual placement.
     */
    QOTIK_WIDGETS_EXPORT void setLayout(std::unique_ptr<Layout> layout);
    /** \brief Constructs and installs a layout. \tparam T Concrete layout.
     * \tparam Args Constructor parameter types. \param args Constructor arguments. */
    template <class T, class... Args>
    void setLayout(Args&&... args)
    {
        setLayout(std::unique_ptr<Layout>(new T(std::forward<Args>(args)...)));
    }

    /** \brief Immediately arranges this subtree. Attached windows also do this before painting. */
    QOTIK_WIDGETS_EXPORT void activateLayout();

    /** \brief Invalidates the preferred extent here and on all ancestors.
     * Requests a layout pass and repaint when attached to a window. */
    QOTIK_WIDGETS_EXPORT void updateGeometry() const;

    /** \brief Returns the layout constraints. */
    const SizePolicy& sizePolicy() const noexcept
    {
        return m_policy;
    }

    /** \brief Updates layout constraints. \param value New policy.
     * \throws std::invalid_argument For negative or reversed limits. */
    QOTIK_WIDGETS_EXPORT void setSizePolicy(const SizePolicy& value);
    /** \brief Returns the size hint constrained by the policy, cached until updateGeometry().
     * Changes to the effective style or the size policy invalidate this value automatically. */
    Size preferredSize() const
    {

        if (!m_preferredValid)
        {
            m_preferred      = m_policy.bounded(sizeHint());
            m_preferredValid = true;
        }

        return m_preferred;
    }

    /** \brief Assigns a window-local Alt shortcut. First visible enabled match wins.
     * \param key ASCII letter or digit. Zero clears the mnemonic.
     */
    void setMnemonic(unsigned key) noexcept
    {
        m_mnemonic = key >= 'a' && key <= 'z' ? key - 'a' + 'A' : key;
    }

    /** \brief Returns the normalized mnemonic key or zero. */
    unsigned mnemonic() const noexcept
    {
        return m_mnemonic;
    }

    /** \brief Returns whether this widget paints above the tree outside normal layout. */
    bool isOverlay() const noexcept
    {
        return m_overlay;
    }

    /** \brief Sets delayed hover text. \param text UTF-8 hint, empty to disable. */
    void setToolTip(const std::string& text)
    {
        m_tip = text;
    }

    /** \brief Returns the stored hover text. */
    const std::string& toolTip() const noexcept
    {
        return m_tip;
    }

protected:
    /** \brief Returns the insertion bar in widget coordinates for native text composition.
     * Return an empty rectangle when the target does not accept text. */
    virtual Rect inputMethodRect() const
    {
        return {};
    }

    /** \brief Receives committed text separately from physical keys. \param text UTF-8 input. */
    virtual void textInputEvent(const std::string& text)
    {
        (void)text;
    }

    /** \brief Fills the shared geometry, colors and input state for style calls.
     * \param option Local context or specialized parameters.
     */
    QOTIK_WIDGETS_EXPORT void initStyleOption(StyleContext& option) const;

    /** \brief Handles a new effective style before the next layout pass. */
    virtual void styleChangeEvent()
    {
    }

    /** \brief Handles a new effective palette before repainting. */
    virtual void paletteChangeEvent()
    {
    }

    /** \brief Reports a new size after the bounds change. \param event Borrowed until return. */
    virtual void resizeEvent(const ResizeEvent& event)
    {
        (void)event;
    }

    /** \brief Changes a local flag. \param flag State to modify. \param on New value. */
    QOTIK_WIDGETS_EXPORT void setState(State flag, bool on);

    /** \brief Draws in local coordinates clipped to visualBounds(), ancestor layout areas and the current damage.
     * \param painter Shared painter borrowed until return. */
    virtual void paintEvent(Painter& painter)
    {
        (void)painter;
    }

    /** \brief Handles a press. \param event Borrowed until return. */
    virtual void mousePressEvent(const WidgetMouseEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a release. \param event Borrowed until return. */
    virtual void mouseReleaseEvent(const WidgetMouseEvent& event)
    {
        (void)event;
    }

    /** \brief Handles motion. \param event Borrowed until return. */
    virtual void mouseMoveEvent(const WidgetMouseEvent& event)
    {
        (void)event;
    }

    /** \brief Forwards unhandled scrolling to the parent. \param event Borrowed until return. */
    QOTIK_WIDGETS_EXPORT virtual void wheelEvent(const WidgetMouseEvent& event);

    /** \brief The pointer entered this widget. */
    virtual void enterEvent()
    {
    }

    /** \brief The pointer left this widget. */
    virtual void leaveEvent()
    {
    }

    /** \brief Cancels an unfinished press when hidden, disabled, detached or interrupted. */
    virtual void mouseCancelEvent()
    {
    }

    /** \brief The node received keyboard focus. */
    virtual void focusInEvent()
    {
    }

    /** \brief The node lost keyboard focus. */
    virtual void focusOutEvent()
    {
    }

    /** \brief Handles a key press or repeat. \param event Borrowed until return. */
    virtual void keyPressEvent(const KeyEvent& event)
    {
        (void)event;
    }

    /** \brief Handles a key release. \param event Borrowed until return. */
    virtual void keyReleaseEvent(const KeyEvent& event)
    {
        (void)event;
    }

    /** \brief Returns the focused control's temporary overlay bounds in window coordinates. */
    virtual Rect popupRect() const
    {
        return {};
    }

    /** \brief Draws the focused overlay after the widget tree. \param painter Painter in window coordinates. */
    virtual void paintPopup(Painter& painter)
    {
        (void)painter;
    }

    /** \brief Transfers focus on an Alt mnemonic. Override to activate instead. */
    virtual void mnemonicEvent()
    {
        setFocus();
    }

    /** \brief Handles a context menu request or lets the parent handle it.
     * \param point Local pointer or keyboard anchor. \return True when handled.
     */
    virtual bool contextMenuEvent(Point point)
    {
        (void)point;
        return false;
    }

    /** \brief Prepares geometry before applying this node's layout and descending into children.
     * Keep the tree stable. Repeated passes at the same size must be idempotent.
     */
    virtual void layoutEvent()
    {
    }

private:
    void detach() noexcept;

    Widget*              m_parent = nullptr;
    std::vector<Widget*> m_children;

    Rect m_lastPainted;
    void invalidate(Rect area) const;

    Rect m_bounds;

    States m_states = States(State::Enabled) | State::Visible;

    unsigned m_mnemonic = 0;

    std::string m_tip;

    friend class Popup;
    bool m_overlay = false;

    friend class WidgetWindow;
    WidgetWindow* m_host = nullptr;

    void render(Painter& painter);

    HitResult pick(Point local);

    PartId m_hovered = None;
    PartId m_pressed = None;
    bool   includes(const Widget* node) const noexcept;

    bool         m_focusable      = false;
    mutable bool m_preferredValid = false;

    const Style*   m_style   = nullptr;
    const Palette* m_palette = nullptr;
    const Palette* paletteOverride() const noexcept;
    void           appearanceChanged(bool styleChanged, bool paletteChanged);

    SizePolicy   m_policy;
    mutable Size m_preferred;

    std::unique_ptr<Layout> m_layout;

    QOTIK_DISABLE_COPY_MOVE(Widget)
};

/** \} */
} // namespace qotik
