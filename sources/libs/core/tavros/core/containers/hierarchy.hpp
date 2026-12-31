#pragma once

#include <tavros/core/debug/assert.hpp>
#include <tavros/core/defines.hpp>

#include <cstddef>
#include <iterator>
#include <type_traits>

namespace tavros::core
{

    template<class D, bool Reverse = false>
    class hierarchy_iterator;

    template<class D, bool Reverse = false>
    class hierarchy_children_range;

    /**
     * @brief Intrusive tree node (CRTP): links to parent, siblings and children.
     *
     * NOTE: Does not own nodes. Lifetime management is up to the user.
     */
    template<class Derived>
    class hierarchy
    {
    private:
        using T = Derived;

    public:
        using iteration_range = hierarchy_children_range<T>;
        using const_iteration_range = hierarchy_children_range<const T>;
        using reverse_iteration_range = hierarchy_children_range<T, true>;
        using reverse_const_iteration_range = hierarchy_children_range<const T, true>;

    protected:
        constexpr hierarchy() noexcept = default;

    public:
        /// @brief Destroys the node. NOTE: Does not delete child nodes or user data!
        ~hierarchy() noexcept = default;

        /// @brief Returns a range over child nodes.
        [[nodiscard]] constexpr iteration_range children() noexcept
        {
            return iteration_range(m_first_child);
        }

        /// @copydoc children()
        [[nodiscard]] constexpr const_iteration_range children() const noexcept
        {
            return const_iteration_range(m_first_child);
        }

        /// @brief Returns a range over child nodes, last to first.
        [[nodiscard]] constexpr reverse_iteration_range children_reversed() noexcept
        {
            return reverse_iteration_range(m_last_child);
        }

        /// @copydoc children_reversed()
        [[nodiscard]] constexpr reverse_const_iteration_range children_reversed() const noexcept
        {
            return reverse_const_iteration_range(m_last_child);
        }

        /// @brief Returns the parent node, or nullptr.
        [[nodiscard]] constexpr T* parent() noexcept
        {
            return m_parent;
        }

        /// @copydoc parent()
        [[nodiscard]] constexpr const T* parent() const noexcept
        {
            return m_parent;
        }

        /// @brief Returns the next sibling, or nullptr.
        [[nodiscard]] constexpr T* next() noexcept
        {
            return m_next;
        }

        /// @copydoc next()
        [[nodiscard]] constexpr const T* next() const noexcept
        {
            return m_next;
        }

        /// @brief Returns the previous sibling, or nullptr.
        [[nodiscard]] constexpr T* prev() noexcept
        {
            return m_prev;
        }

        /// @copydoc prev()
        [[nodiscard]] constexpr const T* prev() const noexcept
        {
            return m_prev;
        }

        /// @brief Returns the first child, or nullptr.
        [[nodiscard]] constexpr T* first_child() noexcept
        {
            return m_first_child;
        }

        /// @copydoc first_child()
        [[nodiscard]] constexpr const T* first_child() const noexcept
        {
            return m_first_child;
        }

        /// @brief Returns the last child, or nullptr.
        [[nodiscard]] constexpr T* last_child() noexcept
        {
            return m_last_child;
        }

        /// @copydoc last_child()
        [[nodiscard]] constexpr const T* last_child() const noexcept
        {
            return m_last_child;
        }

        /// @brief Returns true if there is no previous sibling.
        [[nodiscard]] constexpr bool is_first() const noexcept
        {
            return m_prev == nullptr;
        }

        /// @brief Returns true if there is no next sibling.
        [[nodiscard]] constexpr bool is_last() const noexcept
        {
            return m_next == nullptr;
        }

        /// @brief Returns true if there is no parent and no previous sibling.
        [[nodiscard]] constexpr bool is_root() const noexcept
        {
            return m_parent == nullptr && is_first();
        }

        /// @brief Returns true if this node is an ancestor of @p node.
        [[nodiscard]] constexpr bool is_parent_of(const T* node) const noexcept
        {
            return node ? node->is_child_of(get_this()) : false;
        }

        /// @brief Returns true if this node is a descendant of @p node.
        [[nodiscard]] constexpr bool is_child_of(const T* node) const noexcept
        {
            if (!node) {
                return false;
            }

            for (const T* curr = m_parent; curr != nullptr; curr = curr->m_parent) {
                if (curr == node) {
                    return true;
                }
            }

            return false;
        }

        /// @brief Inserts a detached node (with its siblings) as the first child.
        constexpr void insert_first_child(T* insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(nullptr, m_first_child, get_this(), first_of(insert), last_of(insert));
        }

        /// @brief Inserts a detached node (with its siblings) as the last child.
        constexpr void insert_last_child(T* insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(m_last_child, nullptr, get_this(), first_of(insert), last_of(insert));
        }

        /// @brief Same as insert_last_child(), for one or more nodes.
        template<typename... Args>
        constexpr void add_child(T* first, Args... rest) noexcept
        {
            insert_last_child(first);
            (insert_last_child(rest), ...);
        }

        /// @brief Inserts a detached node (with its siblings) before this one.
        constexpr void insert_before(T* insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(m_prev, get_this(), m_parent, first_of(insert), last_of(insert));
        }

        /// @brief Inserts a detached node (with its siblings) after this one.
        constexpr void insert_after(T* insert) noexcept
        {
            TAV_ASSERT(insert);
            TAV_ASSERT(!insert->m_parent);
            insertion_helper(get_this(), m_next, m_parent, first_of(insert), last_of(insert));
        }

        /// @brief Detaches this node, keeping its children.
        constexpr void extract() noexcept
        {
            extraction_helper(get_this(), get_this());
        }

        /// @brief Detaches all children. Returns the first of them, or nullptr.
        [[nodiscard]] constexpr T* extract_children() noexcept
        {
            if (!m_first_child) {
                return nullptr;
            }
            return extraction_helper(m_first_child, m_last_child);
        }

        /// @brief Returns true if the node has at least one child.
        [[nodiscard]] constexpr bool has_children() const noexcept
        {
            TAV_ASSERT(!!m_first_child == !!m_last_child);
            return m_first_child != nullptr;
        }

        /// @brief Returns the first node of the sibling list containing @p node.
        [[nodiscard]] static constexpr T* first_of(T* node) noexcept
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

        /// @brief Returns the last node of the sibling list containing @p node.
        [[nodiscard]] static constexpr T* last_of(T* node) noexcept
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

        /// @brief Returns the root of the hierarchy containing @p node.
        [[nodiscard]] static constexpr T* root_of(T* node) noexcept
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
        /// @brief Links [first_insert, last_insert] between @p left and @p right under @p parent.
        constexpr void insertion_helper(T* left, T* right, T* parent, T* first_insert, T* last_insert) noexcept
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

        /// @brief Detaches [left, right], keeping their mutual links. Returns the first node.
        constexpr T* extraction_helper(T* left, T* right) noexcept
        {
            TAV_ASSERT(left || right);

            // A null end means "up to the end of the sibling list"
            if (!right) {
                right = last_of(left);
            } else if (!left) {
                left = first_of(right);
            }

            auto parent = left->m_parent;
            auto before = left->m_prev;
            auto after = right->m_next;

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
        [[nodiscard]] constexpr T* get_this() noexcept
        {
            return static_cast<T*>(this);
        }

        [[nodiscard]] constexpr const T* get_this() const noexcept
        {
            return static_cast<const T*>(this);
        }

    protected:
        template<class>
        friend class hierarchy;

        T* m_parent = nullptr;
        T* m_next = nullptr;
        T* m_prev = nullptr;
        T* m_first_child = nullptr;
        T* m_last_child = nullptr;
    };


    /// @brief Forward iterator over sibling nodes. Walks prev() if Reverse.
    template<class T, bool Reverse>
    class hierarchy_iterator
    {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = std::remove_const_t<T>;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

    public:
        constexpr hierarchy_iterator() noexcept = default;

        constexpr explicit hierarchy_iterator(T* node) noexcept
            : m_node(node)
        {
        }

        [[nodiscard]] constexpr reference operator*() const noexcept
        {
            return *m_node;
        }

        [[nodiscard]] constexpr pointer operator->() const noexcept
        {
            return m_node;
        }

        /// @brief Advances to the next node. NOTE: Must not be called on end()!
        constexpr hierarchy_iterator& operator++() noexcept
        {
            if constexpr (Reverse) {
                m_node = m_node->prev();
            } else {
                m_node = m_node->next();
            }
            return *this;
        }

        constexpr hierarchy_iterator operator++(int) noexcept
        {
            auto tmp = *this;
            ++(*this);
            return tmp;
        }

        [[nodiscard]] friend constexpr bool operator==(const hierarchy_iterator& a, const hierarchy_iterator& b) noexcept
        {
            return a.m_node == b.m_node;
        }

        [[nodiscard]] friend constexpr bool operator!=(const hierarchy_iterator& a, const hierarchy_iterator& b) noexcept
        {
            return a.m_node != b.m_node;
        }

    private:
        T* m_node = nullptr;
    };


    /// @brief Non-owning range over child nodes.
    template<class T, bool Reverse>
    class hierarchy_children_range
    {
    public:
        using iterator = hierarchy_iterator<T, Reverse>;

    public:
        constexpr explicit hierarchy_children_range(T* start) noexcept
            : m_start(start)
        {
        }

        [[nodiscard]] constexpr iterator begin() const noexcept
        {
            return iterator(m_start);
        }

        [[nodiscard]] constexpr iterator end() const noexcept
        {
            return iterator();
        }

    private:
        T* m_start;
    };

} // namespace tavros::core
