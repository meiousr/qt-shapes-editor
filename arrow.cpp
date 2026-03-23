#include "arrow.h"
#include <QPainter>
#include <QTextStream>

// Конструктор стрелки - связывает два объекта и подписывается на их изменения
Arrow::Arrow(MyShape* from, MyShape* to, const QColor& color)
    : MyShape(QPoint(0, 0), QSize(0, 0), color)
    , m_from(from), m_to(to)
    , m_workspace(0, 0, 1000, 500)
{
    if (m_from && m_to) {
        m_lastFromPos = m_from->getCenter();

        // Паттерн Observer: подписка на изменения обоих объектов
        m_from->addObserver(this);
        m_to->addObserver(this);

        updatePosition();
    }
}

Arrow::~Arrow() {
    disconnect();
}

// Обработка изменений наблюдаемых объектов
void Arrow::onSubjectChanged() {
    if (!m_from || !m_to) {
        disconnect();
        return;
    }

    updatePosition();

    // Вычисление смещения объекта-источника
    QPoint currentFromPos = m_from->getCenter();
    QPoint delta = currentFromPos - m_lastFromPos;
    m_lastFromPos = currentFromPos;

    if ((delta.x() != 0 || delta.y() != 0)) {
        // Проверка на нахождение объектов в одной группе
        MyShape* fromParent = m_from->getParent();
        MyShape* toParent = m_to->getParent();

        MyShape* commonParent = nullptr;
        if (fromParent && toParent && fromParent == toParent) {
            commonParent = fromParent;
        }

        // Если объекты в одной группе - перемещение не требуется (группа движется целиком)
        if (commonParent) {
            return;
        }

        // Определение целевого объекта для перемещения (объект или его группа)
        MyShape* targetToMove = m_to;
        if (toParent) {
            targetToMove = toParent;
        }

        // Паттерн Observer: перемещение целевого объекта вслед за источником
        if (targetToMove->canMove(m_workspace, delta.x(), delta.y())) {
            targetToMove->move(delta.x(), delta.y(), m_workspace);
        }
    }
}

void Arrow::disconnect() {
    // Отписка от наблюдаемых объектов при разрыве связей
    if (m_from) {
        m_from->removeObserver(this);
        m_from = nullptr;
    }
    if (m_to) {
        m_to->removeObserver(this);
        m_to = nullptr;
    }
}

void Arrow::draw(QPainter &painter) {
    if (!m_from || !m_to) return;

    // Настройка стиля рисования в зависимости от выделения
    int penWidth = m_selected ? 3 : 2;
    QColor lineColor = m_selected ? Qt::blue : m_color;

    painter.setPen(QPen(lineColor, penWidth));
    painter.setBrush(Qt::NoBrush);

    // Рисование линии стрелки
    QLineF line(m_startPoint, m_endPoint);
    painter.drawLine(line);

    // Рисование наконечника стрелки
    painter.setBrush(lineColor);
    QPolygonF arrowHead;
    arrowHead << m_endPoint << m_arrowHead1 << m_arrowHead2;
    painter.drawPolygon(arrowHead);
}

QString Arrow::getName() const {
    return "Arrow";
}

void Arrow::updatePosition() {
    // Проверка целостности связей перед обновлением
    if (!m_from || !m_to) {
        disconnect();
        return;
    }

    calculatePoints();

    if (!m_from || !m_to) {
        m_boundingRect = QRect(0, 0, 0, 0);
        return;
    }

    // Вычисление ограничивающего прямоугольника стрелки
    int minX = std::min(m_startPoint.x(), m_endPoint.x());
    int minY = std::min(m_startPoint.y(), m_endPoint.y());
    int maxX = std::max(m_startPoint.x(), m_endPoint.x());
    int maxY = std::max(m_startPoint.y(), m_endPoint.y());

    m_boundingRect = QRect(QPoint(minX, minY), QSize(maxX - minX, maxY - minY));

    notifyObservers();
}

void Arrow::calculatePoints() {
    if (!m_from || !m_to) return;

    // Получение центров связанных объектов
    QPointF fromCenter = m_from->getCenter();
    QPointF toCenter = m_to->getCenter();

    // Нахождение точек на границах объектов для красивого рисования стрелки
    m_startPoint = findBorderPoint(m_from, toCenter);
    m_endPoint = findBorderPoint(m_to, fromCenter);

    // Защита от нулевой длины стрелки
    QLineF line(m_startPoint, m_endPoint);
    if (line.length() < 1.0) {
        m_endPoint = m_startPoint + QPointF(1, 0);
        line = QLineF(m_startPoint, m_endPoint);
    }

    // Вычисление точек для наконечника стрелки
    double arrowLength = 12.0;
    double angle = std::atan2(line.dy(), line.dx());

    m_arrowHead1 = QPointF(
        m_endPoint.x() - arrowLength * std::cos(angle - M_PI / 6),
        m_endPoint.y() - arrowLength * std::sin(angle - M_PI / 6)
        );

    m_arrowHead2 = QPointF(
        m_endPoint.x() - arrowLength * std::cos(angle + M_PI / 6),
        m_endPoint.y() - arrowLength * std::sin(angle + M_PI / 6)
        );
}

QPointF Arrow::findBorderPoint(MyShape* shape, const QPointF& target) const {
    if (!shape) return QPointF();

    QRect bounds = shape->getBounds();
    QPointF center = shape->getCenter();

    // Если цель внутри фигуры - возвращаем центр
    if (bounds.contains(target.toPoint())) {
        return center;
    }

    // Алгоритм поиска пересечения луча с прямоугольником
    QPointF direction = target - center;
    double length = std::sqrt(direction.x() * direction.x() + direction.y() * direction.y());
    if (length < 1.0) return center;

    QPointF normalized(direction.x() / length, direction.y() / length);

    double tEnter = -std::numeric_limits<double>::max();
    double tExit = std::numeric_limits<double>::max();

    // Проверка пересечений по оси X
    if (normalized.x() != 0.0) {
        double t1 = (bounds.left() - center.x()) / normalized.x();
        double t2 = (bounds.right() - center.x()) / normalized.x();
        tEnter = std::max(tEnter, std::min(t1, t2));
        tExit = std::min(tExit, std::max(t1, t2));
    }

    // Проверка пересечений по оси Y
    if (normalized.y() != 0.0) {
        double t1 = (bounds.top() - center.y()) / normalized.y();
        double t2 = (bounds.bottom() - center.y()) / normalized.y();
        tEnter = std::max(tEnter, std::min(t1, t2));
        tExit = std::min(tExit, std::max(t1, t2));
    }

    double t = tEnter > 0 ? tEnter : tExit;
    return QPointF(center.x() + normalized.x() * t, center.y() + normalized.y() * t);
}

void Arrow::save(QTextStream &stream) {
    stream << "Arrow ";
    stream << m_color.red() << " " << m_color.green() << " " << m_color.blue() << " ";
    stream << -1 << " " << -1 << "\n";
}

void Arrow::load(QTextStream &stream, ShapeFactory* factory) {
    Q_UNUSED(factory);
    int r, g, b, fromIdx, toIdx;
    stream >> r >> g >> b >> fromIdx >> toIdx;
    m_color = QColor(r, g, b);
}
