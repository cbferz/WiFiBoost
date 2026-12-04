#pragma once
#include <QString>
#include <QVector>

struct PingResult {
    QString host;
    double averageMs = 0;
    double minMs = 0;
    double maxMs = 0;
    int received = 0;
    int sent = 0;
    double lossPercent = 0;
    QString error;
};

class NetworkDiagnostics
{
public:
    static PingResult ping(const QString &host, int count = 4, int timeoutMs = 1200);
};