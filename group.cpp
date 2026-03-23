#include "group.h"
#include <QPainter>
#include <QTextStream>
#include "ShapeFactory.h"

Group::Group() : MyShape(QPoint(0, 0), QSize(0, 0), Qt::gray) {}

Group::~Group() {
    // Сброс родительских связей у детей при разрушении группы
    for (MyShape* child : m_children) {
        child->setParent(nullptr);
    }
}

void Group::addChild(MyShape* shape) {
    if (shape && shape != this) {
        // Установка родительской связи (паттерн Composite)
        shape->setParent(this);
        m_children.push_back(shape);
        updateGroupBounds();
    }
}

void Group::removeChild(MyShape* shape) {
    for (auto it = m_children.begin(); it != m_children.end(); ) {
        if (*it == shape) {
            shape->setParent(nullptr);
            it = m_children.erase(it);
            updateGroupBounds();
            break;
        } else {
            ++it;
        }
    }
}

std::vector<MyShape*> Group::getChildren() const {
    return m_children;
}

void Group::updateGroupBounds() {
    if (m_children.empty()) {
        m_boundingRect = QRect(0, 0, 0, 0);
        m_relativeCoords.clear();
        return;
    }

    // Вычисление объединенного ограничивающего прямоугольника всех детей
    QRect bounds = m_children[0]->getBoundingRect();
    for (size_t i = 1; i < m_children.size(); i++) {
        bounds = bounds.united(m_children[i]->getBoundingRect());
    }

    // Добавление отступа для рамки группы
    bounds.adjust(-2, -2, 2, 2);
    m_boundingRect = bounds;
    updateRelativeCoordinates();
}

void Group::updateRelativeCoordinates() {
    m_relativeCoords.clear();

    if (m_children.empty() || m_boundingRect.width() == 0 || m_boundingRect.height() == 0) {
        return;
    }

    // Сохранение относительных координат и размеров детей для пропорционального изменения
    for (MyShape* child : m_children) {
        QRect childBounds = child->getBoundingRect();

        QPointF relPos(
            static_cast<double>(childBounds.x() - m_boundingRect.x()) / m_boundingRect.width(),
            static_cast<double>(childBounds.y() - m_boundingRect.y()) / m_boundingRect.height()
            );

        QSizeF relSize(
            static_cast<double>(childBounds.width()) / m_boundingRect.width(),
            static_cast<double>(childBounds.height()) / m_boundingRect.height()
            );

        m_relativeCoords.push_back(std::make_pair(relPos, relSize));
    }
}

void Group::applyRelativeCoordinates(const QRect& workspace) {
    if (m_children.empty() || m_relativeCoords.empty()) {
        return;
    }

    // Применение относительных координат для сохранения пропорций при изменении размера группы
    for (size_t i = 0; i < m_children.size(); i++) {
        MyShape* child = m_children[i];
        const auto& relCoord = m_relativeCoords[i];

        QPoint newPos(
            m_boundingRect.x() + relCoord.first.x() * m_boundingRect.width(),
            m_boundingRect.y() + relCoord.first.y() * m_boundingRect.height()
            );

        QSize newSize(
            relCoord.second.width() * m_boundingRect.width(),
            relCoord.second.height() * m_boundingRect.height()
            );

        QPoint currentPos = child->getPos();
        int moveX = newPos.x() - currentPos.x();
        int moveY = newPos.y() - currentPos.y();

        child->move(moveX, moveY, workspace);
        child->resize(newSize, workspace);
    }
}

void Group::draw(QPainter &painter) {
    // Отрисовка всех детей группы
    for (MyShape* child : m_children) {
        child->draw(painter);
    }

    // Отрисовка рамки группы
    painter.setPen(QPen(Qt::green, 1, Qt::SolidLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(m_boundingRect);

    // Дополнительная пунктирная рамка для выделенной группы
    if (m_selected) {
        painter.setPen(QPen(Qt::blue, 2, Qt::DashLine));
        painter.drawRect(m_boundingRect.adjusted(-1, -1, 1, 1));
    }
}

void Group::setColor(const QColor &color) {
    MyShape::setColor(color);
    // Изменение цвета группы применяется ко всем детям
    for (MyShape* child : m_children) {
        child->setColor(color);
    }
}

QString Group::getName() const {
    return "Group";
}

void Group::move(int dx, int dy, const QRect& workspace) {
    if (!canMove(workspace, dx, dy)) {
        return;
    }

    // Перемещение всех детей группы
    for (MyShape* child : m_children) {
        child->move(dx, dy, workspace);
    }

    m_boundingRect.translate(dx, dy);
    notifyObservers();
}

bool Group::canMove(const QRect& workspace, int dx, int dy) {
    // Проверка возможности перемещения всех детей группы
    for (MyShape* child : m_children) {
        if (!child->canMove(workspace, dx, dy)) {
            return false;
        }
    }
    return true;
}

bool Group::canMoveAndResize(const QRect& workspace, const QPoint& newPos, const QSize& newSize) {
    // Проверка возможности изменения размера всех детей с сохранением пропорций
    for (size_t i = 0; i < m_children.size(); i++) {
        MyShape* child = m_children[i];
        const auto& relCoord = m_relativeCoords[i];

        QPoint newChildPos(
            newPos.x() + relCoord.first.x() * newSize.width(),
            newPos.y() + relCoord.first.y() * newSize.height()
            );

        QSize newChildSize(
            relCoord.second.width() * newSize.width(),
            relCoord.second.height() * newSize.height()
            );

        if (!child->canMoveAndResize(workspace, newChildPos, newChildSize)) {
            return false;
        }
    }
    return true;
}

void Group::resize(const QSize &newSize, const QRect &workspace) {
    QRect newBounds(m_boundingRect.topLeft(), newSize);
    if (!workspace.contains(newBounds)) {
        return;
    }

    m_boundingRect.setSize(newSize);
    applyRelativeCoordinates(workspace);
    notifyObservers();
}

void Group::setSelected(bool selected) {
    MyShape::setSelected(selected);
    // Выделение группы применяется ко всем детям
    for (MyShape* child : m_children) {
        child->setSelected(selected);
    }
    notifyObservers();
}

bool Group::contains(const QPoint &point) const {
    // Проверка попадания точки в рамку группы или в любой из детей
    QRect bounds = m_boundingRect.adjusted(-2, -2, 2, 2);
    if (bounds.contains(point)) {
        return true;
    }

    for (MyShape* child : m_children) {
        if (child->contains(point)) {
            return true;
        }
    }

    return false;
}

void Group::save(QTextStream &stream) {
    // Сохранение информации о группе и рекурсивное сохранение детей
    stream << "Group " << m_children.size() << "\n";
    stream << m_boundingRect.x() << " " << m_boundingRect.y() << " "
           << m_boundingRect.width() << " " << m_boundingRect.height() << " "
           << m_color.red() << " " << m_color.green() << " " << m_color.blue() << "\n";

    for (MyShape* child : m_children) {
        child->save(stream);
    }
}

void Group::load(QTextStream &stream, ShapeFactory* factory) {
    int childCount;
    stream >> childCount;

    int x, y, width, height, r, g, b;
    stream >> x >> y >> width >> height >> r >> g >> b;

    m_boundingRect = QRect(x, y, width, height);
    m_color = QColor(r, g, b);

    if (!factory) return;

    // Загрузка детей группы с использованием фабрики (паттерн Factory Method)
    for (int i = 0; i < childCount; i++) {
        QString childType;
        stream >> childType;

        MyShape* child = factory->createShape(childType);
        child->load(stream, factory);
        child->setParent(this);
        m_children.push_back(child);
    }

    updateGroupBounds();
}
