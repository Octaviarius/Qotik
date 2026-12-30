/**
 * \file
 * \brief Importing application modules through their public headers.
 */

#ifndef QOTIK_CORE_MODULE_H
#define QOTIK_CORE_MODULE_H

#include <qotik/core/Export.h>

#ifndef QOTIK_DOXYGEN
namespace qotik
{
class Application;

namespace detail
{
    struct ModuleRegistration
    {
        const char*        name;
        const char* const* dependencies;
        void (*startup)(Application&);
        void (*shutdown)();
        ModuleRegistration* next;
    };

    QOTIK_EXPORT bool registerModule(ModuleRegistration& entry) noexcept;

    template <typename Tag>
    struct ModuleImport
    {
        static const bool registered;
    };

    template <typename Tag>
    const bool ModuleImport<Tag>::registered = Tag::load();

    // Taking the reference as a template argument requires the member definition
    // without defining an unused variable in each importing translation unit.
    template <const bool&>
    struct ModuleReference
    {
    };
} // namespace detail
} // namespace qotik
#endif

/** \addtogroup modules */
/** \{ */

/**
 * \brief Imports a module from a guarded public header at global scope.
 * \param ... The unique module identifier, optionally followed by the module's
 * own symbol visibility macro, for example \c QOTIK_DECLARE_MODULE(Gui,GUI_EXPORT).
 *
 * Include this header from every public entry point, including inline types.
 * The import references the module's load function, pulling its definition
 * from a static archive. Including the header alone requests registration.
 * Registration links a static record into Core. Application construction
 * later runs the callbacks. All libraries must use the same Core instance
 * and remain loaded for the lifetime of the process.
 * \see QOTIK_MODULE
 */
#define QOTIK_DECLARE_MODULE(...) QOTIK_DETAIL_MODULE_EXPAND(QOTIK_DETAIL_DECLARE_MODULE, (__VA_ARGS__, , ))

/**
 * \brief Defines a module in exactly one source file at global scope.
 * \param ... The declared identifier followed by zero or more dependency
 * names as string literals. The macro terminates the list with a null pointer.
 *
 * Include the declaration and all dependency headers before this macro.
 * Provide a local void startup(qotik::Application&) and a non-throwing
 * void shutdown() noexcept. The application owns the loop and calls both
 * functions synchronously. A failed startup must undo its own partial work.
 * Only modules that returned successfully receive shutdown, in reverse order.
 *
 * \code{.cpp}
 * #include <qotik/core/Application.h>
 * #include <qotik/core/Module.h>
 * QOTIK_DECLARE_MODULE(Display)
 *
 * static void startup(qotik::Application&) {}
 * static void shutdown() noexcept {}
 * QOTIK_MODULE(Display)
 * \endcode
 * \see QOTIK_DECLARE_MODULE, qotik::Application
 */
#define QOTIK_MODULE(...) QOTIK_DETAIL_MODULE_EXPAND(QOTIK_DETAIL_DEFINE_MODULE, (__VA_ARGS__, nullptr))

/** \} */

#ifndef QOTIK_DOXYGEN
// Unpack the argument list separately for the traditional MSVC preprocessor.
#define QOTIK_DETAIL_MODULE_EXPAND(Macro, Args) Macro Args

#define QOTIK_DETAIL_DECLARE_MODULE(Name, Export, ...)                                                                 \
    namespace qotik                                                                                                    \
    {                                                                                                                  \
        namespace detail                                                                                               \
        {                                                                                                              \
            struct Name##ModuleTag                                                                                     \
            {                                                                                                          \
                static Export bool load() noexcept;                                                                    \
            };                                                                                                         \
            using Name##ModuleImport = ModuleReference<ModuleImport<Name##ModuleTag>::registered>;                     \
        }                                                                                                              \
    }

#define QOTIK_DETAIL_DEFINE_MODULE(Name, ...)                                                                          \
    bool qotik::detail::Name##ModuleTag::load() noexcept                                                               \
    {                                                                                                                  \
        static_assert(noexcept(::shutdown()), "Module shutdown must be noexcept");                                     \
        static const char* const  dependencies[] = {__VA_ARGS__};                                                      \
        static ModuleRegistration entry          = {#Name, dependencies, ::startup, ::shutdown, nullptr};              \
        static const bool         registered     = registerModule(entry);                                              \
        return registered;                                                                                             \
    }
#endif

#endif // QOTIK_CORE_MODULE_H
