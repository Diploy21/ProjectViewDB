#include "ProjectTreeModel.h"
#include <QDebug>

namespace ProjectDB {

ProjectTreeModel::ProjectTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
{}

void ProjectTreeModel::clearNodes()
{
    for (auto *n : m_nodeMap)
        delete n;
    m_nodeMap.clear();
    m_root.children.clear();
}

void ProjectTreeModel::buildTree()
{
    clearNodes();


    for (const auto &p : m_flat)
    {
        auto *node = new Node;
        node->data = p;
        m_nodeMap[p.id] = node;
    }

    for (auto *node : m_nodeMap)
    {
        if (node->data.parentId == -1)
        {
            node->parentNode = &m_root;
            m_root.children.append(node);
        }
        else
        {
            auto *parentNode = m_nodeMap.value(node->data.parentId, nullptr);
            if (parentNode)
            {
                node->parentNode = parentNode;
                parentNode->children.append(node);
            }
            else
            {
                node->parentNode = &m_root;
                m_root.children.append(node);
            }
        }
    }


    auto sortChildren = [](Node *n) {
        std::sort(n->children.begin(), n->children.end(),
                  [](const Node *a, const Node *b) {
                      return a->data.startDate < b->data.startDate;
                  });
    };

    for (auto *n : m_nodeMap)
        sortChildren(n);

    sortChildren(&m_root);
}

QModelIndex ProjectTreeModel::index(int row, int column,
                                    const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return {};

    const Node *parentNode = parent.isValid()
        ? static_cast<Node *>(parent.internalPointer())
        : &m_root;

    if (row < parentNode->children.size())
        return createIndex(row, column, parentNode->children.at(row));

    return {};
}

QModelIndex ProjectTreeModel::parent(const QModelIndex &child) const
{
    if (!child.isValid())
        return {};

    auto *node = static_cast<Node *>(child.internalPointer());
    auto *parentNode = node->parentNode;

    if (parentNode == &m_root || parentNode == nullptr)
        return {};

    auto *grandParent = parentNode->parentNode ? parentNode->parentNode : &m_root;
    const int row     = grandParent->children.indexOf(parentNode);
    return createIndex(row, 0, parentNode);
}

int ProjectTreeModel::rowCount(const QModelIndex &parent) const
{
    const Node *node = parent.isValid()
        ? static_cast<Node *>(parent.internalPointer())
        : &m_root;

    return node ? node->children.size() : 0;
}

int ProjectTreeModel::columnCount(const QModelIndex &) const { return 1; }

QVariant ProjectTreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return {};

    auto *node = static_cast<Node *>(index.internalPointer());

    switch (role) {
    case IdRole:          return node->data.id;
    case DesignationRole: return node->data.designation;
    case StartDateRole:   return node->data.startDate.toString(Qt::ISODate);
    case EndDateRole:     return node->data.endDate.toString(Qt::ISODate);
    case CommentRole:     return node->data.comment;
    case ParentIdRole:    return node->data.parentId;
    case DepthRole:       return node->data.depth;
    case HasChildrenRole: return !node->children.isEmpty();
    case Qt::DisplayRole: return node->data.designation;
    default:              return {};
    }
}

QHash<int, QByteArray> ProjectTreeModel::roleNames() const
{
    return {
        { IdRole,          "projectId"    },
        { DesignationRole, "designation"  },
        { StartDateRole,   "startDate"    },
        { EndDateRole,     "endDate"      },
        { CommentRole,     "comment"      },
        { ParentIdRole,    "parentId"     },
        { DepthRole,       "depth"        },
        { HasChildrenRole, "hasChildren"  },
    };
}

void ProjectTreeModel::setProjects(const ProjectList &projects)
{
    beginResetModel();
    m_flat = projects;
    buildTree();
    endResetModel();
}

void ProjectTreeModel::updateDates(int id, const QDateTime &start, const QDateTime &end)
{
    auto *node = nodeForId(id);
    if (!node) return;

    node->data.startDate = start;
    node->data.endDate   = end;


    for (auto &p : m_flat)
    {
        if (p.id == id)
        {
            p.startDate = start;
            p.endDate = end;
            break;
        }
    }

    const QModelIndex idx = indexForNode(node);
    emit dataChanged(idx, idx, { StartDateRole, EndDateRole });
}

void ProjectTreeModel::updateParent(int id, int newParentId)
{

    for (auto &p : m_flat)
        if (p.id == id)
        {
            p.parentId = newParentId;
            break;
        }

    beginResetModel();
    buildTree();
    endResetModel();
}

void ProjectTreeModel::addProject(const ProjectData &p)
{
    m_flat.append(p);
    beginResetModel();
    buildTree();
    endResetModel();
}

void ProjectTreeModel::removeProject(int id)
{
    m_flat.erase(std::remove_if(m_flat.begin(), m_flat.end(),
                                [id](const ProjectData &p){ return p.id == id; }),
                 m_flat.end());
    beginResetModel();
    buildTree();
    endResetModel();
}

ProjectTreeModel::Node *ProjectTreeModel::nodeForId(int id) const
{
    return m_nodeMap.value(id, nullptr);
}

ProjectTreeModel::Node *ProjectTreeModel::nodeForIndex(const QModelIndex &idx) const
{
    return idx.isValid() ? static_cast<Node *>(idx.internalPointer()) : nullptr;
}

QModelIndex ProjectTreeModel::indexForNode(Node *node) const
{
    if (!node || node == &m_root) return {};

    auto *parentNode = node->parentNode ? node->parentNode : &m_root;
    const int row    = parentNode->children.indexOf(node);
    return createIndex(row, 0, node);
}

}
