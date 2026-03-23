#include "myshape.h"
#include "ShapeFactory.h"

MyShape::MyShape(const QPoint &position, const QSize &size, const QColor &color)
    : m_boundingRect(position, size), m_color(color), m_selected(false), m_parent(nullptr) {}

bool MyShape::canMove(const QRect& workspace, int dx, int dy) {
    QPoint newPos = m_boundingRect.topLeft() + QPoint(dx, dy);
    QRect newBounds(newPos, m_boundingRect.size());

    return (newBounds.left() >= workspace.left() &&
            newBounds.top() >= workspace.top() &&
            newBounds.right() <= workspace.right() &&
            newBounds.bottom() <= workspace.bottom());
}

bool MyShape::canMoveAndResize(const QRect& workspace, const QPoint& newPos, const QSize& newSize) {
    QRect newBounds(newPos, newSize);
    return (newBounds.left() >= workspace.left() &&
            newBounds.top() >= workspace.top() &&
            newBounds.right() <= workspace.right() &&
            newBounds.bottom() <= workspace.bottom());
}

void MyShape::move(int dx, int dy, const QRect &workspace) {
    if (canMove(workspace, dx, dy)) {
        m_boundingRect.translate(dx, dy);
        notifyObservers();
    }
}

void MyShape::resize(const QSize &newSize, const QRect &workspace) {
    QRect newBounds(m_boundingRect.topLeft(), newSize);
    if (workspace.contains(newBounds) && newSize.width() > 0 && newSize.height() > 0) {
        m_boundingRect.setSize(newSize);
        notifyObservers();
    }
}

void MyShape::setSelected(bool selected) {
    m_selected = selected;
    notifyObservers();
}

bool MyShape::contains(const QPoint &point) const {
    return m_boundingRect.contains(point);
}

void MyShape::load(QTextStream &stream, ShapeFactory* factory) {
    Q_UNUSED(factory);
}

void MyShape::setColor(const QColor &color) {
    m_color = color;
    notifyObservers();
}

bool MyShape::isSelected() const {
    return m_selected;
}

QColor MyShape::getColor() const {
    return m_color;
}

QRect MyShape::getBoundingRect() const {
    return m_boundingRect;
}
