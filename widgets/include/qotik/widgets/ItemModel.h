/**
 * \file
 * \brief Hierarchical item data.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/Widgets.h>
#include <string>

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

/** \brief GUI-thread source for list, table and tree views. Use column zero to access descendants.
 * Notify observers after each mutation. Keep the model alive during synchronous notification. */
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

    Signal<ModelIndex> dataChanged;  /**< Cell content changed. */
    Signal<>           rowsInserted; /**< Structure grew without invalidating existing indices. */
    Signal<>           reset;        /**< All indices were invalidated. */
};

/** \} */
} // namespace qotik
