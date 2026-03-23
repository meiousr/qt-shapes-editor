#ifndef CIRCLE_H
#define CIRCLE_H

#include "myshape.h"

class Circle : public MyShape {
public:
    Circle(const QPoint &center, int radius, const QColor &color = Qt::black);
    void draw(QPainter &painter) override;
    QString getName() const override;
    void save(QTextStream &stream) override;
    void load(QTextStream &stream, ShapeFactory* factory = nullptr) override;
};

#endif // CIRCLE_H
