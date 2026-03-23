#include "circle.h"
#include <QPainter>
#include <QTextStream>

Circle::Circle(const QPoint &center, int radius, const QColor &color)
    : MyShape(QPoint(center.x() - radius, center.y() - radius),
              QSize(radius * 2, radius * 2), color) {}

void Circle::draw(QPainter &painter) {
    painter.setBrush(m_color);
    painter.setPen(Qt::black);
    painter.drawEllipse(m_boundingRect);
}

QString Circle::getName() const {
    return "Circle";
}

void Circle::save(QTextStream &stream) {
    QPoint center = m_boundingRect.center();
    int radius = m_boundingRect.width() / 2;
    stream << "Circle " << center.x() << " " << center.y() << " " << radius << " "
           << m_color.red() << " " << m_color.green() << " " << m_color.blue() << "\n";
}

void Circle::load(QTextStream &stream, ShapeFactory* factory) {
    Q_UNUSED(factory);

    int centerX, centerY, radius, r, g, b;
    stream >> centerX >> centerY >> radius >> r >> g >> b;

    m_boundingRect = QRect(centerX - radius, centerY - radius, radius * 2, radius * 2);
    m_color = QColor(r, g, b);
}
