#pragma once
#include <QString>
#include <QVector>

// Abstract base class: shows abstraction and polymorphism.
class Displayable
{
public:
    virtual QString displayText() const = 0;
    virtual ~Displayable() {}
};

class User
{
private:
    QString id;
    QString username;
    QString fullName;
    QString department;
    QString semester;
    QString bio;
    QString skills;

public:
    User() {}

    User(const QString& idValue, const QString& usernameValue, const QString& fullNameValue)
    {
        id = idValue;
        username = usernameValue;
        fullName = fullNameValue;
    }

    void setId(const QString& value) { id = value; }
    void setUsername(const QString& value) { username = value; }
    void setFullName(const QString& value) { fullName = value; }
    void setDepartment(const QString& value) { department = value; }
    void setSemester(const QString& value) { semester = value; }
    void setBio(const QString& value) { bio = value; }
    void setSkills(const QString& value) { skills = value; }

    QString getId() const { return id; }
    QString getUsername() const { return username; }
    QString getFullName() const { return fullName; }
    QString getDepartment() const { return department; }
    QString getSemester() const { return semester; }
    QString getBio() const { return bio; }
    QString getSkills() const { return skills; }

    virtual QString getRole() const { return "User"; }
    virtual ~User() {}
};

// Inheritance: StudentUser is a specialized form of User.
class StudentUser : public User
{
private:
    QString studentRole;

public:
    StudentUser() : User() { studentRole = "Student"; }
    QString getRole() const override { return studentRole; }
};

// Inheritance: AdminUser is another specialized form of User.
class AdminUser : public User
{
private:
    QString adminRole;

public:
    AdminUser() : User() { adminRole = "Admin"; }
    QString getRole() const override { return adminRole; }
};

class CommentModel
{
private:
    QString authorName;
    QString content;

public:
    CommentModel() {}
    CommentModel(const QString& author, const QString& text)
    {
        authorName = author;
        content = text;
    }

    QString getAuthorName() const { return authorName; }
    QString getContent() const { return content; }
};

// Composition: PostModel contains multiple CommentModel objects.
class PostModel : public Displayable
{
private:
    QString id;
    QString authorName;
    QString content;
    int likesCount;
    QVector<CommentModel> comments;

public:
    PostModel()
    {
        likesCount = 0;
    }

    void setId(const QString& value) { id = value; }
    void setAuthorName(const QString& value) { authorName = value; }
    void setContent(const QString& value) { content = value; }
    void setLikesCount(int value) { likesCount = value; }
    void addComment(const CommentModel& comment) { comments.push_back(comment); }

    QString getId() const { return id; }
    QString getAuthorName() const { return authorName; }
    QString getContent() const { return content; }
    int getLikesCount() const { return likesCount; }
    QVector<CommentModel> getComments() const { return comments; }

    QString displayText() const override
    {
        return authorName + ": " + content;
    }
};

class StudyMaterialModel : public Displayable
{
private:
    QString title;
    QString subject;
    QString link;

public:
    StudyMaterialModel() {}
    StudyMaterialModel(const QString& t, const QString& s, const QString& l)
    {
        title = t;
        subject = s;
        link = l;
    }

    QString displayText() const override
    {
        return title + " (" + subject + ")";
    }
};

class MessageModel : public Displayable
{
private:
    QString senderId;
    QString receiverId;
    QString content;

public:
    MessageModel() {}
    MessageModel(const QString& sender, const QString& receiver, const QString& text)
    {
        senderId = sender;
        receiverId = receiver;
        content = text;
    }

    QString displayText() const override
    {
        return content;
    }
};
