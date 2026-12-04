#include "MainWindow.h"
#include "WifiScanner.h"
#include "NetworkDiagnostics.h"
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QFrame>
#include <QDateTime>
#include <QMessageBox>

namespace {
QFrame *card(const QString &title, QLabel **value) {
    auto *frame = new QFrame;
    frame->setObjectName("glassCard");
    auto *layout = new QVBoxLayout(frame);
    auto *caption = new QLabel(title);
    caption->setObjectName("muted");
    *value = new QLabel("—");
    (*value)->setObjectName("metric");
    layout->addWidget(caption);
    layout->addWidget(*value);
    return frame;
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("WiFiBoost Pro");
    resize(1180, 760);
    setMinimumSize(900, 620);
    setCentralWidget(buildDashboard());
    setStyleSheet(R"(
        QMainWindow, QWidget { background: #101318; color: #eef2f8; font-family: "Segoe UI"; }
        QFrame#glassCard { background: #1b222c; border: 1px solid #34404e; border-radius: 16px; }
        QLabel#muted { color: #98a7b9; font-size: 12px; }
        QLabel#metric { color: #f5f8fc; font-size: 24px; font-weight: 650; }
        QLabel#pageTitle { font-size: 26px; font-weight: 700; }
        QPushButton { background: #263d50; border: 1px solid #42627b; border-radius: 10px; padding: 10px 16px; }
        QPushButton:hover { background: #31536c; }
        QLineEdit { background: #171e27; border: 1px solid #34404e; border-radius: 9px; padding: 9px; }
        QTableWidget { background: #171e27; alternate-background-color: #1c2530; gridline-color: #303b48; border: 1px solid #303b48; border-radius: 12px; }
        QHeaderView::section { background: #222c38; color: #b9c8d8; padding: 9px; border: 0; }
    )");
    refreshWifi();
    refreshTimer_ = new QTimer(this);
    connect(refreshTimer_, &QTimer::timeout, this, &MainWindow::refreshWifi);
    refreshTimer_->start(15000);
}

QWidget *MainWindow::buildDashboard()
{
    auto *root = new QWidget;
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(26, 22, 26, 22);
    layout->setSpacing(16);

    auto *top = new QHBoxLayout;
    auto *title = new QLabel("WiFiBoost Pro");
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel("Состояние сети и диагностика");
    subtitle->setObjectName("muted");
    auto *brand = new QVBoxLayout;
    brand->addWidget(title);
    brand->addWidget(subtitle);
    top->addLayout(brand);
    top->addStretch();
    auto *scan = new QPushButton("Обновить Wi-Fi");
    connect(scan, &QPushButton::clicked, this, &MainWindow::refreshWifi);
    top->addWidget(scan);
    layout->addLayout(top);

    auto *metrics = new QGridLayout;
    metrics->setSpacing(12);
    metrics->addWidget(card("Подключение", &connectionValue_), 0, 0);
    metrics->addWidget(card("Уровень сигнала", &signalValue_), 0, 1);
    metrics->addWidget(card("Адаптер", &adapterValue_), 0, 2);
    metrics->addWidget(card("Средний ping", &pingValue_), 0, 3);
    layout->addLayout(metrics);

    auto *section = new QLabel("Окружающие Wi-Fi сети");
    section->setObjectName("pageTitle");
    section->setStyleSheet("font-size:18px");
    layout->addWidget(section);
    networks_ = new QTableWidget(0, 6);
    networks_->setHorizontalHeaderLabels({"SSID", "BSSID", "Сигнал", "Диапазон", "Канал", "Стандарт"});
    networks_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    networks_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    networks_->setSelectionBehavior(QAbstractItemView::SelectRows);
    networks_->setAlternatingRowColors(true);
    layout->addWidget(networks_, 1);

    auto *diag = new QHBoxLayout;
    hostInput_ = new QLineEdit("1.1.1.1");
    hostInput_->setMaximumWidth(190);
    auto *ping = new QPushButton("Проверить задержку");
    connect(ping, &QPushButton::clicked, this, &MainWindow::runPing);
    pingValue_->setText("Не измерено");
    diag->addWidget(new QLabel("Узел:"));
    diag->addWidget(hostInput_);
    diag->addWidget(ping);
    diag->addStretch();
    statusValue_ = new QLabel("Готово");
    statusValue_->setObjectName("muted");
    diag->addWidget(statusValue_);
    layout->addLayout(diag);
    return root;
}

void MainWindow::refreshWifi()
{
    QString error;
    const WifiStatus status = WifiScanner::currentStatus(&error);
    connectionValue_->setText(status.connected ? status.ssid : "Нет подключения");
    signalValue_->setText(status.connected ? QString("%1%").arg(status.signalQuality) : "—");
    adapterValue_->setText(status.connected ? status.interfaceName : "—");

    const auto list = WifiScanner::scan(&error);
    networks_->setRowCount(list.size());
    for (int i = 0; i < list.size(); ++i) {
        const auto &n = list.at(i);
        const QString values[] = {n.ssid, n.bssid, QString("%1%").arg(n.signalQuality),
                                  n.band, n.channel ? QString::number(n.channel) : "—", n.phy};
        for (int c = 0; c < 6; ++c)
            networks_->setItem(i, c, new QTableWidgetItem(values[c]));
    }
    statusValue_->setText(error.isEmpty()
        ? QString("Обновлено: %1").arg(QDateTime::currentDateTime().toString("HH:mm:ss"))
        : error);
}

void MainWindow::runPing()
{
    statusValue_->setText("Выполняется проверка…");
    const auto result = NetworkDiagnostics::ping(hostInput_->text());
    if (!result.error.isEmpty()) {
        pingValue_->setText("Ошибка");
        statusValue_->setText(result.error);
        return;
    }
    if (result.received == 0) {
        pingValue_->setText("Нет ответа");
    } else {
        pingValue_->setText(QString::number(result.averageMs, 'f', 1) + " ms");
    }
    statusValue_->setText(QString("Потери: %1% · Ответов: %2/%3")
        .arg(result.lossPercent, 0, 'f', 1).arg(result.received).arg(result.sent));
}