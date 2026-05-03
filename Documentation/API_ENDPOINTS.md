# API Endpoints

Base URL for local development:

```text
http://localhost:5000
```

## Auth and Profile
- `POST /auth/signup`
- `POST /auth/login`
- `POST /auth/logout`
- `GET /me`
- `PUT /profile`
- `DELETE /account`

## Users and Friends
- `GET /users/search?q=keyword`
- `POST /friends/request`
- `POST /friends/respond`
- `GET /friends`
- `GET /friends/requests`
- `DELETE /friends/:friendId`

## Posts
- `POST /posts`
- `GET /posts/feed`
- `PUT /posts/:id`
- `DELETE /posts/:id`
- `POST /posts/:id/like`
- `GET /posts/:id/comments`
- `POST /posts/:id/comments`

## Study Section
- `POST /study/materials`
- `GET /study/materials`
- `POST /study/questions`
- `GET /study/questions`
- `POST /study/questions/:id/answers`
- `GET /study/questions/:id/answers`
- `POST /study/buddy/request`
- `POST /study/buddy/respond`
- `GET /study/buddy/requests`

## Chat and Notifications
- `GET /chat/messages/:otherUserId`
- `POST /chat/messages`
- `GET /notifications`
- `POST /notifications/:id/read`
