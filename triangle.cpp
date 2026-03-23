#include "triangle.h"
#include <QPainter>
#include <QTextStream>
#include <QPolygon>

Triangle::Triangle(const QPoint &topLeft, const QSize &size, const QColor &color)
    : MyShape(topLeft, size, color) {}

void Triangle::draw(QPainter &painter) {
    painter.setBrush(m_color);
    painter.setPen(Qt::black);

    QPolygon triangle;
    triangle << QPoint(m_boundingRect.left() + m_boundingRect.width() / 2, m_boundingRect.top());
    triangle << QPoint(m_boundingRect.left(), m_boundingRect.bottom());
    triangle << QPoint(m_boundingRect.right(), m_boundingRect.bottom());

    painter.drawPolygon(triangle);
}

QString Triangle::getName() const {
    return "Triangle";
}

void Triangle::save(QTextStream &stream) {
    stream << "Triangle " << m_boundingRect.x() << " " << m_boundingRect.y() << " "
           << m_boundingRect.width() << " " << m_boundingRect.height() << " "
           << m_color.red() << " " << m_color.green() << " " << m_color.blue() << "\n";
}

void Triangle::load(QTextStream &stream, ShapeFactory* factory) {
    Q_UNUSED(factory);

    int x, y, width, height, r, g, b;
    stream >> x >> y >> width >> height >> r >> g >> b;

    m_boundingRect = QRect(x, y, width, height);
    m_color = QColor(r, g, b);
}
