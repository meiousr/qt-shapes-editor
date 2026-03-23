#ifndef MYSHAPE_H
#define MYSHAPE_H

#include <QPainter>
#include <QPoint>
#include <QRect>
#include <QColor>
#include <QTextStream>
#include "ObservableMixin.h"

class ShapeFactory;

class MyShape : public ObservableMixin {
protected:
    QRect m_boundingRect;
    QColor m_color;
    bool m_selected;
    MyShape* m_parent;

public:
    MyShape(const QPoint &position, const QSize &size, const QColor &color = Qt::black);
    virtual ~MyShape() = default;

    virtual void draw(QPainter &painter) = 0;
    virtual QString getName() const = 0;
    virtual void save(QTextStream &stream) = 0;
    virtual void load(QTextStream &stream, ShapeFactory* factory = nullptr);

    virtual void move(int dx, int dy, const QRect& workspace);
    virtual void resize(const QSize &newSize, const QRect &workspace);

    virtual void setSelected(bool selected);
    virtual bool contains(const QPoint &point) const;

    virtual void setColor(const QColor &color);

    bool isSelected() const;
    QColor getColor() const;
    QRect getBoundingRect() const;

    virtual bool canMove(const QRect& workspace, int dx, int dy);
    virtual bool canMoveAndResize(const QRect& workspace, const QPoint& newPos, const QSize& newSize);

    QSize getSize() const { return m_boundingRect.size(); }
    QPoint getPos() const { return m_boundingRect.topLeft(); }
    QRect getBounds() const { return m_boundingRect; }
    QPoint getCenter() const { return m_boundingRect.center(); }

    MyShape* getParent() const { return m_parent; }
    void setParent(MyShape* parent) { m_parent = parent; }
};

#endif // MYSHAPE_H
