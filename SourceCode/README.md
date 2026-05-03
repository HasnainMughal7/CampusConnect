# Campus Connect – University Social Network System

Campus Connect is a C++ OOP project with a Qt Widgets frontend, Node.js backend, and Supabase PostgreSQL database. It is designed as a university social network where students can connect, post, chat, share study material, and collaborate through study buddy requests.

## Main Features

1. Login, signup, profile creation, and delete account
2. Profile management with department, semester, bio, and skills
3. Friend request system: send, accept, reject, remove friend
4. Personalized home feed with friend-post priority and explore posts
5. Post creation, edit, delete
6. Like/unlike and comments
7. Study material sharing
8. Study questions and answers
9. Study buddy requests with accepted buddy actions
10. One-to-one chat with 5-second auto-refresh
11. In-app notifications with red badge and mark-read
12. User search

## Tech Stack

- Frontend: C++ with Qt Widgets
- Backend: Node.js with Express
- Database: Supabase PostgreSQL
- API communication: HTTP + JSON

## Important

Do not commit `backend/.env` because it contains Supabase secret/service-role key. Use `backend/.env.example` as a template.
