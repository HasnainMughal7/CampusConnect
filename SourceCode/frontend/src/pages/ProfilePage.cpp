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

void MainWindow::showProfilePage()
{
    clearContentArea();
    QVBoxLayout* layout = new QVBoxLayout(contentArea);
    addTitle(layout, "Profile");

    QJsonObject response = api.get("/me");
    if (!responseOk(response))
        return;

    QJsonObject user = response.value("user").toObject();

    QLineEdit* fullName = createLineEdit("Full name");
    QLineEdit* department = createLineEdit("Department");
    QLineEdit* semester = createLineEdit("Semester");
    QLineEdit* skills = createLineEdit("Skills e.g. C++, Web Dev, UI Design");
    QTextEdit* bio = createTextEdit("Bio");

    fullName->setText(user.value("full_name").toString());
    department->setText(user.value("department").toString());
    semester->setText(user.value("semester").toString());
    skills->setText(user.value("skills").toString());
    bio->setPlainText(user.value("bio").toString());

    QPushButton* save = new QPushButton("Save Profile");
    QPushButton* deleteAccount = new QPushButton("Delete Account");
    deleteAccount->setObjectName("dangerButton");

    QWidget* card = createCard();
    QVBoxLayout* cardLayout = new QVBoxLayout(card);
    cardLayout->addWidget(new QLabel("Username: @" + user.value("username").toString()));
    cardLayout->addWidget(fullName);
    cardLayout->addWidget(department);
    cardLayout->addWidget(semester);
    cardLayout->addWidget(skills);
    cardLayout->addWidget(bio);
    cardLayout->addWidget(save);
    cardLayout->addWidget(deleteAccount);

    layout->addWidget(card);
    layout->addStretch();

    connect(save, &QPushButton::clicked, this, [=]() {
        QJsonObject body;
        body["fullName"] = fullName->text();
        body["department"] = department->text();
        body["semester"] = semester->text();
        body["skills"] = skills->text();
        body["bio"] = bio->toPlainText();
        QJsonObject res = api.put("/profile", body);
        if (responseOk(res)) {
            currentFullName = fullName->text();
            showMessage("Profile", "Profile updated.");
        }
    });

    connect(deleteAccount, &QPushButton::clicked, this, [=]() {
        QMessageBox::StandardButton confirm = QMessageBox::question(
            this,
            "Delete Account",
            "Are you sure you want to delete your account? This action cannot be undone."
        );

        if (confirm != QMessageBox::Yes)
            return;

        QJsonObject res = api.del("/account");
        if (responseOk(res)) {
            api.setAuthToken("");
            currentUserId.clear();
            currentUsername.clear();
            currentFullName.clear();
            showMessage("Account", "Your account has been deleted.");
            showLoginPage();
        }
    });
}
