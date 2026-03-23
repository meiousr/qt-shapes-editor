#include "shapetreewidget.h"
#include "ShapeContainer.h"
#include "Selection.h"
#include "group.h"
#include <QHeaderView>
#include <QApplication>

ShapeTreeWidget::ShapeTreeWidget(ShapeContainer* container, Selection* selection, QWidget* parent)
    : QTreeWidget(parent)
    , m_container(container)
    , m_selection(selection)
    , m_blockTreeSignals(false)
    , m_blockSelectionUpdates(false)
{
    setHeaderLabel("Objects Tree");
    setSelectionMode(QAbstractItemView::ExtendedSelection);

    // Паттерн Observer: подписка на контейнер и выделение
    m_container->addObserver(this);
    m_selection->addObserver(this);

    // Обработчики событий выделения в дереве
    connect(this, &QTreeWidget::itemSelectionChanged,
            this, &ShapeTreeWidget::onTreeSelectionChanged);
    connect(this, &QTreeWidget::itemClicked,
            this, &ShapeTreeWidget::onItemClicked);

    rebuildTree();
}

ShapeTreeWidget::~ShapeTreeWidget() {
    // Отписка от наблюдаемых объектов
    m_container->removeObserver(this);
    m_selection->removeObserver(this);
}

void ShapeTreeWidget::onSubjectChanged() {
    // Игнорируем уведомления во время обновления выделения
    if (m_blockSelectionUpdates) return;
    rebuildTree();
}

void ShapeTreeWidget::rebuildTree() {
    m_blockTreeSignals = true;
    clear();

    // Рекурсивное построение дерева объектов из контейнера
    std::vector<MyShape*> allShapes = m_container->getAllShapes();
    for (MyShape* shape : allShapes) {
        processNode(nullptr, shape);
    }

    // Восстановление выделения после перестроения дерева
    clearSelection();
    std::vector<MyShape*> selectedShapes = m_selection->getSelectedShapes();
    for (MyShape* shape : selectedShapes) {
        QTreeWidgetItem* item = findItemForShape(shape);
        if (item) {
            item->setSelected(true);
            scrollToItem(item);
        }
    }

    m_blockTreeSignals = false;
}

void ShapeTreeWidget::processNode(QTreeWidgetItem* parent, MyShape* shape) {
    if (!shape) return;

    // Создание узла дерева для фигуры
    QTreeWidgetItem* item = new QTreeWidgetItem();
    item->setText(0, shape->getName());

    // Сохранение указателя на фигуру в UserData для быстрого поиска
    item->setData(0, Qt::UserRole, QVariant::fromValue(static_cast<void*>(shape)));
    item->setSelected(shape->isSelected());

    // Добавление узла в дерево
    if (parent) {
        parent->addChild(item);
    } else {
        addTopLevelItem(item);
    }

    // Рекурсивная обработка детей группы (паттерн Composite)
    if (shape->getName() == "Group") {
        Group* group = dynamic_cast<Group*>(shape);
        if (group) {
            std::vector<MyShape*> children = group->getChildren();
            for (MyShape* child : children) {
                processNode(item, child);
            }
        }
    }
}

MyShape* ShapeTreeWidget::findGroupForItem(QTreeWidgetItem* item) {
    if (!item) return nullptr;

    // Поиск ближайшей родительской группы для элемента
    QTreeWidgetItem* currentItem = item;
    while (currentItem) {
        MyShape* shape = getShapeForItem(currentItem);
        if (shape && shape->getName() == "Group") {
            return shape;
        }

        // Подъем по иерархии дерева
        QTreeWidgetItem* parent = currentItem->parent();
        if (!parent) {
            shape = getShapeForItem(currentItem);
            return shape;
        }

        MyShape* parentShape = getShapeForItem(parent);
        if (parentShape && parentShape->getName() == "Group") {
            return parentShape;
        }

        currentItem = parent;
    }

    return getShapeForItem(item);
}

void ShapeTreeWidget::onTreeSelectionChanged() {
    if (m_blockTreeSignals) return;

    m_blockSelectionUpdates = true;

    // Фильтрация выбранных элементов: запрет выделения детей групп
    QList<QTreeWidgetItem*> selectedItems = this->selectedItems();
    QList<QTreeWidgetItem*> validItems;

    for (QTreeWidgetItem* item : selectedItems) {
        // Элементы с родителем - это дети в иерархии (например, объекты внутри групп)
        // Их выделение запрещено для поддержания целостности групп
        if (item->parent() != nullptr) {
            continue;
        }
        validItems.append(item);
    }

    // Если выбраны только недопустимые элементы - сброс выделения
    if (validItems.isEmpty() && !selectedItems.isEmpty()) {
        this->clearSelection();
        m_blockSelectionUpdates = false;
        emit focusRequested();
        return;
    }

    // Синхронизация выделения с рабочей областью
    m_selection->clear();
    for (QTreeWidgetItem* item : validItems) {
        MyShape* shape = findGroupForItem(item);
        if (shape && hasElement(shape)) {
            m_selection->addShape(shape);
            shape->setSelected(true);
        }
    }

    m_blockSelectionUpdates = false;
    m_selection->notifyObservers();

    emit focusRequested();
}

void ShapeTreeWidget::onItemClicked(QTreeWidgetItem* item, int column) {
    Q_UNUSED(column);

    if (m_blockTreeSignals) return;

    // Запрет выбора элементов внутри групп через дерево
    if (item->parent() != nullptr) {
        // Ребенок группы - выделение запрещено для целостности композитной структуры
        emit focusRequested();
        return;
    }

    MyShape* shape = getShapeForItem(item);
    if (!shape) return;

    m_blockSelectionUpdates = true;

    bool wasSelected = shape->isSelected();

    // Поддержка множественного выделения с Ctrl
    if (QApplication::keyboardModifiers() & Qt::ControlModifier) {
        if (wasSelected) {
            m_selection->removeShape(shape);
            shape->setSelected(false);
        } else {
            m_selection->addShape(shape);
            shape->setSelected(true);
        }
    } else {
        // Одиночное выделение - полная очистка предыдущего состояния
        std::vector<MyShape*> previouslySelected = m_selection->getSelectedShapes();
        for (MyShape* s : previouslySelected) {
            s->setSelected(false);
        }
        m_selection->clear();

        m_selection->addShape(shape);
        shape->setSelected(true);
    }

    m_blockSelectionUpdates = false;
    rebuildTree();

    emit focusRequested();
}

QTreeWidgetItem* ShapeTreeWidget::findItemForShape(MyShape* shape) {
    return findItemForShapeRecursive(nullptr, shape);
}

QTreeWidgetItem* ShapeTreeWidget::findItemForShapeRecursive(QTreeWidgetItem* item, MyShape* shape) {
    if (!item) {
        // Поиск среди корневых элементов дерева
        for (int i = 0; i < topLevelItemCount(); i++) {
            QTreeWidgetItem* found = findItemForShapeRecursive(topLevelItem(i), shape);
            if (found) return found;
        }
        return nullptr;
    }

    // Проверка текущего узла
    MyShape* itemShape = getShapeForItem(item);
    if (itemShape == shape) {
        return item;
    }

    // Рекурсивный поиск в дочерних узлах
    for (int i = 0; i < item->childCount(); i++) {
        QTreeWidgetItem* found = findItemForShapeRecursive(item->child(i), shape);
        if (found) return found;
    }

    return nullptr;
}

bool ShapeTreeWidget::hasElement(MyShape* shape) {
    std::vector<MyShape*> allShapes = m_container->getAllShapes();
    return std::find(allShapes.begin(), allShapes.end(), shape) != allShapes.end();
}

MyShape* ShapeTreeWidget::getShapeForItem(QTreeWidgetItem* item) {
    if (!item) return nullptr;
    QVariant data = item->data(0, Qt::UserRole);
    return static_cast<MyShape*>(data.value<void*>());
}
