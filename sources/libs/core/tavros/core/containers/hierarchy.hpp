#pragma once

#include <tavros/core/debug/assert.hpp>
#include <tavros/core/defines.hpp>

namespace tavros::core
{

    template<class D>
    class hierarchy_iterator;

    template<class D>
    class hierarchy_children_range;

    /**
     * @brief Represents a hierarchical tree node structure.
     *
     * Each node can contain arbitrary user data (`T*`) and maintain relationships
     * to its parent, siblings, and children. The class provides basic methods for
     * insertion, extraction, and traversal of nodes within a hierarchy.
     *
     * @tparam T Type of the data stored in each node.
     */
    template<class Derived>
    class hierarchy
    {
    public:
        using node_ptr = Derived*;             ///< Pointer to a hierarchy node.
        using const_node_ptr = const Derived*; ///< Constant pointer to a hierarchy node.
        using iteration_range = hierarchy_children_range<Derived>;
        using const_iteration_range = hierarchy_children_range<const Derived>;

    protected:
        /**
         * @brief Constructs an empty hierarchy node without attached data.
         */
        hierarchy() noexcept
            : m_parent(nullptr)
            , m_next(nullptr)
            , m_prev(nullptr)
            , m_first_child(nullptr)
            , m_last_child(nullptr)
        {
        }

    public:
        /**
         * @brief Destroys the node.
         *
         * Does not delete child nodes or user data. Ownership and lifetime management
         * are the responsibility of the user.
         */
        ~hierarchy() noexcept = default;

        /**
         * @brief Returns a range object for iterating over child nodes.
         * @return Range with begin()/end() for use in range-based for loops.
         */
        [[nodiscard]] iteration_range children() noexcept
        {
            return iteration_range(m_first_child);
        }

        /**
         * @brief Returns a constant range object for iterating over child nodes.
         * @return Constant range with begin()/end().
         */
        [[nodiscard]] const_iteration_range children() const noexcept
        {
            return const_iteration_range(m_first_child);
        }

        /**
         * @brief Returns the parent node.
         * @return Pointer to the parent node, or nullptr if this is a root node.
         */
        [[nodiscard]] node_ptr parent() noexcept
        {
            return m_parent;
        }

        /// @copydoc parent()
        [[nodiscard]] const_node_ptr parent() const noexcept
        {
            return m_parent;
        }

        /**
         * @brief Returns the next sibling node.
         * @return Pointer to the next sibling, or nullptr if this is the last sibling.
         */
        [[nodiscard]] node_ptr next() noexcept
        {
            return m_next;
        }

        /// @copydoc next()
        [[nodiscard]] const_node_ptr next() const noexcept
        {
            return m_next;
        }

        /**
         * @brief Returns the previous sibling node.
         * @return Pointer to the previous sibling, or nullptr if this is the first sibling.
         */
        [[nodiscard]] node_ptr prev() noexcept
        {
            return m_prev;
        }

        /// @copydoc prev()
        [[nodiscard]] const_node_ptr prev() const noexcept
        {
            return m_prev;
        }

        /**
         * @brief Returns the first child node.
         * @return Pointer to the first child, or nullptr if there are no children.
         */
        [[nodiscard]] node_ptr first_child() noexcept
        {
            return m_first_child;
        }

        /// @copydoc first_child()
        [[nodiscard]] const_node_ptr first_child() const noexcept
        {
            return m_first_child;
        }

        /**
         * @brief Returns the last child node.
         * @return Pointer to the last child, or nullptr if there are no children.
         */
        [[nodiscard]] node_ptr last_child() noexcept
        {
            return m_last_child;
        }

        /// @copydoc last_child()
        [[nodiscard]] const_node_ptr last_child() const noexcept
        {
            return m_last_child;
        }

        /**
         * @brief Checks whether a node is the first in a sibling sequence.
         */
        [[nodiscard]] bool is_first() const noexcept
        {
            return m_prev == nullptr;
        }

        /**
         * @brief Checks whether a node is the last in a sibling sequence.
         */
        [[nodiscard]] bool is_last() const noexcept
        {
            return m_next == nullptr;
        }

        /**
         * @brief Checks whether a node is the root node.
         */
        [[nodiscard]] bool is_root() const noexcept
        {
            return m_parent == nullptr && is_first();
        }

        /**
         * @brief Checks whether the current node is the parent of `node`.
         * @param node Potential child (descendant) node.
         * @return True if @node is in the subtree below this node, false otherwise.
         */
        [[nodiscard]] bool is_parent_of(const_node_ptr node) const noexcept
        {
            return node ? node->is_child_of(get_this()) : false;
        }

        /**
         * @brief Checks whether the current node is a child of `node`.
         * @param node Potential parent (ancestor) node.
         * @return True if @node is found in the parent chain above this node, false otherwise.
         */
        [[nodiscard]] bool is_child_of(const_node_ptr node) const noexcept
        {
            if (!node) {
                return false;
            }

            for (node_ptr curr = m_parent; curr != nullptr; curr = curr->m_parent) {
                if (curr == node) {
                    return true;
                }
            }

            return false;
        }

        /**
         * @brief Inserts a node (or range of nodes) as the first child.
         * @param insert Node to insert as the first child.
         */
        void insert_first_child(node_ptr insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(nullptr, m_first_child, get_this(), first_of(insert), last_of(insert));
        }

        /**
         * @brief Inserts a node (or range of nodes) as the last child.
         * @param insert Node to insert as the last child.
         */
        void insert_last_child(node_ptr insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(m_last_child, nullptr, get_this(), first_of(insert), last_of(insert));
        }

        /**
         * @brief Inserts a node (or range of nodes) as the last child.
         * @param insert Node to insert as the last child. (alias to insert_last_child)
         */
        template<typename... Args>
        void add_child(node_ptr first, Args... rest) noexcept
        {
            insert_last_child(first);
            (insert_last_child(rest), ...);
        }

        /**
         * @brief Inserts a node (or range of nodes) before the current node.
         * @param insert Node to insert before this node.
         */
        void insert_before(node_ptr insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(m_prev, get_this(), m_parent, first_of(insert), last_of(insert));
        }

        /**
         * @brief Inserts a node (or range of nodes) after the current node.
         * @param insert Node to insert after this node.
         */
        void insert_after(node_ptr insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(get_this(), m_next, m_parent, first_of(insert), last_of(insert));
        }

        /**
         * @brief Detaches this node from its parent and sibling list.
         *
         * The node retains its children. It becomes a standalone hierarchy subtree.
         */
        void extract() noexcept
        {
            extraction_helper(get_this(), get_this());
        }

        /**
         * @brief Detaches and returns the list of all child nodes.
         * @return Pointer to the first child in the extracted list, or nullptr if none.
         */
        [[nodiscard]] node_ptr extract_children() noexcept
        {
            if (!m_first_child) {
                return nullptr;
            }
            return extraction_helper(m_first_child, m_last_child);
        }

        /**
         * @brief Checks whether the node has any children.
         * @return True if the node has at least one child, false otherwise.
         */
        bool has_children() const noexcept
        {
            TAV_ASSERT(!!m_first_child == !!m_last_child);
            return static_cast<bool>(m_first_child);
        }

    public:
        /**
         * @brief Returns the first node in a sibling list.
         * @param node Any node in the list.
         * @return Pointer to the first node in the chain.
         */
        static node_ptr first_of(node_ptr node) noexcept
        {
            TAV_ASSERT(node);

            if (auto p = node->m_parent) {
                TAV_ASSERT(p->m_first_child);
                return p->m_first_child;
            }

            while (node->m_prev) {
                node = node->m_prev;
            }

            return node;
        }

        /**
         * @brief Returns the last node in a sibling list.
         * @param node Any node in the list.
         * @return Pointer to the last node in the chain.
         */
        static node_ptr last_of(node_ptr node) noexcept
        {
            TAV_ASSERT(node);

            if (auto p = node->m_parent) {
                TAV_ASSERT(p->m_last_child);
                return p->m_last_child;
            }

            while (node->m_next) {
                node = node->m_next;
            }

            return node;
        }

        /**
         * @brief Returns the root node of the hierarchy.
         * @param node Any node in the hierarchy.
         * @return Pointer to the root node.
         */
        static node_ptr root_of(node_ptr node) noexcept
        {
            TAV_ASSERT(node);

            while (node->m_parent) {
                node = node->m_parent;
            }

            while (node->m_prev) {
                node = node->m_prev;
            }

            return node;
        }

    protected:
        /**
         * @brief Internal helper for inserting a sequence of nodes.
         *
         * Links the range [first_insert, last_insert] between @p left and @p right,
         * updating their parent pointers and sibling links.
         */
        void insertion_helper(node_ptr left, node_ptr right, node_ptr parent, node_ptr first_insert, node_ptr last_insert) noexcept
        {
            TAV_ASSERT(left || right || parent);
            TAV_ASSERT(first_insert && last_insert);
            TAV_ASSERT(!first_insert->m_prev && !last_insert->m_next);
            TAV_ASSERT(first_insert != parent && first_insert != left && first_insert != right);
            TAV_ASSERT(last_insert != parent && last_insert != left && last_insert != right);

#if TAV_DEBUG
            for (auto it = first_insert; it; it = it->m_next) {
                TAV_ASSERT(nullptr == it->m_parent);
            }


            if (left && right) {
                TAV_ASSERT(left->m_parent == right->m_parent);
                TAV_ASSERT(left->m_next == right);
                TAV_ASSERT(right->m_prev == left);
                TAV_ASSERT(left != right);
            }

            if (parent) {
                TAV_ASSERT(parent != left && parent != right);

                if (left) {
                    bool has_child = false;
                    TAV_ASSERT(left->m_parent == parent);
                    for (auto it = parent->m_first_child; it; it = it->m_next) {
                        if (it == left) {
                            has_child = true;
                            break;
                        }
                    }
                    TAV_ASSERT(has_child);
                }

                if (right) {
                    bool has_child = false;
                    TAV_ASSERT(right->m_parent == parent);
                    for (auto it = parent->m_first_child; it; it = it->m_next) {
                        if (it == right) {
                            has_child = true;
                            break;
                        }
                    }
                    TAV_ASSERT(has_child);
                }
            }
#endif

            if (parent) {
                // set the whole sibling sequence of the parent and get a
                // pointer to the last node of the sibling sequence

                for (auto it = first_insert; it; it = it->m_next) {
                    it->m_parent = parent;
                    if (it == last_insert) {
                        break;
                    }
                }

                if (left) {
                    left->m_next = first_insert;
                    first_insert->m_prev = left;
                } else {
                    parent->m_first_child = first_insert;
                }

                if (right) {
                    right->m_prev = last_insert;
                    last_insert->m_next = right;
                } else {
                    parent->m_last_child = last_insert;
                }
            } else {
                if (left) {
                    left->m_next = first_insert;
                    first_insert->m_prev = left;
                }
                if (right) {
                    right->m_prev = last_insert;
                    last_insert->m_next = right;
                }
            }
        }

        /**
         * @brief Internal helper for extracting a sequence of nodes.
         *
         * Detaches the range [left, right] from the hierarchy while keeping internal
         * links between nodes intact. Returns pointer to the first node in the range.
         */
        node_ptr extraction_helper(node_ptr left, node_ptr right) noexcept
        {
            TAV_ASSERT(left || right);

            // Restore pointers to both left and right nodes
            if (!right) {
                right = last_of(left);
            } else if (!left) {
                left = first_of(right);
            }

            auto parent = left->m_parent;
            auto before = left->m_prev;
            auto after = right->m_next;

            // If the left node has a previous sibling and the right node has a next sibling
            if (before && after) {
                before->m_next = after;
                after->m_prev = before;
                left->m_prev = nullptr;
                right->m_next = nullptr;
            } else if (before || after) {
                if (before) {
                    before->m_next = nullptr;
                    left->m_prev = nullptr;
                } else {
                    after->m_prev = nullptr;
                    right->m_next = nullptr;
                }
            }

            // Separate from parent
            if (parent) {
                if (left == parent->m_first_child && right == parent->m_last_child) {
                    parent->m_first_child = nullptr;
                    parent->m_last_child = nullptr;
                } else if (left == parent->m_first_child) {
                    parent->m_first_child = after;
                } else if (right == parent->m_last_child) {
                    parent->m_last_child = before;
                }

                for (auto it = left; it; it = it->m_next) {
                    it->m_parent = nullptr;
                    if (it == right) {
                        break;
                    }
                }
            }

            return left;
        }

    private:
        node_ptr get_this() noexcept
        {
            return static_cast<node_ptr>(this);
        }

        const_node_ptr get_this() const noexcept
        {
            return static_cast<const_node_ptr>(this);
        }

    protected:
        template<class>
        friend class hierarchy;

        node_ptr m_parent;
        node_ptr m_next;
        node_ptr m_prev;
        node_ptr m_first_child;
        node_ptr m_last_child;
    };


    /**
     * @brief Forward iterator for traversing hierarchy nodes.
     *
     * Provides forward iteration over a sequence of sibling nodes.
     * The iterator stores a pointer to the current node and advances
     * to the next sibling using hierarchy::next().
     *
     * Supports both mutable and constant node types:
     * - hierarchy_iterator<T> provides mutable access to nodes.
     * - hierarchy_iterator<const T> provides constant access to nodes.
     *
     * @tparam T Type of the hierarchy node.
     */
    template<class T>
    class hierarchy_iterator
    {
    public:
        using node_ptr = T*;                                 ///< Pointer to the current node.
        using reference = T&;                                ///< Reference to the current node.
        using pointer = T*;                                  ///< Pointer type returned by operator->().
        using difference_type = std::ptrdiff_t;              ///< Type used to represent iterator differences.
        using iterator_category = std::forward_iterator_tag; ///< Iterator category.

    public:
        /**
         * @brief Constructs an iterator pointing to the specified node.
         * @param node Pointer to the initial node, or nullptr for an end iterator.
         */
        explicit hierarchy_iterator(node_ptr node) noexcept
            : m_node(node)
        {
        }

        /**
         * @brief Returns a reference to the current node.
         * @return Reference to the current node.
         *
         * The iterator must not be an end iterator when dereferenced.
         */
        reference operator*() const noexcept
        {
            return *m_node;
        }

        /**
         * @brief Returns a pointer to the current node.
         * @return Pointer to the current node.
         *
         * The iterator must not be an end iterator when dereferenced.
         */
        pointer operator->() const noexcept
        {
            return m_node;
        }

        /**
         * @brief Advances the iterator to the next sibling node.
         * @return Reference to this iterator.
         *
         * If the iterator points to nullptr, it remains unchanged.
         */
        hierarchy_iterator& operator++() noexcept
        {
            if (m_node) {
                m_node = m_node->next();
            }
            return *this;
        }

        /**
         * @brief Advances the iterator to the next sibling node.
         * @return Iterator representing the previous position.
         */
        hierarchy_iterator operator++(int) noexcept
        {
            hierarchy_iterator tmp(*this);
            ++(*this);
            return tmp;
        }

        /**
         * @brief Checks whether two iterators point to the same node.
         * @param a First iterator.
         * @param b Second iterator.
         * @return True if both iterators point to the same node.
         */
        friend bool operator==(const hierarchy_iterator& a, const hierarchy_iterator& b) noexcept
        {
            return a.m_node == b.m_node;
        }

        /**
         * @brief Checks whether two iterators point to different nodes.
         * @param a First iterator.
         * @param b Second iterator.
         * @return True if the iterators point to different nodes.
         */
        friend bool operator!=(const hierarchy_iterator& a, const hierarchy_iterator& b) noexcept
        {
            return a.m_node != b.m_node;
        }

    private:
        node_ptr m_node; ///< Pointer to the current node.
    };


    /**
     * @brief Represents a range of child nodes in a hierarchy.
     *
     * Provides begin() and end() iterators for traversing the direct
     * children of a hierarchy node.
     *
     * The range does not own the nodes. It stores a pointer to the first
     * child and traverses the sibling sequence until nullptr is reached.
     *
     * Supports both mutable and constant iteration depending on T:
     * - hierarchy_children_range<T> provides mutable access.
     * - hierarchy_children_range<const T> provides constant access.
     *
     * @tparam T Type of the hierarchy node.
     */
    template<class T>
    class hierarchy_children_range
    {
    public:
        using node_ptr = T*;                    ///< Pointer to a hierarchy node.
        using iterator = hierarchy_iterator<T>; ///< Iterator type for traversing child nodes.

    public:
        /**
         * @brief Constructs a range beginning at the specified child node.
         * @param first Pointer to the first child, or nullptr if there are no children.
         */
        explicit hierarchy_children_range(node_ptr first) noexcept
            : m_first(first)
        {
        }

        /**
         * @brief Returns an iterator to the first child node.
         * @return Iterator pointing to the first child, or end() if the range is empty.
         */
        iterator begin() const noexcept
        {
            return iterator(m_first);
        }

        /**
         * @brief Returns the end iterator.
         * @return Iterator representing the end of the range.
         *
         * The end iterator is represented by nullptr.
         */
        iterator end() const noexcept
        {
            return iterator(nullptr);
        }

    private:
        node_ptr m_first; ///< Pointer to the first child node.
    };


} // namespace tavros::core