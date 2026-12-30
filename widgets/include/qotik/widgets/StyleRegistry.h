/**
 * \file
 * \brief Named widget drawing styles.
 */
#pragma once

#include <memory>
#include <qotik/widgets/Style.h>
#include <qotik/widgets/Widgets.h>
#include <string>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Factory registry for the current Application on its GUI thread.
 * Built-in styles use the same initial Palette. Custom entries expire when
 * Widgets shuts down. Keep the module containing each factory loaded until
 * shutdown and until its last style has been destroyed. Allocation and
 * factory exceptions propagate to the caller.
 */
class StyleRegistry
{
public:
    /** \brief Constructs an independent style owned by the caller. */
    using Factory = std::unique_ptr<Style> (*)();

    /** \brief Registers a drawing style without replacing existing entries.
     * \param name Nonempty case-sensitive key. \param factory Constructor.
     * \return False for duplicate or empty keys, null factories or inactive Widgets.
     */
    QOTIK_WIDGETS_EXPORT static bool add(const std::string& name, Factory factory);

    /** \brief Registers a default-constructible style.
     * \tparam T Concrete Style subclass. \param name Nonempty case-sensitive key.
     * \return True when a new entry was installed on the active GUI thread.
     */
    template <class T>
    static bool add(const std::string& name)
    {
        return add(name, []() -> std::unique_ptr<Style> { return std::unique_ptr<Style>(new T); });
    }

    /** \brief Creates an independent instance without installing it.
     * \param name Exact registered key.
     * \return Owned style, or null if unavailable. Keep it alive while installed
     * via Widget::setStyle() or Widget::setDefaultStyle().
     */
    QOTIK_WIDGETS_EXPORT static std::unique_ptr<Style> create(const std::string& name);

    /** \brief Lists built-in and custom keys.
     * \return Sorted snapshot, empty outside the active GUI thread.
     */
    QOTIK_WIDGETS_EXPORT static std::vector<std::string> names();

private:
    StyleRegistry() = delete;
};

/** \} */
} // namespace qotik
