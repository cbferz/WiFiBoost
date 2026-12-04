#include "NetworkDiagnostics.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <QHostInfo>
#include <QHostAddress>
#include <QAbstractSocket>
#include <QByteArray>
#include <algorithm>

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

PingResult NetworkDiagnostics::ping(const QString &host, int count, int timeoutMs)
{
    PingResult result;
    result.host = host.trimmed();
    result.sent = std::clamp(count, 1, 20);
    if (result.host.isEmpty()) {
        result.error = "Укажите адрес узла.";
        return result;
    }
    const QHostInfo info = QHostInfo::fromName(result.host);
    if (info.error() != QHostInfo::NoError || info.addresses().isEmpty()) {
        result.error = "Не удалось разрешить имя узла.";
        return result;
    }
    const QHostAddress address = info.addresses().first();
    if (address.protocol() != QAbstractSocket::IPv4Protocol) {
        result.error = "В первой версии поддерживается IPv4.";
        return result;
    }
    const quint32 ip = address.toIPv4Address();
    HANDLE icmp = IcmpCreateFile();
    if (icmp == INVALID_HANDLE_VALUE) {
        result.error = "Не удалось создать ICMP-сессию.";
        return result;
    }

    QByteArray payload("WiFiBoost diagnostic");
    QByteArray reply(sizeof(ICMP_ECHO_REPLY) + payload.size() + 16, Qt::Uninitialized);
    QVector<double> times;
    for (int i = 0; i < result.sent; ++i) {
        const DWORD received = IcmpSendEcho(icmp, ip, payload.data(),
            static_cast<WORD>(payload.size()), nullptr, reply.data(),
            static_cast<DWORD>(reply.size()), static_cast<DWORD>(timeoutMs));
        if (received > 0) {
            const auto *echo = reinterpret_cast<const ICMP_ECHO_REPLY *>(reply.constData());
            if (echo->Status == IP_SUCCESS) {
                ++result.received;
                times.push_back(static_cast<double>(echo->RoundTripTime));
            }
        }
    }
    IcmpCloseHandle(icmp);
    result.lossPercent = 100.0 * (result.sent - result.received) / result.sent;
    if (!times.isEmpty()) {
        const auto bounds = std::minmax_element(times.cbegin(), times.cend());
        result.minMs = *bounds.first;
        result.maxMs = *bounds.second;
        double sum = 0;
        for (double t : times) sum += t;
        result.averageMs = sum / times.size();
    }
    return result;
}
