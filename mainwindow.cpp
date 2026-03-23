#include "MainWindow.h"
#include <QMenu>
#include <QAction>
#include <QMenuBar>
#include <QToolBar>
#include <QColorDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QDockWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Визуальный редактор - ЛР №7");
    setMinimumSize(800, 600);
    resize(1200, 700);

    // Основная рабочая область для рисования
    m_drawingArea = new DrawingArea(this);
    setCentralWidget(m_drawingArea);

    // Док-виджет с деревом объектов для отображения иерархии
    m_treeDock = new QDockWidget("Object Tree", this);
    m_treeDock->setWidget(m_drawingArea->getTreeWidget());
    addDockWidget(Qt::RightDockWidgetArea, m_treeDock);

    // Подключаем сигналы для синхронизации интерфейса
    connect(m_drawingArea->getTreeWidget(), &ShapeTreeWidget::focusRequested,
            m_drawingArea, qOverload<>(&QWidget::setFocus));

    setupMenu();
}

MainWindow::~MainWindow() {}

// Создание меню и панелей инструментов
void MainWindow::setupMenu() {
    // Меню File: операции с файлами
    QMenu* fileMenu = menuBar()->addMenu("&File");

    QAction* saveAction = new QAction("&Save", this);
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveToFile);
    fileMenu->addAction(saveAction);

    QAction* loadAction = new QAction("&Load", this);
    loadAction->setShortcut(QKeySequence::Open);
    connect(loadAction, &QAction::triggered, this, &MainWindow::loadFromFile);
    fileMenu->addAction(loadAction);

    fileMenu->addSeparator();

    QAction* clearAction = new QAction("&Clear All", this);
    clearAction->setShortcut(QKeySequence("Ctrl+N"));
    connect(clearAction, &QAction::triggered, this, &MainWindow::clearAll);
    fileMenu->addAction(clearAction);

    // Меню Edit: редактирование объектов
    QMenu* editMenu = menuBar()->addMenu("&Edit");

    QAction* colorAction = new QAction("&Change Color", this);
    colorAction->setShortcut(QKeySequence("Ctrl+C"));
    connect(colorAction, &QAction::triggered, this, &MainWindow::changeColor);
    editMenu->addAction(colorAction);

    QAction* deleteAction = new QAction("&Delete Selected", this);
    deleteAction->setShortcut(QKeySequence::Delete);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteSelected);
    editMenu->addAction(deleteAction);

    editMenu->addSeparator();

    QAction* groupAction = new QAction("&Group", this);
    groupAction->setShortcut(QKeySequence("Ctrl+G"));
    connect(groupAction, &QAction::triggered, this, &MainWindow::groupSelected);
    editMenu->addAction(groupAction);

    QAction* ungroupAction = new QAction("&Ungroup", this);
    ungroupAction->setShortcut(QKeySequence("Ctrl+U"));
    connect(ungroupAction, &QAction::triggered, this, &MainWindow::ungroupSelected);
    editMenu->addAction(ungroupAction);

    editMenu->addSeparator();

    QAction* arrowAction = new QAction("Create &Arrow (Key 4)", this);
    arrowAction->setShortcut(QKeySequence("4"));
    connect(arrowAction, &QAction::triggered, this, &MainWindow::createArrow);
    editMenu->addAction(arrowAction);

    // Меню Shapes: создание базовых фигур
    QMenu* shapesMenu = menuBar()->addMenu("&Shapes");

    QAction* circleAction = new QAction("&Circle (Key 1)", this);
    circleAction->setShortcut(QKeySequence("1"));
    connect(circleAction, &QAction::triggered, this, &MainWindow::createCircle);
    shapesMenu->addAction(circleAction);

    QAction* rectAction = new QAction("&Rectangle (Key 2)", this);
    rectAction->setShortcut(QKeySequence("2"));
    connect(rectAction, &QAction::triggered, this, &MainWindow::createRectangle);
    shapesMenu->addAction(rectAction);

    QAction* triangleAction = new QAction("&Triangle (Key 3)", this);
    triangleAction->setShortcut(QKeySequence("3"));
    connect(triangleAction, &QAction::triggered, this, &MainWindow::createTriangle);
    shapesMenu->addAction(triangleAction);

    // Меню View: управление отображением
    QMenu* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction(m_treeDock->toggleViewAction());
}

void MainWindow::createCircle() {
    m_drawingArea->setCurrentShapeType("Circle");
}

void MainWindow::createRectangle() {
    m_drawingArea->setCurrentShapeType("Rectangle");
}

void MainWindow::createTriangle() {
    m_drawingArea->setCurrentShapeType("Triangle");
}

// Создание стрелки между выделенными объектами
void MainWindow::createArrow() {
    m_drawingArea->createArrowFromSelection();
}

void MainWindow::changeColor() {
    QColor color = QColorDialog::getColor(Qt::black, this, "Select Color");
    if (color.isValid()) {
        m_drawingArea->changeColorSelected(color);
    }
}

void MainWindow::deleteSelected() {
    m_drawingArea->deleteSelected();
}

void MainWindow::clearAll() {
    if (QMessageBox::question(this, "Clear All",
                              "Вы уверены, что хотите удалить все объекты?") == QMessageBox::Yes) {
        m_drawingArea->clearAll();
    }
}

void MainWindow::groupSelected() {
    m_drawingArea->groupSelected();
}

void MainWindow::ungroupSelected() {
    m_drawingArea->ungroupSelected();
}

// Сохранение проекта в файл (паттерн Factory Method)
void MainWindow::saveToFile() {
    QString filename = QFileDialog::getSaveFileName(
        this, "Save Project", "", "Text Files (*.txt)");
    if (!filename.isEmpty()) {
        m_drawingArea->saveToFile(filename);
        QMessageBox::information(this, "Сохранение", "Проект успешно сохранен");
    }
}

// Загрузка проекта из файла
void MainWindow::loadFromFile() {
    QString filename = QFileDialog::getOpenFileName(
        this, "Load Project", "", "Text Files (*.txt)");
    if (!filename.isEmpty()) {
        m_drawingArea->loadFromFile(filename);
        QMessageBox::information(this, "Загрузка", "Проект успешно загружен");
    }
}
