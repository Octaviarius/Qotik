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

/** \brief Editable in-memory tree with a common column count.
 * Appending rows preserves existing indices. Inserting before a sibling,
 * removing rows, clearing or changing the column count emits reset.
 * Reacquire all indices, including parent indices, after a reset. */
class StringModel : public ItemModel
{
public:
    /** \brief Creates an empty model. \param columns Positive column count. */
    QOTIK_WIDGETS_EXPORT explicit StringModel(int columns = 1);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~StringModel() override;

    /** \brief Adds a row and signals insertion. \param values Initial cells, padded with empty strings.
     * \param parent Parent in column zero. \return First cell. \throws std::invalid_argument For invalid rows.
     * \throws std::length_error If the row count or stable key space would overflow. */
    QOTIK_WIDGETS_EXPORT ModelIndex appendRow(std::vector<std::string> values = {}, ModelIndex parent = {}) override;

    /** \brief Appends sibling rows on the GUI thread in one operation.
     * Empty input produces no signal. A successful nonempty batch emits rowsInserted once,
     * after all rows are visible. Existing indices stay valid. Validation and allocation
     * failures leave the model unchanged. Exceptions from observers propagate after commit.
     * Keep the model alive until all synchronous observers have returned.
     * \param rows Initial rows, each padded to the column count with empty strings.
     * \param parent Root sentinel or a valid cell in column zero of this model.
     * \return First cell of the first new row, or an invalid index for an empty batch.
     * \throws std::invalid_argument For an invalid parent or a row with too many columns.
     * \throws std::length_error If the row count or stable key space would overflow.
     */
    QOTIK_WIDGETS_EXPORT ModelIndex appendRows(std::vector<std::vector<std::string>> rows,
                                               ModelIndex                            parent = {}) override;

    /** \brief Changes every row's width. New cells are empty. Shrinking discards trailing cells.
     * \param columns Requested field count. \return False for a nonpositive count. */
    QOTIK_WIDGETS_EXPORT bool setColumnCount(int columns) override;

    /** \brief Inserts one row, padding omitted cells with empty text.
     * \param row Sibling position, including rowCount(parent) to append.
     * \param values Initial cells. \param parent Parent in column zero, or root.
     * \return New first cell, or an invalid index for an invalid position or parent.
     * \throws std::invalid_argument For too many cells. \throws std::length_error If keys or rows overflow. */
    QOTIK_WIDGETS_EXPORT ModelIndex insertRow(int                      row,
                                              std::vector<std::string> values = {},
                                              ModelIndex               parent = {}) override;

    /** \brief Removes a row and its entire subtree.
     * \param row Sibling position. \param parent Parent in column zero, or root.
     * \return False for an invalid position or parent. */
    QOTIK_WIDGETS_EXPORT bool removeRow(int row, ModelIndex parent = {}) override;

    /** \brief Removes all rows and invalidates their indices. \return True on success. */
    QOTIK_WIDGETS_EXPORT bool clear() override;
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
        std::size_t              parent;
        std::vector<std::string> cells;
        std::vector<std::size_t> children;
        int                      row;
    };

    ModelIndex        insert(std::vector<std::string>* rows, std::size_t count, ModelIndex parent, int before = -1);
    std::size_t       nextBase() const;
    bool              valid(ModelIndex cell) const;
    int               columns;
    std::size_t       base = 1;
    std::vector<Node> nodes;
};

/** \} */
} // namespace qotik
