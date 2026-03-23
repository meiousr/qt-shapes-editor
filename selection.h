#ifndef SELECTION_H
#define SELECTION_H

#include "myshape.h"
#include "ObservableMixin.h"
#include "observer.h"
#include <QPainter>
#include <QRect>
#include <vector>
#include <utility>

class Selection : public ObservableMixin, public Observer {
public:
    enum class MousePosState {
        BottomRight,
        None
    };

    enum class ResizePositions {
        BottomRight,
        None
    };

    Selection();

    void onSubjectChanged() override;

    void updateShapesRelativeFrame();
    MousePosState checkMousePos(QPoint pos);
    bool resizeSelections(int diffX, int diffY, const QRect& widget_rect);
    void moveSelections(int diffX, int diffY, const QRect& widgetBounds);

    void draw(QPainter& painter) const;
    QRect getArea() const;
    bool hasObjectInPoint(QPoint point) const;

    void clear();
    void addShape(MyShape* shape);
    void removeShape(MyShape* shape);
    int getCount() const { return m_selectedShapes.size(); }
    MyShape* getObject(int index) const;
    bool hasElement(MyShape* shape) const;

    std::vector<MyShape*> getSelectedShapes() const { return m_selectedShapes; }

private:
    ResizePositions currentResizePos_ = ResizePositions::None;
    std::vector<std::pair<QPointF, QSizeF>> shapesRelativeFrame;
    QRect frameOfSelected_;
    std::vector<MyShape*> m_selectedShapes;
};

#endif // SELECTION_H
