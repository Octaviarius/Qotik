/**
 * \file
 * \brief Hierarchical item data.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/Widgets.h>
#include <string>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

class ItemModel;
/** \brief Identifies a cell until its model resets or is destroyed. An empty index represents the root. */
struct ModelIndex
{
    /** \brief Creates the root sentinel. */
    ModelIndex() = default;
    /** \brief Identifies one cell. \param owner Borrowed model. \param key Stable unique row identifier.
     * \param row Sibling position. \param column Cell number. */
    ModelIndex(const ItemModel* owner, std::size_t key, int row, int column)
        : model(owner)
        , id(key)
        , row(row)
        , column(column)
    {
    }

    const ItemModel* model  = nullptr; /**< Source model. */
    std::size_t      id     = 0;       /**< Row key shared by its columns. */
    int              row    = -1;      /**< Zero-based sibling position. */
    int              column = -1;      /**< Zero-based column. */
    /** \brief Returns whether this represents a cell instead of the root. */
    bool isValid() const noexcept
    {
        return model && row >= 0 && column >= 0;
    }

    /** \brief Compares cell identity. \param other Second index. \return True for equal cells. */
    bool operator==(ModelIndex other) const noexcept
    {
        return model == other.model && id == other.id && row == other.row && column == other.column;
    }

    /** \brief Compares cell identity. \param other Second index. \return True for different cells. */
    bool operator!=(ModelIndex other) const noexcept
    {
        return !(*this == other);
    }
};

/** \brief GUI-thread source for item views. Use column zero to access descendants.
 *
 * Read-only sources need only implement the queries. Optional editing operations
 * reject changes by default. Notify observers after committing a mutation.
 * Emit rowsInserted for appends that preserve all indices and reset when existing
 * keys or sibling positions become invalid. Keep the model alive during notification.
 */
class ItemModel
{
public:
    /** \brief Releases the data source. */
    virtual ~ItemModel()                                                            = default;
    /** \brief Returns the number of child rows. \param parent Parent or root. */
    virtual int rowCount(ModelIndex parent = {}) const                              = 0;
    /** \brief Returns the number of columns. \param parent Parent or root. */
    virtual int columnCount(ModelIndex parent = {}) const                           = 0;
    /** \brief Returns a cell or the invalid index. \param row Sibling position. \param column Field number. \param
     * parent Parent or root. */
    virtual ModelIndex index(int row, int column = 0, ModelIndex parent = {}) const = 0;
    /** \brief Returns the parent or root. \param cell Source cell. */
    virtual ModelIndex parent(ModelIndex cell) const                                = 0;
    /** \brief Returns the UTF-8 display string. \param cell Source cell. */
    virtual std::string data(ModelIndex cell) const                                 = 0;
    /** \brief Attempts an edit. \param cell Destination. \param text UTF-8 value. \return True if accepted. */
    virtual bool setData(ModelIndex cell, const std::string& text)
    {
        (void)cell;
        (void)text;
        return false;
    }

    /** \brief Requests a common column count. \param columns Positive number of fields.
     * \return True if accepted. An actual change invalidates all indices. */
    virtual bool setColumnCount(int columns)
    {
        (void)columns;
        return false;
    }

    /** \brief Appends one row, empty by default. Existing indices stay valid.
     * \param values Initial cells. \param parent Parent in column zero, or root.
     * \return First cell of the new row, or an invalid index if unsupported. */
    virtual ModelIndex appendRow(std::vector<std::string> values = {}, ModelIndex parent = {})
    {
        (void)values;
        (void)parent;
        return {};
    }

    /** \brief Appends sibling rows in one operation. Existing indices stay valid.
     * \param rows Initial rows. \param parent Parent in column zero, or root.
     * \return First new cell, or an invalid index for an empty batch or unsupported operation. */
    virtual ModelIndex appendRows(std::vector<std::vector<std::string>> rows, ModelIndex parent = {})
    {
        (void)rows;
        (void)parent;
        return {};
    }

    /** \brief Inserts before a sibling. Insertion at the end is an append.
     * \param row Zero-based position. \param values Initial cells. \param parent Parent in column zero, or root.
     * \return New first cell, or an invalid index if rejected. Reacquire old indices after reset. */
    virtual ModelIndex insertRow(int row, std::vector<std::string> values = {}, ModelIndex parent = {})
    {
        (void)row;
        (void)values;
        (void)parent;
        return {};
    }

    /** \brief Removes a row and its descendants, invalidating all indices.
     * \param row Zero-based sibling position. \param parent Parent in column zero, or root.
     * \return True if the row was removed. */
    virtual bool removeRow(int row, ModelIndex parent = {})
    {
        (void)row;
        (void)parent;
        return false;
    }

    /** \brief Removes all rows, retaining the column count. \return True if accepted. */
    virtual bool clear()
    {
        return false;
    }

    Signal<ModelIndex> dataChanged;  /**< Cell content changed. */
    Signal<>           rowsInserted; /**< Structure grew without invalidating existing indices. */
    Signal<>           reset;        /**< All indices were invalidated. */
};

/** \} */
} // namespace qotik
