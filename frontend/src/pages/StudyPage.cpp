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

    // Materials tab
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
    QWidget* materialList = new QWidget();
    QVBoxLayout* materialListLayout = new QVBoxLayout(materialList);
    QJsonObject materialRes = api.get("/study/materials");
    if (responseOk(materialRes)) {
        QJsonArray materials = materialRes.value("materials").toArray();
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

    // Questions tab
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
    QWidget* qList = new QWidget();
    QVBoxLayout* qListLayout = new QVBoxLayout(qList);
    QJsonObject qRes = api.get("/study/questions");
    if (responseOk(qRes)) {
        QJsonArray questions = qRes.value("questions").toArray();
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

    // Study buddy tab
    QWidget* buddyTab = new QWidget();
    QVBoxLayout* buddyLayout = new QVBoxLayout(buddyTab);
    QLabel* info = new QLabel("To send a study buddy request, go to Friends > Search Users > Study Buddy.");
    info->setObjectName("muted");
    buddyLayout->addWidget(info);

    QScrollArea* buddyScroll = new QScrollArea();
    buddyScroll->setWidgetResizable(true);
    QWidget* buddyList = new QWidget();
    QVBoxLayout* buddyListLayout = new QVBoxLayout(buddyList);
    QJsonObject buddyRes = api.get("/study/buddy/requests");
    if (responseOk(buddyRes)) {
        addTitle(buddyListLayout, "Received Requests");
        QJsonArray received = buddyRes.value("received").toArray();
        for (const QJsonValue& value : received) {
            QJsonObject req = value.toObject();
            QJsonObject sender = req.value("sender").toObject();
            QString requestId = req.value("id").toString();
            QString status = req.value("status").toString();
            QWidget* card = createCard();
            QVBoxLayout* cardLayout = new QVBoxLayout(card);
            QLabel* head = new QLabel(sender.value("full_name").toString() + " wants to study " + req.value("subject").toString());
            head->setObjectName("sectionTitle");
            QLabel* detail = new QLabel("Topic: " + req.value("topic").toString() + "\nPreferred Time: " + req.value("preferred_time").toString() + "\nMessage: " + req.value("message").toString() + "\nStatus: " + status);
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
            buddyListLayout->addWidget(card);
        }

        addTitle(buddyListLayout, "Sent Requests");
        QJsonArray sent = buddyRes.value("sent").toArray();
        for (const QJsonValue& value : sent) {
            QJsonObject req = value.toObject();
            QJsonObject receiver = req.value("receiver").toObject();
            QWidget* card = createCard();
            QVBoxLayout* cardLayout = new QVBoxLayout(card);
            QLabel* text = new QLabel("To " + receiver.value("full_name").toString() + " • " + req.value("subject").toString() + " • " + req.value("status").toString());
            cardLayout->addWidget(text);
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
    QWidget* list = new QWidget();
    QVBoxLayout* listLayout = new QVBoxLayout(list);

    QJsonObject response = api.get("/study/questions/" + questionId + "/answers");
    if (responseOk(response)) {
        QJsonArray answers = response.value("answers").toArray();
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
