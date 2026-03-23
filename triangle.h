#ifndef TRIANGLE_H
#define TRIANGLE_H

#include "myshape.h"

class Triangle : public MyShape {
public:
    Triangle(const QPoint &topLeft, const QSize &size, const QColor &color = Qt::black);
    void draw(QPainter &painter) override;
    QString getName() const override;
    void save(QTextStream &stream) override;
    void load(QTextStream &stream, ShapeFactory* factory = nullptr) override;
};

#endif // TRIANGLE_H
