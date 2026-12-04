#include "WifiScanner.h"
#include <windows.h>
#include <wlanapi.h>
#include <objbase.h>
#include <QByteArray>
#include <QtMath>

#pragma comment(lib, "wlanapi.lib")

namespace {
QString wide(const wchar_t *value) {
    return value ? QString::fromWCharArray(value) : QString{};
}
QString macAddress(const DOT11_MAC_ADDRESS &mac) {
    return QString("%1:%2:%3:%4:%5:%6")
        .arg(mac[0],2,16,QChar('0')).arg(mac[1],2,16,QChar('0'))
        .arg(mac[2],2,16,QChar('0')).arg(mac[3],2,16,QChar('0'))
        .arg(mac[4],2,16,QChar('0')).arg(mac[5],2,16,QChar('0')).toUpper();
}
QString phyName(DOT11_PHY_TYPE type) {
    switch (type) {
    case dot11_phy_type_fhss: return "FHSS";
    case dot11_phy_type_dsss: return "DSSS";
    case dot11_phy_type_irbaseband: return "IR";
    case dot11_phy_type_ofdm: return "802.11a";
    case dot11_phy_type_hrdsss: return "802.11b";
    case dot11_phy_type_erp: return "802.11g";
    case dot11_phy_type_ht: return "802.11n";
    case dot11_phy_type_vht: return "802.11ac";
    case dot11_phy_type_he: return "802.11ax";
    default: return "Unknown";
    }
}
int channelFromFrequency(ULONG khz) {
    const double mhz = khz / 1000.0;
    if (mhz >= 2412 && mhz <= 2472) return qRound((mhz - 2407) / 5);
    if (mhz == 2484) return 14;
    if (mhz >= 5000 && mhz < 5900) return qRound((mhz - 5000) / 5);
    if (mhz >= 5955 && mhz <= 7115) return qRound((mhz - 5950) / 5);
    return 0;
}
QString authName(DOT11_AUTH_ALGORITHM auth) {
    switch (auth) {
    case DOT11_AUTH_ALGO_80211_OPEN: return "Open";
    case DOT11_AUTH_ALGO_80211_SHARED_KEY: return "WEP";
    case DOT11_AUTH_ALGO_WPA: return "WPA";
    case DOT11_AUTH_ALGO_WPA_PSK: return "WPA-PSK";
    case DOT11_AUTH_ALGO_RSNA: return "WPA2";
    case DOT11_AUTH_ALGO_RSNA_PSK: return "WPA2-PSK";
    case DOT11_AUTH_ALGO_WPA3: return "WPA3";
    case DOT11_AUTH_ALGO_WPA3_ENT: return "WPA3-Enterprise";
    default: return "Unknown";
    }
}
}

QVector<WifiNetwork> WifiScanner::scan(QString *error)
{
    QVector<WifiNetwork> result;
    HANDLE handle = nullptr;
    DWORD negotiated = 0;
    DWORD rc = WlanOpenHandle(2, nullptr, &negotiated, &handle);
    if (rc != ERROR_SUCCESS) {
        if (error) *error = QString("WlanOpenHandle: %1").arg(rc);
        return result;
    }

    PWLAN_INTERFACE_INFO_LIST interfaces = nullptr;
    rc = WlanEnumInterfaces(handle, nullptr, &interfaces);
    if (rc != ERROR_SUCCESS) {
        if (error) *error = QString("WlanEnumInterfaces: %1").arg(rc);
        WlanCloseHandle(handle, nullptr);
        return result;
    }

    for (DWORD i = 0; i < interfaces->dwNumberOfItems; ++i) {
        const auto &iface = interfaces->InterfaceInfo[i];
        if (iface.isState != wlan_interface_state_connected &&
            iface.isState != wlan_interface_state_disconnected) continue;
        WlanScan(handle, &iface.InterfaceGuid, nullptr, nullptr, nullptr);
        PWLAN_BSS_LIST bss = nullptr;
        rc = WlanGetNetworkBssList(handle, &iface.InterfaceGuid, nullptr,
                                   dot11_BSS_type_any, FALSE, nullptr, &bss);
        if (rc != ERROR_SUCCESS || !bss) continue;

        for (DWORD j = 0; j < bss->dwNumberOfItems; ++j) {
            const auto &entry = bss->wlanBssEntries[j];
            WifiNetwork network;
            const QString ssid = QString::fromUtf8(
                reinterpret_cast<const char *>(entry.dot11Ssid.ucSSID),
                static_cast<qsizetype>(entry.dot11Ssid.uSSIDLength));
            network.ssid = ssid.isEmpty() ? "<Hidden network>" : ssid;
            network.bssid = macAddress(entry.dot11Bssid);
            network.signalQuality = static_cast<int>(entry.uLinkQuality);
            network.channel = channelFromFrequency(entry.ulChCenterFrequency);
            network.band = entry.ulChCenterFrequency < 3000000 ? "2.4 GHz" :
                           entry.ulChCenterFrequency < 5925000 ? "5 GHz" : "6 GHz";
            network.phy = phyName(entry.dot11BssPhyType);
            network.security = "Protected";
            result.push_back(network);
        }
        WlanFreeMemory(bss);
    }

    if (interfaces) WlanFreeMemory(interfaces);
    WlanCloseHandle(handle, nullptr);
    return result;
}

WifiStatus WifiScanner::currentStatus(QString *error)
{
    WifiStatus status;
    HANDLE handle = nullptr;
    DWORD negotiated = 0;
    DWORD rc = WlanOpenHandle(2, nullptr, &negotiated, &handle);
    if (rc != ERROR_SUCCESS) {
        if (error) *error = QString("WlanOpenHandle: %1").arg(rc);
        return status;
    }
    PWLAN_INTERFACE_INFO_LIST list = nullptr;
    rc = WlanEnumInterfaces(handle, nullptr, &list);
    if (rc == ERROR_SUCCESS && list) {
        for (DWORD i = 0; i < list->dwNumberOfItems; ++i) {
            const auto &iface = list->InterfaceInfo[i];
            if (iface.isState != wlan_interface_state_connected) continue;
            status.connected = true;
            status.interfaceName = wide(iface.strInterfaceDescription);
            PWLAN_CONNECTION_ATTRIBUTES attrs = nullptr;
            DWORD size = 0;
            WLAN_OPCODE_VALUE_TYPE type{};
            if (WlanQueryInterface(handle, &iface.InterfaceGuid,
                wlan_intf_opcode_current_connection, nullptr, &size,
                reinterpret_cast<PVOID *>(&attrs), &type) == ERROR_SUCCESS && attrs) {
                const auto &c = attrs->wlanAssociationAttributes;
                status.ssid = QString::fromUtf8(
                    reinterpret_cast<const char *>(c.dot11Ssid.ucSSID),
                    static_cast<qsizetype>(c.dot11Ssid.uSSIDLength));
                status.bssid = macAddress(c.dot11Bssid);
                status.signalQuality = static_cast<int>(c.wlanSignalQuality);
                status.radioType = phyName(attrs->wlanAssociationAttributes.dot11PhyType);
                status.channel = 0;
                WlanFreeMemory(attrs);
            }
            break;
        }
    } else if (error) {
        *error = QString("WlanEnumInterfaces: %1").arg(rc);
    }
    if (list) WlanFreeMemory(list);
    WlanCloseHandle(handle, nullptr);
    return status;
}
