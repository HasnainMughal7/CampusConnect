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

void MainWindow::showLoginPage()
{
    stopChatRefreshTimer();
    stopNotificationRefreshTimer();
    notificationsButton = nullptr;
    isNotificationsPageOpen = false;
    isChatScreenOpen = false;

    QWidget* page = new QWidget();
    QHBoxLayout* root = new QHBoxLayout(page);

    QWidget* card = createCard();
    card->setFixedWidth(430);
    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setContentsMargins(28, 28, 28, 28);
    layout->setSpacing(14);

    QLabel* title = new QLabel("Campus Connect");
    title->setObjectName("title");
    QLabel* subtitle = new QLabel("University social network system");
    subtitle->setObjectName("muted");
    QLineEdit* username = createLineEdit("Username");
    QLineEdit* password = createLineEdit("Password", true);

    QPushButton* loginButton = new QPushButton("Login");
    QPushButton* signupButton = new QPushButton("Create New Account");
    signupButton->setObjectName("secondaryButton");

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(10);
    layout->addWidget(username);
    layout->addWidget(password);
    layout->addWidget(loginButton);
    layout->addWidget(signupButton);
    layout->addStretch();

    root->addStretch();
    root->addWidget(card);
    root->addStretch();

    connect(loginButton, &QPushButton::clicked, this, [=]() {
        QJsonObject body;
        body["username"] = username->text();
        body["password"] = password->text();

        QJsonObject response = api.post("/auth/login", body);
        if (!responseOk(response))
            return;

        QJsonObject user = response.value("user").toObject();
        currentUserId = user.value("id").toString();
        currentUsername = user.value("username").toString();
        currentFullName = user.value("full_name").toString();
        api.setAuthToken(response.value("token").toString());
        showAppShell();
    });

    connect(signupButton, &QPushButton::clicked, this, [=]() {
        showSignupPage();
    });

    setCentralWidget(page);
}

void MainWindow::showSignupPage()
{
    QWidget* page = new QWidget();
    QHBoxLayout* root = new QHBoxLayout(page);

    QWidget* card = createCard();
    card->setFixedWidth(470);
    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setContentsMargins(28, 28, 28, 28);
    layout->setSpacing(12);

    QLabel* title = new QLabel("Create Account");
    title->setObjectName("title");

    QLineEdit* fullName = createLineEdit("Full Name");
    QLineEdit* username = createLineEdit("Username");
    QLineEdit* password = createLineEdit("Password", true);
    QLineEdit* department = createLineEdit("Department e.g. CS");
    QLineEdit* semester = createLineEdit("Semester e.g. 2");

    QPushButton* signupButton = new QPushButton("Signup");
    QPushButton* backButton = new QPushButton("Back to Login");
    backButton->setObjectName("secondaryButton");

    layout->addWidget(title);
    layout->addWidget(fullName);
    layout->addWidget(username);
    layout->addWidget(password);
    layout->addWidget(department);
    layout->addWidget(semester);
    layout->addWidget(signupButton);
    layout->addWidget(backButton);
    layout->addStretch();

    root->addStretch();
    root->addWidget(card);
    root->addStretch();

    connect(signupButton, &QPushButton::clicked, this, [=]() {
        QJsonObject body;
        body["fullName"] = fullName->text();
        body["username"] = username->text();
        body["password"] = password->text();
        body["department"] = department->text();
        body["semester"] = semester->text();

        QJsonObject response = api.post("/auth/signup", body);
        if (!responseOk(response))
            return;

        QJsonObject user = response.value("user").toObject();
        currentUserId = user.value("id").toString();
        currentUsername = user.value("username").toString();
        currentFullName = user.value("full_name").toString();
        api.setAuthToken(response.value("token").toString());
        showAppShell();
    });

    connect(backButton, &QPushButton::clicked, this, [=]() {
        showLoginPage();
    });

    setCentralWidget(page);
}
