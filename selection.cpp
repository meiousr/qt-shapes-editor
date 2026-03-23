#include "selection.h"
#include <QBrush>

Selection::Selection() {}

void Selection::onSubjectChanged() {
    notifyObservers();
}

void Selection::updateShapesRelativeFrame() {
    shapesRelativeFrame.clear();

    if (m_selectedShapes.empty()) {
        frameOfSelected_ = QRect();
        return;
    }

    // Вычисление общей рамки выделения
    frameOfSelected_ = getArea();

    // Сохранение относительных координат выделенных фигур для пропорционального изменения
    for (MyShape* obj : m_selectedShapes) {
        QPointF objRelativePos(
            static_cast<double>(obj->getPos().x() - frameOfSelected_.topLeft().x()) / frameOfSelected_.width(),
            static_cast<double>(obj->getPos().y() - frameOfSelected_.topLeft().y()) / frameOfSelected_.height()
            );

        QSizeF objRelativeSize(
            static_cast<double>(obj->getSize().width()) / frameOfSelected_.width(),
            static_cast<double>(obj->getSize().height()) / frameOfSelected_.height()
            );

        shapesRelativeFrame.push_back(std::make_pair(objRelativePos, objRelativeSize));
    }
}

Selection::MousePosState Selection::checkMousePos(QPoint pos) {
    QRect r = getArea();
    if (r.isNull()) {
        return MousePosState::None;
    }

    // Проверка попадания курсора на маркер изменения размера (правый нижний угол)
    int handleSize = 10;
    QPoint alpha(-handleSize/2, -handleSize/2);
    QRect handle(r.bottomRight() + alpha, QSize(handleSize, handleSize));

    if (handle.contains(pos)) {
        currentResizePos_ = ResizePositions::BottomRight;
        return MousePosState::BottomRight;
    }

    currentResizePos_ = ResizePositions::None;
    return MousePosState::None;
}

bool Selection::resizeSelections(int diffX, int diffY, const QRect& widget_rect) {
    if (m_selectedShapes.empty()) {
        return false;
    }

    // Особый случай: выделена только одна группа
    if (m_selectedShapes.size() == 1 && m_selectedShapes[0]->getName() == "Group") {
        MyShape* group = m_selectedShapes[0];
        QRect currentBounds = group->getBoundingRect();
        QSize newSize = currentBounds.size() + QSize(diffX, diffY);

        // Минимальный размер группы
        if (newSize.width() < 20) newSize.setWidth(20);
        if (newSize.height() < 20) newSize.setHeight(20);

        QRect newBounds(currentBounds.topLeft(), newSize);

        if (widget_rect.contains(newBounds)) {
            group->resize(newSize, widget_rect);
            updateShapesRelativeFrame();
            notifyObservers();
            return true;
        }
        return false;
    }

    QRect new_bounds = frameOfSelected_;
    if (new_bounds.isNull()) {
        new_bounds = getArea();
    }

    QPoint newPos = new_bounds.topLeft();
    QSize newSize = new_bounds.size();

    // Изменение размера в зависимости от активного маркера
    if (currentResizePos_ == ResizePositions::BottomRight) {
        newSize += QSize(diffX, diffY);
    } else {
        return false;
    }

    // Минимальный размер
    if (newSize.width() < 10) newSize.setWidth(10);
    if (newSize.height() < 10) newSize.setHeight(10);

    new_bounds = QRect(newPos, newSize);

    // Проверка возможности изменения размера всех выделенных фигур
    for (size_t i = 0; i < m_selectedShapes.size(); i++) {
        MyShape* shape = m_selectedShapes[i];
        QPoint check_point(
            new_bounds.topLeft().x() + shapesRelativeFrame[i].first.x() * new_bounds.width(),
            new_bounds.topLeft().y() + shapesRelativeFrame[i].first.y() * new_bounds.height()
            );
        QSize check_size(
            new_bounds.width() * shapesRelativeFrame[i].second.width(),
            new_bounds.height() * shapesRelativeFrame[i].second.height()
            );

        if (!shape->canMoveAndResize(widget_rect, check_point, check_size)) {
            return false;
        }
    }

    // Применение изменения размера ко всем выделенным фигурам с сохранением пропорций
    for (size_t i = 0; i < m_selectedShapes.size(); i++) {
        MyShape* shape = m_selectedShapes[i];

        QPoint new_abs_pos(
            new_bounds.x() + shapesRelativeFrame[i].first.x() * new_bounds.width(),
            new_bounds.y() + shapesRelativeFrame[i].first.y() * new_bounds.height()
            );
        QSize new_size(
            new_bounds.width() * shapesRelativeFrame[i].second.width(),
            new_bounds.height() * shapesRelativeFrame[i].second.height()
            );

        QPoint current_pos = shape->getPos();
        int moveX = new_abs_pos.x() - current_pos.x();
        int moveY = new_abs_pos.y() - current_pos.y();

        shape->move(moveX, moveY, widget_rect);
        shape->resize(new_size, widget_rect);
    }

    frameOfSelected_ = new_bounds;
    notifyObservers();
    return true;
}

void Selection::moveSelections(int diffX, int diffY, const QRect& widgetBounds) {
    // Проверка возможности перемещения всех выделенных фигур
    for (MyShape* obj : m_selectedShapes) {
        if (!obj->canMove(widgetBounds, diffX, diffY)) {
            return;
        }
    }

    // Перемещение всех выделенных фигур
    for (MyShape* obj : m_selectedShapes) {
        if (obj) {
            obj->move(diffX, diffY, widgetBounds);
        }
    }

    updateShapesRelativeFrame();
    notifyObservers();
}

void Selection::draw(QPainter& painter) const {
    if (m_selectedShapes.empty()) {
        return;
    }

    QRect r = getArea();

    // Отрисовка синей пунктирной рамки выделения
    painter.setPen(QPen(QColor(0, 0, 255, 200), 3, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(r);

    // Отрисовка маркера изменения размера (белый квадрат с синей рамкой)
    int handleSize = 10;
    QPoint alpha(-handleSize/2, -handleSize/2);
    QRect handle(r.bottomRight() + alpha, QSize(handleSize, handleSize));

    painter.setBrush(Qt::white);
    painter.setPen(QPen(Qt::blue, 2));
    painter.drawRect(handle);
}

QRect Selection::getArea() const {
    if (m_selectedShapes.empty()) {
        return QRect();
    }

    // Вычисление объединенного прямоугольника всех выделенных фигур
    QRect r = m_selectedShapes[0]->getBounds();
    for (size_t i = 1; i < m_selectedShapes.size(); i++) {
        r = r.united(m_selectedShapes[i]->getBounds());
    }
    return r;
}

bool Selection::hasObjectInPoint(QPoint point) const {
    for (MyShape* obj : m_selectedShapes) {
        if (obj && obj->contains(point)) {
            return true;
        }
    }
    return false;
}

void Selection::clear() {
    m_selectedShapes.clear();
    shapesRelativeFrame.clear();
    frameOfSelected_ = QRect();
    notifyObservers();
}

void Selection::addShape(MyShape* shape) {
    if (shape && !hasElement(shape)) {
        m_selectedShapes.push_back(shape);
        // Паттерн Observer: подписка на изменения фигуры
        shape->addObserver(this);
        notifyObservers();
    }
}

void Selection::removeShape(MyShape* shape) {
    for (auto it = m_selectedShapes.begin(); it != m_selectedShapes.end(); ) {
        if (*it == shape) {
            shape->removeObserver(this);
            it = m_selectedShapes.erase(it);
            notifyObservers();
            return;
        } else {
            ++it;
        }
    }
}

MyShape* Selection::getObject(int index) const {
    if (index >= 0 && index < static_cast<int>(m_selectedShapes.size())) {
        return m_selectedShapes[index];
    }
    return nullptr;
}

bool Selection::hasElement(MyShape* shape) const {
    for (MyShape* obj : m_selectedShapes) {
        if (obj == shape) return true;
    }
    return false;
}
