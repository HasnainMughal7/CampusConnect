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

void MainWindow::showFriendsPage()
{
    clearContentArea();
    QVBoxLayout* layout = new QVBoxLayout(contentArea);
    addTitle(layout, "Friends & User Search");

    QHBoxLayout* searchLayout = new QHBoxLayout();
    QLineEdit* searchInput = createLineEdit("Search by name, username, or department");
    QPushButton* searchButton = new QPushButton("Search");
    searchLayout->addWidget(searchInput, 1);
    searchLayout->addWidget(searchButton);
    layout->addLayout(searchLayout);

    QScrollArea* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    QWidget* listWidget = new QWidget();
    QVBoxLayout* listLayout = new QVBoxLayout(listWidget);

    auto renderFriendRequests = [=]() {
        addTitle(listLayout, "Pending Friend Requests");
        QJsonObject reqRes = api.get("/friends/requests");
        if (responseOk(reqRes)) {
            QJsonArray requests = reqRes.value("requests").toArray();
            if (requests.isEmpty()) {
                QLabel* empty = new QLabel("No pending requests.");
                empty->setObjectName("muted");
                listLayout->addWidget(empty);
            }
            for (const QJsonValue& value : requests) {
                QJsonObject request = value.toObject();
                QJsonObject sender = request.value("sender").toObject();
                QString requestId = request.value("id").toString();
                QWidget* card = createCard();
                QHBoxLayout* cardLayout = new QHBoxLayout(card);
                QLabel* name = new QLabel(sender.value("full_name").toString() + " (@" + sender.value("username").toString() + ")");
                QPushButton* accept = new QPushButton("Accept");
                QPushButton* reject = new QPushButton("Reject");
                accept->setObjectName("successButton");
                reject->setObjectName("dangerButton");
                cardLayout->addWidget(name, 1);
                cardLayout->addWidget(accept);
                cardLayout->addWidget(reject);
                listLayout->addWidget(card);

                connect(accept, &QPushButton::clicked, this, [=]() {
                    QJsonObject body;
                    body["requestId"] = requestId;
                    body["status"] = "accepted";
                    if (responseOk(api.post("/friends/respond", body)))
                        showFriendsPage();
                });
                connect(reject, &QPushButton::clicked, this, [=]() {
                    QJsonObject body;
                    body["requestId"] = requestId;
                    body["status"] = "rejected";
                    if (responseOk(api.post("/friends/respond", body)))
                        showFriendsPage();
                });
            }
        }
    };

    auto renderFriends = [=]() {
        addTitle(listLayout, "Your Friends");
        QJsonObject friendsRes = api.get("/friends");
        if (responseOk(friendsRes)) {
            QJsonArray friends = friendsRes.value("friends").toArray();
            if (friends.isEmpty()) {
                QLabel* empty = new QLabel("No friends yet. Search users and send requests.");
                empty->setObjectName("muted");
                listLayout->addWidget(empty);
            }
            for (const QJsonValue& value : friends) {
                QJsonObject user = value.toObject();
                QString userId = user.value("id").toString();
                QString nameText = user.value("full_name").toString() + " (@" + user.value("username").toString() + ")";
                QWidget* card = createCard();
                QHBoxLayout* cardLayout = new QHBoxLayout(card);
                QLabel* name = new QLabel(nameText);
                QPushButton* chat = new QPushButton("Chat");
                QPushButton* remove = new QPushButton("Remove");
                chat->setObjectName("secondaryButton");
                remove->setObjectName("dangerButton");
                cardLayout->addWidget(name, 1);
                cardLayout->addWidget(chat);
                cardLayout->addWidget(remove);
                listLayout->addWidget(card);

                connect(chat, &QPushButton::clicked, this, [=]() {
                    showChatWith(userId, nameText);
                });
                connect(remove, &QPushButton::clicked, this, [=]() {
                    if (responseOk(api.del("/friends/" + userId)))
                        showFriendsPage();
                });
            }
        }
    };

    renderFriendRequests();
    renderFriends();

    connect(searchButton, &QPushButton::clicked, this, [=]() {
        QString q = QString::fromUtf8(QUrl::toPercentEncoding(searchInput->text()));
        QJsonObject response = api.get("/users/search?q=" + q);
        if (!responseOk(response))
            return;

        QJsonArray users = response.value("users").toArray();
        if (users.isEmpty()) {
            showMessage("Search", "No users found.");
            return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Search Results");
        dialog.resize(640, 480);
        QVBoxLayout* dialogLayout = new QVBoxLayout(&dialog);

        for (const QJsonValue& value : users) {
            QJsonObject user = value.toObject();
            QString userId = user.value("id").toString();
            QString userName = user.value("full_name").toString() + " (@" + user.value("username").toString() + ")";

            QWidget* card = createCard();
            QHBoxLayout* row = new QHBoxLayout(card);
            QLabel* name = new QLabel(userName + " - " + user.value("department").toString());
            QPushButton* add = new QPushButton("Add Friend");
            QPushButton* buddy = new QPushButton("Study Buddy");
            add->setObjectName("secondaryButton");
            buddy->setObjectName("successButton");
            row->addWidget(name, 1);
            row->addWidget(add);
            row->addWidget(buddy);
            dialogLayout->addWidget(card);

            connect(add, &QPushButton::clicked, &dialog, [=, &dialog]() {
                QJsonObject body;
                body["receiverId"] = userId;
                if (responseOk(api.post("/friends/request", body))) {
                    showMessage("Friend Request", "Request sent.");
                    dialog.accept();
                }
            });

            connect(buddy, &QPushButton::clicked, &dialog, [=, &dialog]() {
                dialog.accept();
                showStudyBuddyDialog(userId, userName);
            });
        }
        dialogLayout->addStretch();
        dialog.exec();
    });

    listLayout->addStretch();
    scroll->setWidget(listWidget);
    layout->addWidget(scroll, 1);
}

void MainWindow::showStudyBuddyDialog(const QString& receiverId, const QString& receiverName)
{
    QDialog dialog(this);
    dialog.setWindowTitle("Study Buddy Request");
    dialog.resize(430, 420);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QLabel* title = new QLabel("Request " + receiverName + " as Study Buddy");
    title->setObjectName("sectionTitle");
    QLineEdit* subject = createLineEdit("Subject e.g. OOP");
    QLineEdit* topic = createLineEdit("Topic e.g. Polymorphism");
    QLineEdit* preferred = createLineEdit("Preferred time e.g. 8 PM");
    QTextEdit* message = createTextEdit("Message");
    QPushButton* send = new QPushButton("Send Request");

    layout->addWidget(title);
    layout->addWidget(subject);
    layout->addWidget(topic);
    layout->addWidget(preferred);
    layout->addWidget(message);
    layout->addWidget(send);

    connect(send, &QPushButton::clicked, &dialog, [&]() {
        QJsonObject body;
        body["receiverId"] = receiverId;
        body["subject"] = subject->text();
        body["topic"] = topic->text();
        body["preferredTime"] = preferred->text();
        body["message"] = message->toPlainText();
        if (responseOk(api.post("/study/buddy/request", body))) {
            showMessage("Study Buddy", "Request sent.");
            dialog.accept();
        }
    });

    dialog.exec();
}
