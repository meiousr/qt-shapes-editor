#ifndef GROUP_H
#define GROUP_H

#include "myshape.h"
#include <vector>
#include <utility>

class Group : public MyShape {
public:
    Group();
    ~Group();

    void draw(QPainter &painter) override;
    QString getName() const override;
    void save(QTextStream &stream) override;
    void load(QTextStream &stream, ShapeFactory* factory = nullptr) override;

    void move(int dx, int dy, const QRect& workspace) override;
    void resize(const QSize &newSize, const QRect &workspace) override;
    void setSelected(bool selected) override;
    bool contains(const QPoint &point) const override;

    void addChild(MyShape* shape);
    void removeChild(MyShape* shape);
    std::vector<MyShape*> getChildren() const;
    std::vector<MyShape*> getShapes() const { return m_children; }

    void updateRelativeCoordinates();
    void updateGroupBounds();
    void setColor(const QColor &color) override;

    bool canMove(const QRect& workspace, int dx, int dy) override;
    bool canMoveAndResize(const QRect& workspace, const QPoint& newPos, const QSize& newSize) override;

private:
    std::vector<MyShape*> m_children;
    std::vector<std::pair<QPointF, QSizeF>> m_relativeCoords;

    void applyRelativeCoordinates(const QRect& workspace);
};

#endif // GROUP_H
