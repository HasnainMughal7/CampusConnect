#include "MainWindow.h"

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QFrame>
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QInputDialog>
#include <QDialog>
#include <QTabWidget>
#include <QUrl>
#include <QTimer>
#include <QLayoutItem>

void MainWindow::showNotificationsPage()
{
    clearContentArea();
    const int thisPageToken = pageToken;
    isNotificationsPageOpen = true;

    QVBoxLayout *layout = new QVBoxLayout(contentArea);

    addTitle(layout, "Notifications");

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget *list = new QWidget();
    QVBoxLayout *listLayout = new QVBoxLayout(list);

    scroll->setWidget(list);
    layout->addWidget(scroll, 1);

    auto clearNotifications = [=]()
    {
        QLayoutItem *item;

        while ((item = listLayout->takeAt(0)) != nullptr)
        {
            if (item->widget())
            {
                item->widget()->hide();
                item->widget()->setParent(nullptr);
                item->widget()->deleteLater();
            }

            delete item;
        }
    };

    auto loadNotifications = [=]()
    {
        if (thisPageToken != pageToken || !isNotificationsPageOpen)
            return;

        clearNotifications();

        QJsonObject response = api.get("/notifications");

        if (responseOk(response))
        {
            QJsonArray notifications = response.value("notifications").toArray();

            if (notifications.isEmpty())
            {
                QLabel *empty = new QLabel("No new notifications.");
                empty->setObjectName("muted");
                listLayout->addWidget(empty);
            }

            for (const QJsonValue &value : notifications)
            {
                QJsonObject note = value.toObject();

                QString id = note.value("id").toString();

                QWidget *card = createCard();
                QHBoxLayout *row = new QHBoxLayout(card);

                QLabel *text = new QLabel("NEW • " + note.value("message").toString());
                text->setWordWrap(true);

                QPushButton *mark = new QPushButton("Mark Read");
                mark->setObjectName("secondaryButton");

                row->addWidget(text, 1);
                row->addWidget(mark);

                listLayout->addWidget(card);

                connect(mark, &QPushButton::clicked, this, [=]()
                        {
                            if (responseOk(api.post("/notifications/" + id + "/read", QJsonObject())))
                            {
                                updateNotificationBadge(false);
                                card->hide();
                                card->setParent(nullptr);
                                card->deleteLater();
                            } });
            }
        }

        listLayout->addStretch();
    };

    loadNotifications();

    stopNotificationPageTimer();

    notificationPageTimer = new QTimer(this);
    notificationPageTimer->setInterval(5000);

    connect(notificationPageTimer, &QTimer::timeout, this, [=]()
            {
    if (thisPageToken != pageToken || !isNotificationsPageOpen)
        return;

    loadNotifications();
    updateNotificationBadge(false); });

    notificationPageTimer->start();
}
