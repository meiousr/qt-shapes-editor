#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "DrawingArea.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void createCircle();
    void createRectangle();
    void createTriangle();
    void createArrow();
    void changeColor();
    void deleteSelected();
    void clearAll();
    void groupSelected();
    void ungroupSelected();
    void saveToFile();
    void loadFromFile();

private:
    void setupMenu();

    DrawingArea* m_drawingArea;
    QDockWidget* m_treeDock;
};

#endif // MAINWINDOW_H
