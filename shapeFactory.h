#ifndef SHAPEFACTORY_H
#define SHAPEFACTORY_H

#include <QString>

class MyShape;

class ShapeFactory {
public:
    virtual MyShape* createShape(const QString& type) = 0;
    virtual ~ShapeFactory() = default;
};

#endif // SHAPEFACTORY_H
