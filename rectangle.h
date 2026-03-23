#ifndef RECTANGLE_H
#define RECTANGLE_H

#include "myshape.h"

class Rectangle : public MyShape {
public:
    Rectangle(const QPoint &topLeft, const QSize &size, const QColor &color = Qt::black);
    void draw(QPainter &painter) override;
    QString getName() const override;
    void save(QTextStream &stream) override;
    void load(QTextStream &stream, ShapeFactory* factory = nullptr) override;
};

#endif // RECTANGLE_H
