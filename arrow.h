#ifndef ARROW_H
#define ARROW_H

#include "myshape.h"
#include "observer.h"
#include <QLineF>
#include <cmath>

class Arrow : public MyShape, public Observer {
public:
    Arrow(MyShape* from = nullptr, MyShape* to = nullptr, const QColor& color = Qt::red);
    ~Arrow();

    void draw(QPainter &painter) override;
    QString getName() const override;
    void save(QTextStream &stream) override;
    void load(QTextStream &stream, ShapeFactory* factory = nullptr) override;

    void onSubjectChanged() override;

    void updatePosition();
    void setWorkspace(const QRect& workspace) { m_workspace = workspace; }

    MyShape* getFrom() const { return m_from; }
    MyShape* getTo() const { return m_to; }
    bool isConnected() const { return m_from && m_to; }

    void disconnect();
    bool usesObject(MyShape* obj) const { return m_from == obj || m_to == obj; }

private:
    MyShape* m_from;
    MyShape* m_to;
    QPointF m_startPoint;
    QPointF m_endPoint;
    QPointF m_arrowHead1;
    QPointF m_arrowHead2;
    QRect m_workspace;
    QPoint m_lastFromPos;

    void calculatePoints();
    QPointF findBorderPoint(MyShape* shape, const QPointF& target) const;
};

#endif // ARROW_H
