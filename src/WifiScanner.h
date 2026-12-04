#pragma once
#include <QString>
#include <QVector>

struct WifiNetwork {
    QString ssid;
    QString bssid;
    QString security;
    QString band;
    int signalQuality = 0;
    int channel = 0;
    QString phy;
};

struct WifiStatus {
    bool connected = false;
    QString interfaceName;
    QString ssid;
    QString bssid;
    int signalQuality = 0;
    int channel = 0;
    QString radioType;
};

class WifiScanner
{
public:
    static QVector<WifiNetwork> scan(QString *error = nullptr);
    static WifiStatus currentStatus(QString *error = nullptr);
};