#ifndef SHAPECONTAINER_H
#define SHAPECONTAINER_H

#include "myshape.h"
#include "ObservableMixin.h"
#include "observer.h"
#include <vector>
#include <QString>

class ShapeFactory;

class ShapeContainer : public ObservableMixin, public Observer {
private:
    std::vector<MyShape*> m_shapes;

public:
    ShapeContainer();
    ~ShapeContainer();

    void onSubjectChanged() override;

    void addShape(MyShape* shape);
    void removeShape(MyShape* shape);
    void removeSelected();
    void clear();

    MyShape* getShapeAt(const QPoint& point) const;
    std::vector<MyShape*> getSelectedShapes() const;
    std::vector<MyShape*> getAllShapes() const;

    bool isEmpty() const;
    size_t size() const;

    void removeElementPtr(MyShape* shape);

    void saveToFile(const QString& filename);
    void loadFromFile(const QString& filename, ShapeFactory* factory);

    bool wouldCreateCycle(MyShape* from, MyShape* to) const;
    bool arrowExists(MyShape* from, MyShape* to) const;
    void removeArrowsForObject(MyShape* obj);

    bool hasElement(MyShape* shape) const;
};

#endif // SHAPECONTAINER_H
