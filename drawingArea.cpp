#include "DrawingArea.h"
#include "DefaultShapeFactory.h"
#include "arrow.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QKeyEvent>

DrawingArea::DrawingArea(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    // Создание виджета дерева объектов для синхронизированного отображения иерархии
    m_treeWidget = new ShapeTreeWidget(&m_shapeContainer, &m_selection);
}

DrawingArea::~DrawingArea() {}

QRect DrawingArea::getWorkspace() const {
    return rect();
}

MyShape* DrawingArea::getShapeAt(const QPoint &point) {
    std::vector<MyShape*> allShapes = m_shapeContainer.getAllShapes();

    // Поиск фигур с конца списка (сверху вниз по Z-порядку)
    for (int i = allShapes.size() - 1; i >= 0; i--) {
        MyShape* shape = allShapes[i];

        // Игнорирование объектов внутри групп - они не должны выделяться отдельно
        if (shape->getParent() && shape->getParent()->getName() == "Group") {
            continue;
        }

        if (shape->contains(point)) {
            return shape;
        }
    }

    return nullptr;
}

void DrawingArea::createShapeAt(const QPoint& pos) {
    // Создание фигуры заданного типа в позиции клика
    if (m_currentShapeType == "Circle") {
        m_shapeContainer.addShape(new Circle(pos, 25, m_defaultColor));
    } else if (m_currentShapeType == "Rectangle") {
        m_shapeContainer.addShape(new Rectangle(
            QPoint(pos.x() - 30, pos.y() - 20),
            QSize(60, 40),
            m_defaultColor
            ));
    } else if (m_currentShapeType == "Triangle") {
        m_shapeContainer.addShape(new Triangle(
            QPoint(pos.x() - 30, pos.y() - 25),
            QSize(60, 50),
            m_defaultColor
            ));
    }
}

void DrawingArea::updateSelection() {
    // Синхронизация состояния выделения между Selection и фигурами
    std::vector<MyShape*> allShapes = m_shapeContainer.getAllShapes();
    for (MyShape* shape : allShapes) {
        shape->setSelected(m_selection.hasElement(shape));
    }

    m_selection.updateShapesRelativeFrame();

    emit selectionChanged(m_selection.getCount() > 0);
}

void DrawingArea::clearSelection() {
    m_selection.clear();
    updateSelection();
}

void DrawingArea::selectShape(MyShape* shape, bool multiSelect) {
    if (!shape) return;

    // Автоматический выбор родительской группы вместо объекта внутри группы
    MyShape* parent = shape->getParent();
    if (parent && parent->getName() == "Group") {
        shape = parent;
    }

    if (multiSelect) {
        if (this->m_selection.hasElement(shape)) {
            this->m_selection.removeShape(shape);
            shape->setSelected(false);
        } else {
            this->m_selection.addShape(shape);
            shape->setSelected(true);
        }
    } else {
        this->clearSelection();
        this->m_selection.addShape(shape);
        shape->setSelected(true);
    }

    this->updateSelection();
}

void DrawingArea::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Очистка фона
    painter.fillRect(rect(), Qt::white);

    // Отрисовка всех фигур в порядке их добавления (Z-порядок)
    std::vector<MyShape*> allShapes = m_shapeContainer.getAllShapes();
    for (MyShape* shape : allShapes) {
        shape->draw(painter);
    }

    // Отрисовка рамки выделения и маркеров изменения размера
    m_selection.draw(painter);
}

void DrawingArea::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        setFocus();
        QPoint mousePos = event->pos();

        // Проверка клика на маркер изменения размера выделенной области
        Selection::MousePosState resizeState = m_selection.checkMousePos(mousePos);
        if (resizeState != Selection::MousePosState::None && m_selection.getCount() > 0) {
            m_isResizing = true;
            m_resizeStart = mousePos;
            return;
        }

        MyShape* clickedShape = getShapeAt(mousePos);

        if (clickedShape) {
            // Автоматический выбор группы вместо объекта внутри группы
            MyShape* parent = clickedShape->getParent();
            if (parent && parent->getName() == "Group") {
                clickedShape = parent;
            }

            bool multiSelect = (event->modifiers() & Qt::ControlModifier);

            if (!multiSelect && m_selection.hasElement(clickedShape)) {
                clearSelection();
            } else {
                selectShape(clickedShape, multiSelect);
            }
        } else {
            // Клик в пустую область - создание новой фигуры
            if (!(event->modifiers() & Qt::ControlModifier)) {
                clearSelection();
            }

            createShapeAt(mousePos);
        }

        update();
    }
}

void DrawingArea::mouseMoveEvent(QMouseEvent* event) {
    // Обработка изменения размера выделенных фигур
    if (m_isResizing && (event->buttons() & Qt::LeftButton)) {
        QPoint delta = event->pos() - m_resizeStart;

        if (abs(delta.x()) > 0 || abs(delta.y()) > 0) {
            if (m_selection.resizeSelections(delta.x(), delta.y(), rect())) {
                m_resizeStart = event->pos();
                update();
            }
        }
    }
}

void DrawingArea::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && m_isResizing) {
        m_isResizing = false;
    }
}

void DrawingArea::keyPressEvent(QKeyEvent* event) {
    // Обработка горячих клавиш для управления
    switch (event->key()) {
    case Qt::Key_A:
        if (event->modifiers() & Qt::ControlModifier) {
            selectAll();
        }
        break;
    case Qt::Key_Left:
        moveSelected(-10, 0);
        break;
    case Qt::Key_Right:
        moveSelected(10, 0);
        break;
    case Qt::Key_Up:
        moveSelected(0, -10);
        break;
    case Qt::Key_Down:
        moveSelected(0, 10);
        break;
    case Qt::Key_Delete:
        deleteSelected();
        break;
    case Qt::Key_4:
        createArrowFromSelection();
        break;
    case Qt::Key_Escape:
        clearSelection();
        update();
        break;
    default:
        QWidget::keyPressEvent(event);
        break;
    }
}

void DrawingArea::deleteSelected() {
    // Удаление стрелок, связанных с выделенными объектами перед их удалением
    std::vector<MyShape*> selected = m_shapeContainer.getSelectedShapes();

    for (MyShape* shape : selected) {
        // Удаление стрелок, непосредственно связанных с объектом
        m_shapeContainer.removeArrowsForObject(shape);

        // Для групп: удаление стрелок, связанных с детьми группы
        if (shape->getName() == "Group") {
            Group* group = dynamic_cast<Group*>(shape);
            if (group) {
                std::vector<MyShape*> children = group->getChildren();
                for (MyShape* child : children) {
                    m_shapeContainer.removeArrowsForObject(child);
                }
            }
        }
    }

    // Удаление самих объектов
    m_shapeContainer.removeSelected();
    m_selection.clear();
    update();
}

void DrawingArea::clearAll() {
    m_shapeContainer.clear();
    m_selection.clear();
    update();
}

void DrawingArea::groupSelected() {
    std::vector<MyShape*> selected = m_shapeContainer.getSelectedShapes();

    if (selected.size() < 2) {
        return;
    }

    // Создание новой группы (паттерн Composite)
    Group* newGroup = new Group();

    // Перенос фигур из контейнера в группу
    for (MyShape* shape : selected) {
        newGroup->addChild(shape);
        m_shapeContainer.removeElementPtr(shape);
        m_selection.removeShape(shape);
    }

    newGroup->updateGroupBounds();
    m_shapeContainer.addShape(newGroup);
    newGroup->setSelected(true);

    m_selection.clear();
    m_selection.addShape(newGroup);
    m_selection.updateShapesRelativeFrame();

    update();
}

void DrawingArea::ungroupSelected() {
    std::vector<MyShape*> selected = m_shapeContainer.getSelectedShapes();
    std::vector<MyShape*> shapesToAdd;
    std::vector<Arrow*> arrowsToRemove;

    // Поиск стрелок, связанных с группами для разгруппировки
    std::vector<MyShape*> allShapes = m_shapeContainer.getAllShapes();
    for (MyShape* shape : selected) {
        if (shape->getName() == "Group") {
            for (MyShape* s : allShapes) {
                Arrow* arrow = dynamic_cast<Arrow*>(s);
                if (arrow && arrow->isConnected()) {
                    if (arrow->usesObject(shape)) {
                        arrowsToRemove.push_back(arrow);
                    }
                }
            }
        }
    }

    // Удаление найденных стрелок
    for (Arrow* arrow : arrowsToRemove) {
        arrow->disconnect();
        m_shapeContainer.removeElementPtr(arrow);
        delete arrow;
    }

    // Разгруппировка выбранных групп
    for (MyShape* shape : selected) {
        if (shape->getName() == "Group") {
            Group* group = dynamic_cast<Group*>(shape);
            if (!group) continue;

            std::vector<MyShape*> children = group->getChildren();

            // Возвращение детей в основной контейнер
            for (MyShape* child : children) {
                group->removeChild(child);
                shapesToAdd.push_back(child);
                child->setSelected(true);
            }

            m_shapeContainer.removeElementPtr(group);
            m_selection.removeShape(group);
            delete group;
        }
    }

    // Добавление разгруппированных объектов обратно в контейнер
    for (MyShape* shape : shapesToAdd) {
        m_shapeContainer.addShape(shape);
        m_selection.addShape(shape);
    }

    update();
}

void DrawingArea::moveSelected(int dx, int dy) {
    m_selection.moveSelections(dx, dy, rect());
    update();
}

void DrawingArea::selectAll() {
    clearSelection();
    std::vector<MyShape*> allShapes = m_shapeContainer.getAllShapes();
    for (MyShape* shape : allShapes) {
        m_selection.addShape(shape);
        shape->setSelected(true);
    }
    updateSelection();
    update();
}

void DrawingArea::changeColorSelected(const QColor& color) {
    for (int i = 0; i < m_selection.getCount(); i++) {
        m_selection.getObject(i)->setColor(color);
    }
    update();
}

void DrawingArea::createArrowFromSelection() {
    std::vector<MyShape*> selected = m_selection.getSelectedShapes();
    if (selected.size() == 2) {
        MyShape* from = selected[0];
        MyShape* to = selected[1];

        // Проверка на создание циклических зависимостей
        if (m_shapeContainer.wouldCreateCycle(from, to)) {
            QMessageBox::warning(this, "Ошибка", "Создание этой стрелки приведет к циклу!");
            return;
        }

        // Проверка существования такой же стрелки
        if (m_shapeContainer.arrowExists(from, to)) {
            QMessageBox::warning(this, "Ошибка", "Стрелка между этими объектами уже существует!");
            return;
        }

        // Создание стрелки (паттерн Observer)
        Arrow* arrow = new Arrow(from, to);
        arrow->setWorkspace(rect());
        m_shapeContainer.addShape(arrow);
        update();
    } else {
        QMessageBox::warning(this, "Создание стрелки",
                             "Для создания стрелки выделите 2 объекта (Ctrl+клик):\n"
                             "1. Объект 'ОТ' (который будет главным)\n"
                             "2. Объект 'К' (который будет перемещаться следом)\n"
                             "Затем нажмите клавишу '4'");
    }
}

void DrawingArea::saveToFile(const QString &filename) {
    m_shapeContainer.saveToFile(filename);
}

void DrawingArea::loadFromFile(const QString &filename) {
    DefaultShapeFactory factory;
    m_shapeContainer.loadFromFile(filename, &factory);
    m_selection.clear();
    update();
}
