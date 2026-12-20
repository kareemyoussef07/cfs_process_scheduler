#pragma once

#include <QtWidgets/QMainWindow>

class QtWidgetsApplication2 : public QMainWindow
{
    Q_OBJECT

public:
    QtWidgetsApplication2(QWidget *parent = nullptr);
    ~QtWidgetsApplication2();

private:
    struct Impl;   // all widgets and data live in the .cpp
    Impl* d;
};
