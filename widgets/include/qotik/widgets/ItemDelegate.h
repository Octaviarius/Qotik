/**
 * \file
 * \brief Cell drawing and editing.
 */
#pragma once

#include <qotik/widgets/ItemModel.h>
#include <qotik/widgets/Style.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Shared GUI-thread policy for drawing cells and converting single-line edits. */
class ItemDelegate
{
public:
    /** \brief Creates the standard text delegate. */
    QOTIK_WIDGETS_EXPORT ItemDelegate();

    /** \brief Releases the delegate. */
    QOTIK_WIDGETS_EXPORT virtual ~ItemDelegate();
    /** \brief Paints one cell. Preserve the borrowed painter.
     * \param painter Local painter. \param area Cell bounds. \param style Inherited style.
     * \param flags Effective item state. \param index Valid model cell. */
    QOTIK_WIDGETS_EXPORT virtual void paint(Painter&     painter,
                                            Rect         area,
                                            const Style& style,
                                            States       flags,
                                            ModelIndex   index) const;
    /** \brief Returns the initial UTF-8 editor text. \param index Valid cell. */
    virtual std::string editorText(ModelIndex index) const
    {
        return index.model->data(index);
    }

    /** \brief Attempts to store an edit. \param model Source model. \param index Cell.
     * \param text UTF-8 input. \return True to accept and close the editor. */
    virtual bool commit(ItemModel& model, ModelIndex index, const std::string& text) const
    {
        return model.setData(index, text);
    }
};

/** \} */
} // namespace qotik
