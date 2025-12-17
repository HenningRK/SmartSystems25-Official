#include "pibridge.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QTimer>
#include <QJsonDocument>

PiBridge::PiBridge(const QUrl &baseUrl, QObject *parent)
    : QObject(parent),
    base(baseUrl),
    net(new QNetworkAccessManager(this)),
    pollTimer(new QTimer(this))
{
    connect(pollTimer, &QTimer::timeout, this, [this]() {
        pollSensors();
        pollStatus();
    });
}

void PiBridge::startPolling(int intervalMs)
{
    pollTimer->start(intervalMs);
    pollSensors();
    pollStatus();
}

void PiBridge::stopPolling()
{
    pollTimer->stop();
}

void PiBridge::pollSensors()
{
    qDebug() << "Polling:" << base.resolved(QUrl("/sensors")).toString();
    QNetworkRequest req(base.resolved(QUrl("/sensors")));
    auto *reply = net->get(req);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QByteArray data = reply->readAll();
        auto err = reply->error();
        QString errStr = reply->errorString();
        reply->deleteLater();

        if (err != QNetworkReply::NoError) {
            emit errorOccurred("Pi /sensors error: " + errStr);
            return;
        }

        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isObject()) {
            emit errorOccurred("Pi /sensors invalid JSON");
            return;
        }

        QJsonObject o = doc.object();
        SensorData s;
        s.front_cm = o.value("front_cm").toDouble();
        s.left_cm  = o.value("left_cm").toDouble();
        s.right_cm = o.value("right_cm").toDouble();

        lastSensors = s;
        emit sensorsUpdated(s);
    });
}

void PiBridge::pollStatus()
{
    QNetworkRequest req(base.resolved(QUrl("/status")));
    auto *reply = net->get(req);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QByteArray data = reply->readAll();
        auto err = reply->error();
        QString errStr = reply->errorString();
        reply->deleteLater();

        if (err != QNetworkReply::NoError) {
            emit errorOccurred("Pi /status error: " + errStr);
            return;
        }

        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isObject()) {
            emit errorOccurred("Pi /status invalid JSON");
            return;
        }

        QJsonObject o = doc.object();
        RobotStatus st;
        st.state = o.value("state").toString();
        st.last_action = o.value("last_action").toString();
        st.last_cells = o.value("last_cells").toInt();

        lastStatus = st;
        emit statusUpdated(st);
    });
}

void PiBridge::sendCommand(const QString &action, int cells)
{
    // basic validation: prevent nonsense from being sent
    static const QStringList allowed = {"FORWARD","TURN_LEFT","TURN_RIGHT","STOP"};
    if (!allowed.contains(action)) {
        emit errorOccurred("Blocked invalid action: " + action);
        return;
    }
    if (cells < 0) cells = 0;
    if (cells > 20) cells = 20; // safety cap

    QJsonObject body;
    body["action"] = action;
    body["cells"] = cells;

    QNetworkRequest req(base.resolved(QUrl("/command")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    auto *reply = net->post(req, QJsonDocument(body).toJson());

    connect(reply, &QNetworkReply::finished, this, [this, reply, action, cells]() {
        QByteArray data = reply->readAll();
        auto err = reply->error();
        QString errStr = reply->errorString();
        reply->deleteLater();

        if (err != QNetworkReply::NoError) {
            emit errorOccurred("Pi /command error: " + errStr);
            return;
        }

        emit commandSent(action, cells);
        Q_UNUSED(data);
    });
}
