#include "ShapeContainer.h"
#include "ShapeFactory.h"
#include "arrow.h"
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <algorithm>

ShapeContainer::ShapeContainer() {}

ShapeContainer::~ShapeContainer() {
    clear();
}

void ShapeContainer::onSubjectChanged() {
    notifyObservers();
}

void ShapeContainer::addShape(MyShape* shape) {
    if (shape) {
        m_shapes.push_back(shape);
        // Паттерн Observer: подписка на изменения фигуры
        shape->addObserver(this);
        notifyObservers();
    }
}

void ShapeContainer::removeShape(MyShape* shape) {
    for (auto it = m_shapes.begin(); it != m_shapes.end(); ) {
        if (*it == shape) {
            // Удаление стрелок, связанных с объектом (кроме самой стрелки)
            if (shape->getName() != "Arrow") {
                removeArrowsForObject(shape);
            }

            shape->removeObserver(this);
            delete *it;
            it = m_shapes.erase(it);
            notifyObservers();
            return;
        } else {
            ++it;
        }
    }
}

void ShapeContainer::removeSelected() {
    std::vector<MyShape*> toRemove;

    // Сбор объектов для удаления в отдельный список
    for (MyShape* shape : m_shapes) {
        if (shape->isSelected()) {
            toRemove.push_back(shape);
        }
    }

    // Удаление собранных объектов
    for (MyShape* shape : toRemove) {
        // Удаление связанных стрелок для нестрелочных объектов
        if (shape->getName() != "Arrow") {
            removeArrowsForObject(shape);
        }

        // Удаление самого объекта
        for (auto it = m_shapes.begin(); it != m_shapes.end(); ) {
            if (*it == shape) {
                shape->removeObserver(this);
                delete *it;
                it = m_shapes.erase(it);
                break;
            } else {
                ++it;
            }
        }
    }

    if (!toRemove.empty()) {
        notifyObservers();
    }
}

void ShapeContainer::clear() {
    // Разрыв связей стрелок перед удалением
    for (MyShape* shape : m_shapes) {
        Arrow* arrow = dynamic_cast<Arrow*>(shape);
        if (arrow) {
            arrow->disconnect();
        }
    }

    // Удаление всех объектов
    for (size_t i = 0; i < m_shapes.size(); i++) {
        m_shapes[i]->removeObserver(this);
        delete m_shapes[i];
    }
    m_shapes.clear();
    notifyObservers();
}

MyShape* ShapeContainer::getShapeAt(const QPoint& point) const {
    // Поиск фигуры по координатам с учетом Z-порядка (с конца списка)
    for (int i = m_shapes.size() - 1; i >= 0; i--) {
        if (m_shapes[i]->contains(point)) {
            return m_shapes[i];
        }
    }
    return nullptr;
}

std::vector<MyShape*> ShapeContainer::getSelectedShapes() const {
    std::vector<MyShape*> selected;
    for (size_t i = 0; i < m_shapes.size(); i++) {
        if (m_shapes[i]->isSelected()) {
            selected.push_back(m_shapes[i]);
        }
    }
    return selected;
}

std::vector<MyShape*> ShapeContainer::getAllShapes() const {
    return m_shapes;
}

bool ShapeContainer::isEmpty() const {
    return m_shapes.empty();
}

size_t ShapeContainer::size() const {
    return m_shapes.size();
}

void ShapeContainer::removeElementPtr(MyShape* shape) {
    // Удаление фигуры по указателю без удаления связанных стрелок
    for (auto it = m_shapes.begin(); it != m_shapes.end(); ++it) {
        if (*it == shape) {
            shape->removeObserver(this);
            m_shapes.erase(it);
            notifyObservers();
            return;
        }
    }
}

void ShapeContainer::saveToFile(const QString& filename) {
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(nullptr, "Ошибка", "Не удалось открыть файл для записи");
        return;
    }

    QTextStream stream(&file);
    stream << m_shapes.size() << "\n";

    // Паттерн Factory Method: каждая фигура сама знает, как себя сохранять
    for (MyShape* shape : m_shapes) {
        shape->save(stream);
    }

    file.close();
}

void ShapeContainer::loadFromFile(const QString& filename, ShapeFactory* factory) {
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(nullptr, "Ошибка", "Не удалось открыть файл для чтения");
        return;
    }

    clear();

    QTextStream stream(&file);
    int shapeCount;
    stream >> shapeCount;

    // Загрузка объектов с использованием фабрики
    for (int i = 0; i < shapeCount; i++) {
        QString type;
        stream >> type;

        MyShape* shape = factory->createShape(type);
        if (shape) {
            shape->load(stream, factory);
            shape->addObserver(this);
            m_shapes.push_back(shape);
        }
    }

    file.close();
    notifyObservers();
}

bool ShapeContainer::wouldCreateCycle(MyShape* from, MyShape* to) const {
    // Поиск в глубину для обнаружения циклов в графе зависимостей стрелок
    std::vector<MyShape*> visited;
    std::vector<MyShape*> toProcess = {to};

    while (!toProcess.empty()) {
        MyShape* current = toProcess.back();
        toProcess.pop_back();

        if (current == from) {
            return true;
        }

        if (std::find(visited.begin(), visited.end(), current) != visited.end()) {
            continue;
        }

        visited.push_back(current);

        // Поиск стрелок, выходящих из текущего объекта
        for (MyShape* shape : m_shapes) {
            Arrow* arrow = dynamic_cast<Arrow*>(shape);
            if (arrow && arrow->isConnected() && arrow->getFrom() == current) {
                toProcess.push_back(arrow->getTo());
            }
        }
    }

    return false;
}

bool ShapeContainer::arrowExists(MyShape* from, MyShape* to) const {
    // Проверка существования стрелки между заданными объектами
    for (MyShape* shape : m_shapes) {
        Arrow* arrow = dynamic_cast<Arrow*>(shape);
        if (arrow && arrow->isConnected()) {
            if (arrow->getFrom() == from && arrow->getTo() == to) {
                return true;
            }
        }
    }
    return false;
}

void ShapeContainer::removeArrowsForObject(MyShape* obj) {
    // Создание копии списка для безопасного удаления (избегаем проблем с итераторами)
    std::vector<MyShape*> shapesCopy = m_shapes;

    for (MyShape* shape : shapesCopy) {
        Arrow* arrow = dynamic_cast<Arrow*>(shape);
        if (arrow && arrow->isConnected()) {
            // Удаление стрелки, связанной с объектом
            if (arrow->usesObject(obj)) {
                for (auto it = m_shapes.begin(); it != m_shapes.end(); ) {
                    if (*it == arrow) {
                        arrow->removeObserver(this);
                        delete *it;
                        it = m_shapes.erase(it);
                        break;
                    } else {
                        ++it;
                    }
                }
            }
        }
    }
}

bool ShapeContainer::hasElement(MyShape* shape) const {
    return std::find(m_shapes.begin(), m_shapes.end(), shape) != m_shapes.end();
}
