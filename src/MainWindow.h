#pragma once
#include <QMainWindow>
#include <QLabel>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QTimer>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void refreshWifi();
    void runPing();

private:
    QWidget *buildDashboard();
    QLabel *connectionValue_ = nullptr;
    QLabel *signalValue_ = nullptr;
    QLabel *adapterValue_ = nullptr;
    QLabel *pingValue_ = nullptr;
    QLabel *statusValue_ = nullptr;
    QTableWidget *networks_ = nullptr;
    QLineEdit *hostInput_ = nullptr;
    QPushButton *scanButton_ = nullptr;
    QTimer *refreshTimer_ = nullptr;
};