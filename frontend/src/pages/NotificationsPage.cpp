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
    isNotificationsPageOpen = true;

    QVBoxLayout* layout = new QVBoxLayout(contentArea);

    addTitle(layout, "Notifications");

    QScrollArea* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget* list = new QWidget();
    QVBoxLayout* listLayout = new QVBoxLayout(list);

    scroll->setWidget(list);
    layout->addWidget(scroll, 1);

    auto clearNotifications = [=]() {
        QLayoutItem* item;

        while ((item = listLayout->takeAt(0)) != nullptr)
        {
            if (item->widget())
            {
                item->widget()->hide();
                delete item->widget();
            }

            delete item;
        }
    };

    auto loadNotifications = [=]() {
        if (!isNotificationsPageOpen)
            return;

        clearNotifications();

        QJsonObject response = api.get("/notifications");

        if (responseOk(response))
        {
            QJsonArray notifications = response.value("notifications").toArray();

            if (notifications.isEmpty())
            {
                QLabel* empty = new QLabel("No new notifications.");
                empty->setObjectName("muted");
                listLayout->addWidget(empty);
            }

            for (const QJsonValue& value : notifications)
            {
                QJsonObject note = value.toObject();

                QString id = note.value("id").toString();

                QWidget* card = createCard();
                QHBoxLayout* row = new QHBoxLayout(card);

                QLabel* text = new QLabel("NEW • " + note.value("message").toString());
                text->setWordWrap(true);

                QPushButton* mark = new QPushButton("Mark Read");
                mark->setObjectName("secondaryButton");

                row->addWidget(text, 1);
                row->addWidget(mark);

                listLayout->addWidget(card);

                connect(mark, &QPushButton::clicked, this, [=]() {
                    if (responseOk(api.post("/notifications/" + id + "/read", QJsonObject())))
                    {
                        updateNotificationBadge(false);
                        card->hide();
                        card->deleteLater();
                    }
                });
            }
        }

        listLayout->addStretch();
    };

    loadNotifications();

    QTimer* pageTimer = new QTimer(list);
    pageTimer->setInterval(5000);

    connect(pageTimer, &QTimer::timeout, this, [=]() {
        loadNotifications();
        updateNotificationBadge(false);
    });

    pageTimer->start();
}
