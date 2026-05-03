# OOP Concept Usage in Campus Connect

This document only mentions **where** each OOP concept is used in the project.

| OOP Concept | Where It Is Used |
|---|---|
| Classes and Objects | `User`, `StudentUser`, `AdminUser`, `PostModel`, `CommentModel`, `StudyMaterialModel`, `StudyQuestionModel`, `NotificationModel`, `ApiService`, and `MainWindow` |
| Encapsulation | Model classes in `frontend/src/Models.h` keep data members private/protected and expose public constructors/getters where needed. `ApiService` hides HTTP request logic behind `get`, `post`, `put`, and `del` methods. |
| Abstraction | UI pages call simple API methods such as `api.get()` and `api.post()` instead of directly handling raw network request details. |
| Inheritance | `StudentUser` and `AdminUser` inherit from `User` in `frontend/src/Models.h`. `MainWindow` inherits from `QMainWindow`. |
| Polymorphism | `User::getRole()` is virtual and overridden by `StudentUser::getRole()` and `AdminUser::getRole()` in `Models.h`. Qt signal-slot behavior also uses runtime dispatch through Qt classes. |
| Composition | `MainWindow` has an `ApiService` object. UI pages are composed of Qt widgets, layouts, cards, buttons, and input fields. |
| Association | A user can create posts, comments, messages, study materials, and friend/study-buddy requests. These relationships are represented in C++ models and backend tables. |
| Dynamic Memory / Pointers | Qt widgets are created dynamically using pointers such as `QWidget*`, `QPushButton*`, `QVBoxLayout*`, and are managed by Qt parent-child ownership. |
| Constructors | Used in model classes such as `User`, `StudentUser`, `AdminUser`, `PostModel`, and in `MainWindow`. |
| Exception/Error Handling Style | Backend returns JSON errors. Frontend checks `responseOk()` and displays error messages using `QMessageBox`. |
| Templates / Standard Containers | Qt container/data classes such as `QString`, `QJsonObject`, and `QJsonArray` are used for structured data handling. |
