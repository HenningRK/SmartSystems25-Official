#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QTimer>
#include <QUrl>
#include <QJsonObject>
#include <QString>

struct SensorData {
    double front_cm = 0;
    double left_cm  = 0;
    double right_cm = 0;
};

struct RobotStatus {
    QString state;        // "idle", "running", "blocked", etc.
    QString last_action;  // "FORWARD", "TURN_LEFT", ...
    int last_cells = 0;
};

class QNetworkAccessManager;
class QTimer;

class PiBridge : public QObject {
    Q_OBJECT
public:
    explicit PiBridge(const QUrl &baseUrl, QObject *parent = nullptr);

    bool isConnected() const { return connected; }
    QString baseUrl() const { return m_baseUrl; }

    void startPolling(int intervalMs = 300);
    void stopPolling();

    void sendCommand(const QString &action, int cells = 0);

signals:
    void sensorsUpdated(const SensorData &s);
    void statusUpdated(const RobotStatus &st);
    void errorOccurred(const QString &msg);
    void commandSent(const QString &action, int cells);
    void connectionChanged(bool connected);

private:
    void pollSensors();
    void pollStatus();

    QString m_baseUrl;
    QNetworkAccessManager *net = nullptr;
    QTimer *pollTimer = nullptr;
    QUrl base;
    bool connected = false;

    SensorData lastSensors;
    RobotStatus lastStatus;
};

