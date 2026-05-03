#pragma once

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QNetworkAccessManager>

class ApiService : public QObject
{
    Q_OBJECT

private:
    QString baseUrl;
    QString authToken;
    QNetworkAccessManager networkManager;

    QJsonObject sendRequest(const QString& method, const QString& path, const QJsonObject& body = QJsonObject());

public:
    explicit ApiService(QObject* parent = nullptr);

    void setBaseUrl(const QString& url);
    QString getBaseUrl() const;

    void setAuthToken(const QString& token);
    QString getAuthToken() const;

    QJsonObject get(const QString& path);
    QJsonObject post(const QString& path, const QJsonObject& body);
    QJsonObject put(const QString& path, const QJsonObject& body);
    QJsonObject del(const QString& path);
};
