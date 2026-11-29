#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace tavros::ui
{

    /// Id of an icon registered in the tree view, 0 means no icon
    using tree_icon_id = uint32_t;

    class tree_model;

    class tree_node
    {
    public:
        std::string  text;
        std::string  data;              // user data, for example a file path
        tree_icon_id icon = 0;
        tree_icon_id expanded_icon = 0; // 0: same as icon

        tree_node(const tree_node&) = delete;
        tree_node& operator=(const tree_node&) = delete;

        tree_node& add_child(std::string child_text, tree_icon_id child_icon = 0);

        void clear_children() noexcept;

        const std::vector<std::unique_ptr<tree_node>>& children() const noexcept
        {
            return m_children;
        }

        /// nullptr only for the root
        tree_node* parent() const noexcept
        {
            return m_parent;
        }

        /// Unique within the model, never reused
        uint64_t id() const noexcept
        {
            return m_id;
        }

        bool is_expanded() const noexcept
        {
            return m_expanded;
        }

        void set_expanded(bool expanded) noexcept;

        /// Shows the expander even without children, so they can be added on demand
        void set_expandable(bool expandable) noexcept;

        bool is_expandable() const noexcept
        {
            return m_expandable || !m_children.empty();
        }

    private:
        friend class tree_model;

        tree_node(tree_model& model, tree_node* parent, uint64_t id) noexcept
            : m_model(model)
            , m_parent(parent)
            , m_id(id)
        {
        }

    private:
        tree_model&                             m_model;
        tree_node*                              m_parent;
        uint64_t                                m_id;
        std::vector<std::unique_ptr<tree_node>> m_children;
        bool                                    m_expanded = false;
        bool                                    m_expandable = false;
    };

    /// Owns the nodes. The root is invisible, its children are the top level items.
    class tree_model
    {
    public:
        tree_model()
            : m_root(new tree_node(*this, nullptr, 0))
        {
            m_root->m_expanded = true;
        }

        tree_model(const tree_model&) = delete;
        tree_model& operator=(const tree_model&) = delete;

        tree_node& root() noexcept
        {
            return *m_root;
        }

        /// Changes whenever the set of visible rows may have changed
        uint64_t revision() const noexcept
        {
            return m_revision;
        }

        /// nullptr if there is no such node (any more)
        tree_node* find(uint64_t id) noexcept
        {
            return find_in(*m_root, id);
        }

    private:
        friend class tree_node;

        static tree_node* find_in(tree_node& node, uint64_t id) noexcept
        {
            if (node.m_id == id) {
                return &node;
            }
            for (auto& child : node.m_children) {
                if (auto* found = find_in(*child, id)) {
                    return found;
                }
            }
            return nullptr;
        }

    private:
        std::unique_ptr<tree_node> m_root;
        uint64_t                   m_next_id = 1;
        uint64_t                   m_revision = 1;
    };

    inline tree_node& tree_node::add_child(std::string child_text, tree_icon_id child_icon)
    {
        auto& child = *m_children.emplace_back(new tree_node(m_model, this, m_model.m_next_id++));
        child.text = std::move(child_text);
        child.icon = child_icon;
        ++m_model.m_revision;
        return child;
    }

    inline void tree_node::clear_children() noexcept
    {
        m_children.clear();
        ++m_model.m_revision;
    }

    inline void tree_node::set_expanded(bool expanded) noexcept
    {
        if (m_parent && m_expanded != expanded) {
            m_expanded = expanded;
            ++m_model.m_revision;
        }
    }

    inline void tree_node::set_expandable(bool expandable) noexcept
    {
        m_expandable = expandable;
        ++m_model.m_revision;
    }

} // namespace tavros::ui
