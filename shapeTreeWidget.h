#ifndef SHAPETREEWIDGET_H
#define SHAPETREEWIDGET_H

#include <QTreeWidget>
#include "observer.h"
#include "myshape.h"

class ShapeContainer;
class Selection;

class ShapeTreeWidget : public QTreeWidget, public Observer {
    Q_OBJECT

public:
    ShapeTreeWidget(ShapeContainer* container, Selection* selection, QWidget* parent = nullptr);
    ~ShapeTreeWidget();

    void onSubjectChanged() override;
    bool hasElement(MyShape* shape);

signals:
    void focusRequested();

private slots:
    void onTreeSelectionChanged();
    void onItemClicked(QTreeWidgetItem* item, int column);

private:
    void rebuildTree();
    void processNode(QTreeWidgetItem* parent, MyShape* shape);
    QTreeWidgetItem* findItemForShape(MyShape* shape);
    QTreeWidgetItem* findItemForShapeRecursive(QTreeWidgetItem* item, MyShape* shape);
    MyShape* getShapeForItem(QTreeWidgetItem* item);
    MyShape* findGroupForItem(QTreeWidgetItem* item);

    ShapeContainer* m_container;
    Selection* m_selection;
    bool m_blockTreeSignals;
    bool m_blockSelectionUpdates;
};

#endif // SHAPETREEWIDGET_H
