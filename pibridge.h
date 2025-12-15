#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QTimer>
#include <QUrl>
#include <QJsonObject>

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

class PiBridge : public QObject {
    Q_OBJECT
public:
    explicit PiBridge(const QUrl &baseUrl, QObject *parent = nullptr);

    void startPolling(int intervalMs = 300);
    void stopPolling();

    void sendCommand(const QString &action, int cells = 0);

signals:
    void sensorsUpdated(const SensorData &s);
    void statusUpdated(const RobotStatus &st);
    void errorOccurred(const QString &msg);
    void commandSent(const QString &action, int cells);

private:
    void pollSensors();
    void pollStatus();

    QNetworkAccessManager net;
    QTimer timer;
    QUrl base;

    SensorData lastSensors;
    RobotStatus lastStatus;
};

