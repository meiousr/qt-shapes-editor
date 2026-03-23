#include "rectangle.h"
#include <QPainter>
#include <QTextStream>

Rectangle::Rectangle(const QPoint &topLeft, const QSize &size, const QColor &color)
    : MyShape(topLeft, size, color) {}

void Rectangle::draw(QPainter &painter) {
    painter.setBrush(m_color);
    painter.setPen(Qt::black);
    painter.drawRect(m_boundingRect);
}

QString Rectangle::getName() const {
    return "Rectangle";
}

void Rectangle::save(QTextStream &stream) {
    stream << "Rectangle " << m_boundingRect.x() << " " << m_boundingRect.y() << " "
           << m_boundingRect.width() << " " << m_boundingRect.height() << " "
           << m_color.red() << " " << m_color.green() << " " << m_color.blue() << "\n";
}

void Rectangle::load(QTextStream &stream, ShapeFactory* factory) {
    Q_UNUSED(factory);

    int x, y, width, height, r, g, b;
    stream >> x >> y >> width >> height >> r >> g >> b;

    m_boundingRect = QRect(x, y, width, height);
    m_color = QColor(r, g, b);
}
