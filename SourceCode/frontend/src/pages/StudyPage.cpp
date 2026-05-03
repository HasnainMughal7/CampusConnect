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

void MainWindow::showStudyPage()
{
    clearContentArea();
    QVBoxLayout* layout = new QVBoxLayout(contentArea);
    addTitle(layout, "Study Section");

    QTabWidget* tabs = new QTabWidget();

    QWidget* materialsTab = new QWidget();
    QVBoxLayout* materialsLayout = new QVBoxLayout(materialsTab);
    QLineEdit* titleInput = createLineEdit("Material title");
    QLineEdit* subjectInput = createLineEdit("Subject");
    QLineEdit* linkInput = createLineEdit("Link / file path / drive link");
    QTextEdit* descInput = createTextEdit("Short description");
    QPushButton* addMaterial = new QPushButton("Add Material");
    materialsLayout->addWidget(titleInput);
    materialsLayout->addWidget(subjectInput);
    materialsLayout->addWidget(linkInput);
    materialsLayout->addWidget(descInput);
    materialsLayout->addWidget(addMaterial);

    QScrollArea* materialScroll = new QScrollArea();
    materialScroll->setWidgetResizable(true);
    materialScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget* materialList = new QWidget();
    QVBoxLayout* materialListLayout = new QVBoxLayout(materialList);
    QJsonObject materialRes = api.get("/study/materials");
    if (responseOk(materialRes)) {
        QJsonArray materials = materialRes.value("materials").toArray();
        if (materials.isEmpty()) {
            QLabel* empty = new QLabel("No study materials yet. Add the first one.");
            empty->setObjectName("muted");
            materialListLayout->addWidget(empty);
        }
        for (const QJsonValue& value : materials) {
            QJsonObject material = value.toObject();
            QJsonObject author = material.value("author").toObject();
            QWidget* card = createCard();
            QVBoxLayout* cardLayout = new QVBoxLayout(card);
            QLabel* head = new QLabel(material.value("title").toString() + "  • " + material.value("subject").toString());
            head->setObjectName("sectionTitle");
            QLabel* desc = new QLabel(material.value("description").toString());
            desc->setWordWrap(true);
            QLabel* link = new QLabel("Link: " + material.value("material_link").toString());
            link->setObjectName("muted");
            QLabel* by = new QLabel("By " + author.value("full_name").toString(author.value("username").toString()));
            by->setObjectName("muted");
            cardLayout->addWidget(head);
            cardLayout->addWidget(desc);
            cardLayout->addWidget(link);
            cardLayout->addWidget(by);
            materialListLayout->addWidget(card);
        }
    }
    materialListLayout->addStretch();
    materialScroll->setWidget(materialList);
    materialsLayout->addWidget(materialScroll, 1);

    connect(addMaterial, &QPushButton::clicked, this, [=]() {
        QJsonObject body;
        body["title"] = titleInput->text();
        body["subject"] = subjectInput->text();
        body["materialLink"] = linkInput->text();
        body["description"] = descInput->toPlainText();
        if (responseOk(api.post("/study/materials", body)))
            showStudyPage();
    });

    QWidget* questionsTab = new QWidget();
    QVBoxLayout* qLayout = new QVBoxLayout(questionsTab);
    QLineEdit* qSubject = createLineEdit("Subject");
    QTextEdit* qText = createTextEdit("Ask a study question");
    QPushButton* askButton = new QPushButton("Post Question");
    qLayout->addWidget(qSubject);
    qLayout->addWidget(qText);
    qLayout->addWidget(askButton);

    QScrollArea* qScroll = new QScrollArea();
    qScroll->setWidgetResizable(true);
    qScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget* qList = new QWidget();
    QVBoxLayout* qListLayout = new QVBoxLayout(qList);
    QJsonObject qRes = api.get("/study/questions");
    if (responseOk(qRes)) {
        QJsonArray questions = qRes.value("questions").toArray();
        if (questions.isEmpty()) {
            QLabel* empty = new QLabel("No questions yet. Ask something from your course.");
            empty->setObjectName("muted");
            qListLayout->addWidget(empty);
        }
        for (const QJsonValue& value : questions) {
            QJsonObject question = value.toObject();
            QJsonObject author = question.value("author").toObject();
            QString questionId = question.value("id").toString();
            QWidget* card = createCard();
            QVBoxLayout* cardLayout = new QVBoxLayout(card);
            QLabel* head = new QLabel(question.value("subject").toString() + " question");
            head->setObjectName("sectionTitle");
            QLabel* text = new QLabel(question.value("question").toString());
            text->setWordWrap(true);
            QLabel* by = new QLabel("By " + author.value("full_name").toString(author.value("username").toString()) + QString(" • %1 answers").arg(question.value("answers_count").toInt()));
            by->setObjectName("muted");
            QPushButton* answers = new QPushButton("View / Add Answers");
            answers->setObjectName("secondaryButton");
            cardLayout->addWidget(head);
            cardLayout->addWidget(text);
            cardLayout->addWidget(by);
            cardLayout->addWidget(answers);
            qListLayout->addWidget(card);

            connect(answers, &QPushButton::clicked, this, [=]() {
                showAnswersDialog(questionId);
            });
        }
    }
    qListLayout->addStretch();
    qScroll->setWidget(qList);
    qLayout->addWidget(qScroll, 1);

    connect(askButton, &QPushButton::clicked, this, [=]() {
        QJsonObject body;
        body["subject"] = qSubject->text();
        body["question"] = qText->toPlainText();
        if (responseOk(api.post("/study/questions", body)))
            showStudyPage();
    });

    QWidget* buddyTab = new QWidget();
    QVBoxLayout* buddyLayout = new QVBoxLayout(buddyTab);
    QLabel* info = new QLabel("To send a study buddy request, go to Friends > Search Users > Study Buddy. Accepted buddies can open chat and send a study plan.");
    info->setObjectName("muted");
    buddyLayout->addWidget(info);

    QScrollArea* buddyScroll = new QScrollArea();
    buddyScroll->setWidgetResizable(true);
    buddyScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget* buddyList = new QWidget();
    QVBoxLayout* buddyListLayout = new QVBoxLayout(buddyList);
    QJsonObject buddyRes = api.get("/study/buddy/requests");

    auto addAcceptedActions = [=](QVBoxLayout* cardLayout, const QString& partnerId, const QString& partnerName, const QString& subject, const QString& topic, const QString& preferredTime) {
        QHBoxLayout* actions = new QHBoxLayout();
        QPushButton* openChat = new QPushButton("Open Study Chat");
        QPushButton* sendPlan = new QPushButton("Send Study Plan");
        openChat->setObjectName("secondaryButton");
        sendPlan->setObjectName("successButton");
        actions->addWidget(openChat);
        actions->addWidget(sendPlan);
        actions->addStretch();
        cardLayout->addLayout(actions);

        connect(openChat, &QPushButton::clicked, this, [=]() {
            showChatWith(partnerId, partnerName);
        });

        connect(sendPlan, &QPushButton::clicked, this, [=]() {
            bool ok = false;
            QString defaultPlan = QString("Study Plan:\nSubject: %1\nTopic: %2\nPreferred Time: %3\nGoal: Practice this topic together\nTasks:\n1. Revise concepts\n2. Solve examples\n3. Discuss doubts")
                .arg(subject)
                .arg(topic)
                .arg(preferredTime.isEmpty() ? "Not decided" : preferredTime);

            QString plan = QInputDialog::getMultiLineText(this, "Send Study Plan", "Plan message:", defaultPlan, &ok);
            if (!ok || plan.trimmed().isEmpty())
                return;

            QJsonObject body;
            body["receiverId"] = partnerId;
            body["content"] = plan;

            if (responseOk(api.post("/chat/messages", body)))
                showMessage("Study Buddy", "Study plan sent in chat.");
        });
    };

    if (responseOk(buddyRes)) {
        addTitle(buddyListLayout, "Received Requests");
        QJsonArray received = buddyRes.value("received").toArray();
        if (received.isEmpty()) {
            QLabel* empty = new QLabel("No received study buddy requests.");
            empty->setObjectName("muted");
            buddyListLayout->addWidget(empty);
        }
        for (const QJsonValue& value : received) {
            QJsonObject req = value.toObject();
            QJsonObject sender = req.value("sender").toObject();
            QString requestId = req.value("id").toString();
            QString status = req.value("status").toString();
            QString senderId = sender.value("id").toString();
            QString senderName = sender.value("full_name").toString(sender.value("username").toString()) + " (@" + sender.value("username").toString() + ")";
            QString subject = req.value("subject").toString();
            QString topic = req.value("topic").toString();
            QString preferredTime = req.value("preferred_time").toString();

            QWidget* card = createCard();
            QVBoxLayout* cardLayout = new QVBoxLayout(card);
            QLabel* head = new QLabel(senderName + " wants to study " + subject);
            head->setObjectName("sectionTitle");
            QLabel* detail = new QLabel("Topic: " + topic + "\nPreferred Time: " + preferredTime + "\nMessage: " + req.value("message").toString() + "\nStatus: " + status);
            detail->setWordWrap(true);
            cardLayout->addWidget(head);
            cardLayout->addWidget(detail);

            if (status == "pending") {
                QHBoxLayout* buttons = new QHBoxLayout();
                QPushButton* accept = new QPushButton("Accept");
                QPushButton* reject = new QPushButton("Reject");
                accept->setObjectName("successButton");
                reject->setObjectName("dangerButton");
                buttons->addWidget(accept);
                buttons->addWidget(reject);
                buttons->addStretch();
                cardLayout->addLayout(buttons);

                connect(accept, &QPushButton::clicked, this, [=]() {
                    QJsonObject body;
                    body["requestId"] = requestId;
                    body["status"] = "accepted";
                    if (responseOk(api.post("/study/buddy/respond", body)))
                        showStudyPage();
                });
                connect(reject, &QPushButton::clicked, this, [=]() {
                    QJsonObject body;
                    body["requestId"] = requestId;
                    body["status"] = "rejected";
                    if (responseOk(api.post("/study/buddy/respond", body)))
                        showStudyPage();
                });
            }

            if (status == "accepted")
                addAcceptedActions(cardLayout, senderId, senderName, subject, topic, preferredTime);

            buddyListLayout->addWidget(card);
        }

        addTitle(buddyListLayout, "Sent Requests");
        QJsonArray sent = buddyRes.value("sent").toArray();
        if (sent.isEmpty()) {
            QLabel* empty = new QLabel("No sent study buddy requests.");
            empty->setObjectName("muted");
            buddyListLayout->addWidget(empty);
        }
        for (const QJsonValue& value : sent) {
            QJsonObject req = value.toObject();
            QJsonObject receiver = req.value("receiver").toObject();
            QString receiverId = receiver.value("id").toString();
            QString receiverName = receiver.value("full_name").toString(receiver.value("username").toString()) + " (@" + receiver.value("username").toString() + ")";
            QString status = req.value("status").toString();
            QString subject = req.value("subject").toString();
            QString topic = req.value("topic").toString();
            QString preferredTime = req.value("preferred_time").toString();

            QWidget* card = createCard();
            QVBoxLayout* cardLayout = new QVBoxLayout(card);
            QLabel* text = new QLabel("To " + receiverName + " • " + subject + " • Status: " + status);
            text->setWordWrap(true);
            cardLayout->addWidget(text);

            if (status == "accepted")
                addAcceptedActions(cardLayout, receiverId, receiverName, subject, topic, preferredTime);

            buddyListLayout->addWidget(card);
        }
    }
    buddyListLayout->addStretch();
    buddyScroll->setWidget(buddyList);
    buddyLayout->addWidget(buddyScroll, 1);

    tabs->addTab(materialsTab, "Materials");
    tabs->addTab(questionsTab, "Questions & Answers");
    tabs->addTab(buddyTab, "Study Buddy");

    layout->addWidget(tabs, 1);
}

void MainWindow::showAnswersDialog(const QString& questionId)
{
    QDialog dialog(this);
    dialog.setWindowTitle("Study Answers");
    dialog.resize(560, 520);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QScrollArea* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget* list = new QWidget();
    QVBoxLayout* listLayout = new QVBoxLayout(list);

    QJsonObject response = api.get("/study/questions/" + questionId + "/answers");
    if (responseOk(response)) {
        QJsonArray answers = response.value("answers").toArray();
        if (answers.isEmpty()) {
            QLabel* empty = new QLabel("No answers yet.");
            empty->setObjectName("muted");
            listLayout->addWidget(empty);
        }
        for (const QJsonValue& value : answers) {
            QJsonObject answer = value.toObject();
            QJsonObject author = answer.value("author").toObject();
            QWidget* card = createCard();
            QVBoxLayout* cardLayout = new QVBoxLayout(card);
            QLabel* name = new QLabel(author.value("full_name").toString(author.value("username").toString()));
            name->setObjectName("sectionTitle");
            QLabel* text = new QLabel(answer.value("answer").toString());
            text->setWordWrap(true);
            cardLayout->addWidget(name);
            cardLayout->addWidget(text);
            listLayout->addWidget(card);
        }
    }

    listLayout->addStretch();
    scroll->setWidget(list);

    QTextEdit* answerInput = createTextEdit("Write your answer...");
    QPushButton* addAnswer = new QPushButton("Add Answer");

    layout->addWidget(scroll, 1);
    layout->addWidget(answerInput);
    layout->addWidget(addAnswer);

    connect(addAnswer, &QPushButton::clicked, &dialog, [&]() {
        QJsonObject body;
        body["answer"] = answerInput->toPlainText();
        if (responseOk(api.post("/study/questions/" + questionId + "/answers", body))) {
            dialog.accept();
            showStudyPage();
        }
    });

    dialog.exec();
}
