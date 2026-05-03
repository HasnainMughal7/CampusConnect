#include "ApiService.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
#include <QJsonDocument>
#include <QUrl>

ApiService::ApiService(QObject *parent) : QObject(parent)
{
    baseUrl = "https://campusconnect-backend-gev2.onrender.com";
}

void ApiService::setBaseUrl(const QString &url)
{
    QString cleanedUrl = url.trimmed();

    if (cleanedUrl.isEmpty())
    {
        baseUrl = "https://campusconnect-backend-gev2.onrender.com";
        return;
    }

    if (cleanedUrl.endsWith('/'))
        cleanedUrl.chop(1);

    baseUrl = cleanedUrl;
}

QString ApiService::getBaseUrl() const
{
    return baseUrl;
}

void ApiService::setAuthToken(const QString &token)
{
    authToken = token;
}

QString ApiService::getAuthToken() const
{
    return authToken;
}

QJsonObject ApiService::get(const QString &path)
{
    return sendRequest("GET", path);
}

QJsonObject ApiService::post(const QString &path, const QJsonObject &body)
{
    return sendRequest("POST", path, body);
}

QJsonObject ApiService::put(const QString &path, const QJsonObject &body)
{
    return sendRequest("PUT", path, body);
}

QJsonObject ApiService::del(const QString &path)
{
    return sendRequest("DELETE", path);
}

QJsonObject ApiService::sendRequest(const QString &method, const QString &path, const QJsonObject &body)
{
    QUrl url(baseUrl + path);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    if (!authToken.isEmpty())
    {
        QByteArray bearer = "Bearer " + authToken.toUtf8();
        request.setRawHeader("Authorization", bearer);
    }

    QNetworkReply *reply = nullptr;
    QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);

    if (method == "GET")
    {
        reply = networkManager.get(request);
    }
    else if (method == "POST")
    {
        reply = networkManager.post(request, payload);
    }
    else if (method == "PUT")
    {
        reply = networkManager.sendCustomRequest(request, "PUT", payload);
    }
    else if (method == "DELETE")
    {
        reply = networkManager.deleteResource(request);
    }

    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    QByteArray responseBytes = reply->readAll();

    if (reply->error() != QNetworkReply::NoError)
    {
        QString networkError = reply->errorString();
        reply->deleteLater();
        QJsonObject errorObj;
        errorObj["success"] = false;
        errorObj["error"] = networkError;
        return errorObj;
    }

    reply->deleteLater();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(responseBytes, &parseError);

    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        QJsonObject errorObj;
        errorObj["success"] = false;
        errorObj["error"] = "Invalid JSON response from server";
        return errorObj;
    }

    return doc.object();
}
