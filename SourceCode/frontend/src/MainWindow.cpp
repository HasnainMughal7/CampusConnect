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

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    contentArea = nullptr;

    chatRefreshTimer = nullptr;
    notificationRefreshTimer = nullptr;
    notificationPageTimer = nullptr;
    notificationsButton = nullptr;

    isChatScreenOpen = false;
    isNotificationsPageOpen = false;

    activeChatUserId = "";
    pageToken = 0;

    setWindowTitle("Campus Connect");
    showLoginPage();
}

void MainWindow::showMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}

bool MainWindow::responseOk(const QJsonObject &response)
{
    if (response.value("success").toBool())
        return true;

    QString error = response.value("error").toString("Something went wrong");
    showMessage("Error", error);
    return false;
}

QLineEdit *MainWindow::createLineEdit(const QString &placeholder, bool password)
{
    QLineEdit *input = new QLineEdit();
    input->setPlaceholderText(placeholder);
    input->setMinimumHeight(38);
    if (password)
        input->setEchoMode(QLineEdit::Password);
    return input;
}

QTextEdit *MainWindow::createTextEdit(const QString &placeholder)
{
    QTextEdit *input = new QTextEdit();
    input->setPlaceholderText(placeholder);
    input->setMinimumHeight(80);
    return input;
}

QWidget *MainWindow::createCard()
{
    QFrame *card = new QFrame();
    card->setObjectName("card");
    card->setFrameShape(QFrame::StyledPanel);
    return card;
}

QPushButton *MainWindow::createNavButton(const QString &text)
{
    QPushButton *button = new QPushButton(text);
    button->setMinimumHeight(42);
    button->setObjectName("secondaryButton");
    return button;
}

void MainWindow::addTitle(QVBoxLayout *layout, const QString &text)
{
    QLabel *title = new QLabel(text);
    title->setObjectName("sectionTitle");
    layout->addWidget(title);
}

void MainWindow::clearLayout(QLayout *layout)
{
    if (layout == nullptr)
        return;

    QLayoutItem *item;

    while ((item = layout->takeAt(0)) != nullptr)
    {
        if (item->layout())
        {
            clearLayout(item->layout());
            delete item->layout();
        }

        if (item->widget())
        {
            item->widget()->hide();
            item->widget()->setParent(nullptr);
            item->widget()->deleteLater();
        }

        delete item;
    }
}

void MainWindow::stopChatRefreshTimer()
{
    isChatScreenOpen = false;
    activeChatUserId.clear();

    if (chatRefreshTimer != nullptr)
    {
        chatRefreshTimer->stop();
        disconnect(chatRefreshTimer, nullptr, nullptr, nullptr);
        chatRefreshTimer->deleteLater();
        chatRefreshTimer = nullptr;
    }
}

void MainWindow::stopNotificationRefreshTimer()
{
    if (notificationRefreshTimer != nullptr)
    {
        notificationRefreshTimer->stop();
        disconnect(notificationRefreshTimer, nullptr, nullptr, nullptr);
        notificationRefreshTimer->deleteLater();
        notificationRefreshTimer = nullptr;
    }
}

void MainWindow::stopNotificationPageTimer()
{
    if (notificationPageTimer != nullptr)
    {
        notificationPageTimer->stop();
        disconnect(notificationPageTimer, nullptr, nullptr, nullptr);
        notificationPageTimer->deleteLater();
        notificationPageTimer = nullptr;
    }
}

void MainWindow::updateNotificationBadge(bool refreshPageIfOpen)
{
    Q_UNUSED(refreshPageIfOpen);

    if (notificationsButton == nullptr)
        return;

    QJsonObject response = api.get("/notifications");

    if (!response.value("success").toBool())
        return;

    QJsonArray notifications = response.value("notifications").toArray();
    int count = notifications.size();

    if (count > 0)
        notificationsButton->setText(QString("🔴 Notifications (%1)").arg(count));
    else
        notificationsButton->setText("Notifications");
}

void MainWindow::startNotificationRefreshTimer()
{
    stopNotificationRefreshTimer();

    notificationRefreshTimer = new QTimer(this);
    notificationRefreshTimer->setInterval(5000);

    connect(notificationRefreshTimer, &QTimer::timeout, this, [=]()
            { updateNotificationBadge(false); });

    notificationRefreshTimer->start();
    updateNotificationBadge(false);
}

void MainWindow::clearContentArea()
{
    pageToken++;

    stopChatRefreshTimer();
    stopNotificationPageTimer();

    isChatScreenOpen = false;
    isNotificationsPageOpen = false;

    if (contentArea == nullptr)
        return;

    QLayout *layout = contentArea->layout();

    if (layout == nullptr)
        return;

    clearLayout(layout);
    delete layout;
}

void MainWindow::showAppShell()
{
    QWidget *rootPage = new QWidget();
    QHBoxLayout *root = new QHBoxLayout(rootPage);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(12);

    QWidget *sidebar = createCard();
    sidebar->setFixedWidth(210);
    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(16, 16, 16, 16);
    sideLayout->setSpacing(10);

    QLabel *logo = new QLabel("Campus\nConnect");
    logo->setObjectName("title");
    QLabel *userLabel = new QLabel("@" + currentUsername);
    userLabel->setObjectName("muted");

    QPushButton *home = createNavButton("Home Feed");
    QPushButton *friends = createNavButton("Friends");
    QPushButton *study = createNavButton("Study Section");
    QPushButton *chat = createNavButton("Chat");
    notificationsButton = createNavButton("Notifications");
    QPushButton *profile = createNavButton("Profile");
    QPushButton *logout = createNavButton("Logout");
    logout->setObjectName("dangerButton");

    sideLayout->addWidget(logo);
    sideLayout->addWidget(userLabel);
    sideLayout->addSpacing(16);
    sideLayout->addWidget(home);
    sideLayout->addWidget(friends);
    sideLayout->addWidget(study);
    sideLayout->addWidget(chat);
    sideLayout->addWidget(notificationsButton);
    sideLayout->addWidget(profile);
    sideLayout->addStretch();
    sideLayout->addWidget(logout);

    contentArea = new QWidget();
    contentArea->setObjectName("contentArea");

    root->addWidget(sidebar);
    root->addWidget(contentArea, 1);

    connect(home, &QPushButton::clicked, this, [=]()
            { showHomePage(); });
    connect(friends, &QPushButton::clicked, this, [=]()
            { showFriendsPage(); });
    connect(study, &QPushButton::clicked, this, [=]()
            { showStudyPage(); });
    connect(chat, &QPushButton::clicked, this, [=]()
            { showChatPage(); });
    connect(notificationsButton, &QPushButton::clicked, this, [=]()
            { showNotificationsPage(); });
    connect(profile, &QPushButton::clicked, this, [=]()
            { showProfilePage(); });

    connect(logout, &QPushButton::clicked, this, [=]()
            {
        stopChatRefreshTimer();
        stopNotificationRefreshTimer();
        notificationsButton = nullptr;
        isNotificationsPageOpen = false;
        isChatScreenOpen = false;

        api.setAuthToken("");
        currentUserId.clear();
        currentUsername.clear();
        currentFullName.clear();
        showLoginPage(); });

    setCentralWidget(rootPage);
    startNotificationRefreshTimer();
    showHomePage();
}
