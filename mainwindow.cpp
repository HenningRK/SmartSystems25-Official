#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatwindow.h"
#include "pibridge.h"

#include <QSslSocket>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkProxyFactory>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QDesktopServices>
#include <QUrl>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , dashboard(nullptr)
    , networkManager(new QNetworkAccessManager(this))
{
    ui->setupUi(this);
    setWindowTitle("SmartSystems25");

    // MainWindow has one PiBridge instance:
    piBridge = new PiBridge(QUrl("http://172.20.10.2:5000"), this);
    piBridge->startPolling(300);
}

MainWindow::~MainWindow() {
    delete ui;
    delete dashboard;
}

void MainWindow::on_button1_clicked() {

    if (!chatWindow){
        chatWindow = new ChatWindow(this, piBridge); // pass SAME PiBridge
    }

    chatWindow->show();
    chatWindow->raise();
    chatWindow->activateWindow();


}

void MainWindow::onApiReply(QNetworkReply *reply) {
    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << "Error:" << reply->errorString();
        reply->deleteLater();
        return;
    }

    QByteArray responseData = reply->readAll();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData);

    qDebug() << "API Response:" << jsonDoc;

    // Example: show response in QLabel
    if (jsonDoc.isObject()) {
        QJsonObject root = jsonDoc.object();
        if (root.contains("choices")) {
            QJsonArray choices = root["choices"].toArray();
            if (!choices.isEmpty()) {
                QString content = choices[0].toObject()["message"].toObject()["content"].toString();
                ui->label->setText(content);
            }
        }
    }

    reply->deleteLater();
}


void MainWindow::on_button2_clicked() {
    const QUrl url("http://172.20.10.2:5000/");  // <-- your Pi dashboard URL

    if (!QDesktopServices::openUrl(url)) {
        qDebug() << "Failed to open Pi dashboard:" << url;
    }
}
