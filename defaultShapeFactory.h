#ifndef DEFAULTSHAPEFACTORY_H
#define DEFAULTSHAPEFACTORY_H

#include "ShapeFactory.h"
#include "circle.h"
#include "rectangle.h"
#include "triangle.h"
#include "group.h"
#include "arrow.h"

class DefaultShapeFactory : public ShapeFactory {
public:
    MyShape* createShape(const QString& type) override {
        if (type == "Circle") {
            return new Circle(QPoint(0, 0), 0);
        } else if (type == "Rectangle") {
            return new Rectangle(QPoint(0, 0), QSize(0, 0));
        } else if (type == "Triangle") {
            return new Triangle(QPoint(0, 0), QSize(0, 0));
        } else if (type == "Group") {
            return new Group();
        } else if (type == "Arrow") {
            return new Arrow(nullptr, nullptr);
        }
        return nullptr;
    }
};

#endif // DEFAULTSHAPEFACTORY_H
