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

void MainWindow::showChatPage()
{
    clearContentArea();
    QVBoxLayout *layout = new QVBoxLayout(contentArea);
    addTitle(layout, "Chat");

    QLabel *hint = new QLabel("Open a chat with any friend. Messages are stored online and can be viewed from another device.");
    hint->setObjectName("muted");
    layout->addWidget(hint);

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    QWidget *list = new QWidget();
    QVBoxLayout *listLayout = new QVBoxLayout(list);

    QJsonObject response = api.get("/friends");
    if (responseOk(response))
    {
        QJsonArray friends = response.value("friends").toArray();
        for (const QJsonValue &value : friends)
        {
            QJsonObject user = value.toObject();
            QString userId = user.value("id").toString();
            QString name = user.value("full_name").toString() + " (@" + user.value("username").toString() + ")";
            QWidget *card = createCard();
            QHBoxLayout *row = new QHBoxLayout(card);
            QLabel *label = new QLabel(name);
            QPushButton *open = new QPushButton("Open Chat");
            open->setObjectName("secondaryButton");
            row->addWidget(label, 1);
            row->addWidget(open);
            listLayout->addWidget(card);

            connect(open, &QPushButton::clicked, this, [=]()
                    { showChatWith(userId, name); });
        }
    }

    listLayout->addStretch();
    scroll->setWidget(list);
    layout->addWidget(scroll, 1);
}

void MainWindow::showChatWith(const QString &otherUserId, const QString &otherName)
{
    clearContentArea();

    const int thisPageToken = pageToken;

    isChatScreenOpen = true;
    activeChatUserId = otherUserId;

    QVBoxLayout *layout = new QVBoxLayout(contentArea);

    QHBoxLayout *top = new QHBoxLayout();

    QLabel *title = new QLabel("Chat with " + otherName);
    title->setObjectName("sectionTitle");

    QPushButton *back = new QPushButton("Back");
    back->setObjectName("secondaryButton");

    top->addWidget(title, 1);
    top->addWidget(back);

    layout->addLayout(top);

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget *list = new QWidget();
    QVBoxLayout *listLayout = new QVBoxLayout(list);

    scroll->setWidget(list);

    QTextEdit *input = createTextEdit("Type a message...");
    QPushButton *send = new QPushButton("Send");

    layout->addWidget(scroll, 1);
    layout->addWidget(input);
    layout->addWidget(send);

    auto clearMessages = [=]()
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

    auto loadMessages = [=]()
    {
        if (thisPageToken != pageToken || !isChatScreenOpen || activeChatUserId != otherUserId)
            return;

        clearMessages();

        QJsonObject response = api.get("/chat/messages/" + otherUserId);

        if (responseOk(response))
        {
            QJsonArray messages = response.value("messages").toArray();

            if (messages.isEmpty())
            {
                QLabel *empty = new QLabel("No messages yet. Start the conversation.");
                empty->setObjectName("muted");
                listLayout->addWidget(empty);
            }

            for (const QJsonValue &value : messages)
            {
                QJsonObject msg = value.toObject();

                bool mine = msg.value("sender_id").toString() == currentUserId;

                QWidget *card = createCard();
                QVBoxLayout *cardLayout = new QVBoxLayout(card);

                QLabel *sender = new QLabel(mine ? "You" : otherName);
                sender->setObjectName("muted");

                QLabel *text = new QLabel(msg.value("content").toString());
                text->setWordWrap(true);

                cardLayout->addWidget(sender);
                cardLayout->addWidget(text);

                listLayout->addWidget(card);
            }
        }

        listLayout->addStretch();
    };

    loadMessages();

    connect(back, &QPushButton::clicked, this, [=]()
            {
        stopChatRefreshTimer();
        showChatPage(); });

    connect(send, &QPushButton::clicked, this, [=]()
            {
        QString messageText = input->toPlainText().trimmed();

        if (messageText.isEmpty())
        {
            showMessage("Error", "Message cannot be empty.");
            return;
        }

        QJsonObject body;
        body["receiverId"] = otherUserId;
        body["content"] = messageText;

        if (responseOk(api.post("/chat/messages", body)))
        {
            input->clear();
            loadMessages();
        } });

    chatRefreshTimer = new QTimer(this);
    chatRefreshTimer->setInterval(5000);

    connect(chatRefreshTimer, &QTimer::timeout, this, [=]()
            {
    if (thisPageToken != pageToken)
        return;

    loadMessages(); });

    chatRefreshTimer->start();
}
