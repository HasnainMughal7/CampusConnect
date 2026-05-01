// Feed, posts, likes, and comments UI will be added here.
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

void MainWindow::showHomePage()
{
    clearContentArea();
    QVBoxLayout *layout = new QVBoxLayout(contentArea);
    layout->setSpacing(12);

    addTitle(layout, "Home Feed");

    QWidget *createPostCard = createCard();
    QVBoxLayout *createLayout = new QVBoxLayout(createPostCard);
    QTextEdit *postInput = createTextEdit("What's happening on campus?");
    QPushButton *createButton = new QPushButton("Create Post");
    createLayout->addWidget(postInput);
    createLayout->addWidget(createButton);
    layout->addWidget(createPostCard);

    connect(createButton, &QPushButton::clicked, this, [=]()
            {
        QJsonObject body;
        body["content"] = postInput->toPlainText();
        QJsonObject response = api.post("/posts", body);
        if (responseOk(response))
            showHomePage(); });

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    QWidget *feedWidget = new QWidget();
    QVBoxLayout *feedLayout = new QVBoxLayout(feedWidget);
    feedLayout->setSpacing(10);

    QJsonObject response = api.get("/posts/feed");
    if (responseOk(response))
    {
        QJsonArray posts = response.value("posts").toArray();
        if (posts.isEmpty())
        {
            QLabel *empty = new QLabel("No posts yet. Create the first post!");
            empty->setObjectName("muted");
            feedLayout->addWidget(empty);
        }

        for (const QJsonValue &value : posts)
        {
            QJsonObject post = value.toObject();
            QJsonObject author = post.value("author").toObject();
            QString postId = post.value("id").toString();
            QString authorId = post.value("author_id").toString();
            QString authorName = author.value("full_name").toString(author.value("username").toString());
            QString content = post.value("content").toString();
            int likes = post.value("likes_count").toInt();
            int comments = post.value("comments_count").toInt();
            bool isFriendPost = post.value("is_friend_post").toBool();
            bool likedByMe = post.value("liked_by_me").toBool();

            QWidget *card = createCard();
            QVBoxLayout *cardLayout = new QVBoxLayout(card);

            QLabel *header = new QLabel(authorName + (isFriendPost ? "  • Friend" : "  • Explore"));
            header->setObjectName("sectionTitle");
            QLabel *body = new QLabel(content);
            body->setWordWrap(true);
            QLabel *stats = new QLabel(QString("%1 likes • %2 comments").arg(likes).arg(comments));
            stats->setObjectName("muted");

            QHBoxLayout *actions = new QHBoxLayout();
            QPushButton *likeButton = new QPushButton(likedByMe ? "Unlike" : "Like");
            QPushButton *commentButton = new QPushButton("Comments");
            likeButton->setObjectName("secondaryButton");
            commentButton->setObjectName("secondaryButton");

            actions->addWidget(likeButton);
            actions->addWidget(commentButton);

            if (authorId == currentUserId)
            {
                QPushButton *editButton = new QPushButton("Edit");
                QPushButton *deleteButton = new QPushButton("Delete");
                editButton->setObjectName("secondaryButton");
                deleteButton->setObjectName("dangerButton");
                actions->addWidget(editButton);
                actions->addWidget(deleteButton);

                connect(editButton, &QPushButton::clicked, this, [=]()
                        {
                    bool ok = false;
                    QString newContent = QInputDialog::getMultiLineText(this, "Edit Post", "Post content:", content, &ok);
                    if (!ok)
                        return;
                    QJsonObject body;
                    body["content"] = newContent;
                    QJsonObject res = api.put("/posts/" + postId, body);
                    if (responseOk(res))
                        showHomePage(); });

                connect(deleteButton, &QPushButton::clicked, this, [=]()
                        {
                    QJsonObject res = api.del("/posts/" + postId);
                    if (responseOk(res))
                        showHomePage(); });
            }

            actions->addStretch();

            connect(likeButton, &QPushButton::clicked, this, [=]()
                    {
                QJsonObject res = api.post("/posts/" + postId + "/like", QJsonObject());
                if (responseOk(res))
                    showHomePage(); });

            connect(commentButton, &QPushButton::clicked, this, [=]()
                    { showCommentsDialog(postId); });

            cardLayout->addWidget(header);
            cardLayout->addWidget(body);
            cardLayout->addWidget(stats);
            cardLayout->addLayout(actions);
            feedLayout->addWidget(card);
        }
    }

    feedLayout->addStretch();
    scroll->setWidget(feedWidget);
    layout->addWidget(scroll, 1);
}

void MainWindow::showCommentsDialog(const QString &postId)
{
    QDialog dialog(this);
    dialog.setWindowTitle("Comments");
    dialog.resize(520, 520);
    QVBoxLayout *layout = new QVBoxLayout(&dialog);

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    QWidget *listWidget = new QWidget();
    QVBoxLayout *listLayout = new QVBoxLayout(listWidget);

    QJsonObject response = api.get("/posts/" + postId + "/comments");
    if (responseOk(response))
    {
        QJsonArray comments = response.value("comments").toArray();
        for (const QJsonValue &value : comments)
        {
            QJsonObject comment = value.toObject();
            QJsonObject author = comment.value("author").toObject();
            QWidget *card = createCard();
            QVBoxLayout *cardLayout = new QVBoxLayout(card);
            QLabel *name = new QLabel(author.value("full_name").toString(author.value("username").toString()));
            name->setObjectName("sectionTitle");
            QLabel *text = new QLabel(comment.value("content").toString());
            text->setWordWrap(true);
            cardLayout->addWidget(name);
            cardLayout->addWidget(text);
            listLayout->addWidget(card);
        }
    }

    listLayout->addStretch();
    scroll->setWidget(listWidget);

    QTextEdit *commentInput = createTextEdit("Write a comment...");
    QPushButton *addButton = new QPushButton("Add Comment");

    layout->addWidget(scroll, 1);
    layout->addWidget(commentInput);
    layout->addWidget(addButton);

    connect(addButton, &QPushButton::clicked, &dialog, [&]()
            {
        QJsonObject body;
        body["content"] = commentInput->toPlainText();
        QJsonObject res = api.post("/posts/" + postId + "/comments", body);
        if (responseOk(res)) {
            dialog.accept();
            showHomePage();
        } });

    dialog.exec();
}
