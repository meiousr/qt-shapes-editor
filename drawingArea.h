#ifndef DRAWINGAREA_H
#define DRAWINGAREA_H

#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include "ShapeContainer.h"
#include "Selection.h"
#include "shapetreewidget.h"

class DrawingArea : public QWidget {
    Q_OBJECT

public:
    explicit DrawingArea(QWidget *parent = nullptr);
    ~DrawingArea();

    void setCurrentShapeType(const QString& type) { m_currentShapeType = type; }

    void deleteSelected();
    void clearAll();
    void groupSelected();
    void ungroupSelected();
    void moveSelected(int dx, int dy);
    void resizeSelected(int dx, int dy);
    void selectAll();
    void changeColorSelected(const QColor& color);

    void createArrowFromSelection();

    void saveToFile(const QString &filename);
    void loadFromFile(const QString &filename);

    ShapeContainer* getContainer() { return &m_shapeContainer; }
    Selection* getSelection() { return &m_selection; }
    ShapeTreeWidget* getTreeWidget() { return m_treeWidget; }

signals:
    void selectionChanged(bool hasSelection);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QRect getWorkspace() const;
    MyShape* getShapeAt(const QPoint &point);
    void createShapeAt(const QPoint& pos);
    void updateSelection();
    void clearSelection();
    void selectShape(MyShape* shape, bool multiSelect = false);

    ShapeContainer m_shapeContainer;
    Selection m_selection;
    ShapeTreeWidget* m_treeWidget;

    QString m_currentShapeType = "Circle";
    QColor m_defaultColor = Qt::black;
    MyShape* m_arrowStart = nullptr;

    bool m_isResizing = false;
    QPoint m_resizeStart;

    bool m_isCreatingShape = false;
    QPoint m_creationStartPoint;
    MyShape* m_tempShape = nullptr;
};

#endif // DRAWINGAREA_H
