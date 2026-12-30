/**
 * \file
 * \brief Editable rows of UTF-8 text.
 */
#pragma once

#include <qotik/widgets/ItemModel.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Editable in-memory tree with a common column count and stable row keys. */
class StringModel : public ItemModel
{
public:
    /** \brief Creates an empty model. \param columns Positive column count. */
    QOTIK_WIDGETS_EXPORT explicit StringModel(int columns = 1);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~StringModel() override;

    /** \brief Adds a row and signals insertion. \param values Initial cells, padded with empty strings.
     * \param parent Parent in column zero. \return First cell. \throws std::invalid_argument For invalid rows. */
    QOTIK_WIDGETS_EXPORT ModelIndex appendRow(std::vector<std::string> values, ModelIndex parent = {});
    /** \brief Removes all rows and invalidates their indices. */
    QOTIK_WIDGETS_EXPORT void clear();
    /** \brief Returns child count. \param parent Parent or root. */
    QOTIK_WIDGETS_EXPORT int rowCount(ModelIndex parent = {}) const override;
    /** \brief Returns field count. \param parent Parent or root. */
    QOTIK_WIDGETS_EXPORT int columnCount(ModelIndex parent = {}) const override;
    /** \brief Returns a cell or invalid index. \param row Row position. \param column Column. \param parent Parent or
     * root. */
    QOTIK_WIDGETS_EXPORT ModelIndex index(int row, int column = 0, ModelIndex parent = {}) const override;
    /** \brief Returns parent or root. \param cell Source cell. */
    QOTIK_WIDGETS_EXPORT ModelIndex parent(ModelIndex cell) const override;
    /** \brief Returns content or empty text. \param cell Source cell. */
    QOTIK_WIDGETS_EXPORT std::string data(ModelIndex cell) const override;
    /** \brief Updates a cell. \param cell Destination. \param text New text. \return True for a valid cell. */
    QOTIK_WIDGETS_EXPORT bool setData(ModelIndex cell, const std::string& text) override;

private:
    struct Node
    {
        ModelIndex               parent;
        std::vector<std::string> cells;
        std::vector<std::size_t> children;
        int                      row;
    };

    bool              valid(ModelIndex cell) const;
    int               columns;
    std::size_t       base = 1;
    std::vector<Node> nodes;
};

/** \} */
} // namespace qotik
