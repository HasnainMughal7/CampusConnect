#pragma once

#include <QMainWindow>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>

#include "ApiService.h"

class QWidget;
class QLineEdit;
class QTextEdit;
class QVBoxLayout;
class QHBoxLayout;
class QPushButton;
class QTimer;
class QLayout;

class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    ApiService api;
    QString currentUserId;
    QString currentUsername;
    QString currentFullName;
    QWidget *contentArea;

    QTimer *chatRefreshTimer;
    QTimer *notificationRefreshTimer;
    QTimer *notificationPageTimer;
    QPushButton *notificationsButton;
    bool isNotificationsPageOpen;
    bool isChatScreenOpen;
    QString activeChatUserId;
    int pageToken;

    void showLoginPage();
    void showSignupPage();
    void showAppShell();

    void showHomePage();
    void showFriendsPage();
    void showStudyPage();
    void showChatPage();
    void showChatWith(const QString &otherUserId, const QString &otherName);
    void showNotificationsPage();
    void showProfilePage();

    void clearContentArea();
    void clearLayout(QLayout *layout);
    void showMessage(const QString &title, const QString &message);
    bool responseOk(const QJsonObject &response);

    QWidget *createCard();
    QPushButton *createNavButton(const QString &text);
    QLineEdit *createLineEdit(const QString &placeholder, bool password = false);
    QTextEdit *createTextEdit(const QString &placeholder);
    void addTitle(QVBoxLayout *layout, const QString &text);

    void showCommentsDialog(const QString &postId);
    void showAnswersDialog(const QString &questionId);
    void showStudyBuddyDialog(const QString &receiverId, const QString &receiverName);

    void stopChatRefreshTimer();
    void stopNotificationRefreshTimer();
    void stopNotificationPageTimer();
    void startNotificationRefreshTimer();
    void updateNotificationBadge(bool refreshPageIfOpen = false);

public:
    explicit MainWindow(QWidget *parent = nullptr);
};
