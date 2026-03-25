#pragma once

#include "ProjectData.h"
#include <QAbstractItemModel>
#include <QHash>

namespace ProjectDB {

class ProjectTreeModel : public QAbstractItemModel {
    Q_OBJECT

public:
    enum Roles {
        IdRole          = Qt::UserRole + 1,
        DesignationRole,
        StartDateRole,
        EndDateRole,
        CommentRole,
        ParentIdRole,
        DepthRole,
        HasChildrenRole,
    };

    explicit ProjectTreeModel(QObject *parent = nullptr);

    QModelIndex index(int row, int column, const QModelIndex &parent = {}) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

public slots:
    void setProjects(const ProjectDB::ProjectList &projects);
    void updateDates(int id, const QDateTime &start, const QDateTime &end);
    void updateParent(int id, int newParentId);
    void addProject(const ProjectDB::ProjectData &p);
    void removeProject(int id);

private:
    struct Node {
        ProjectData data;
        Node       *parentNode = nullptr;
        QList<Node *> children;
    };

    void       clearNodes();
    Node      *nodeForId(int id) const;
    Node      *nodeForIndex(const QModelIndex &idx) const;
    QModelIndex indexForNode(Node *node) const;
    void       buildTree();

    Node             m_root;
    QList<ProjectData> m_flat;
    QHash<int, Node *> m_nodeMap;
};

} // namespace ProjectDB
