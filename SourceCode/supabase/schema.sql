-- Campus Connect Database Schema
-- Run this file in Supabase SQL Editor.

create extension if not exists pgcrypto;

-- Drop tables if you want a clean reset during development.
-- Uncomment only if you understand it will delete all data.
-- drop table if exists notifications, messages, study_buddy_requests, study_answers, study_questions, study_materials, comments, post_likes, posts, friend_requests, sessions, user_profiles cascade;

create table if not exists user_profiles (
    id uuid primary key default gen_random_uuid(),
    username text unique not null,
    password_hash text not null,
    full_name text not null,
    department text default '',
    semester text default '',
    bio text default '',
    skills text default '',
    created_at timestamptz default now()
);

create table if not exists sessions (
    token text primary key,
    user_id uuid references user_profiles(id) on delete cascade,
    created_at timestamptz default now()
);

create table if not exists friend_requests (
    id uuid primary key default gen_random_uuid(),
    sender_id uuid references user_profiles(id) on delete cascade,
    receiver_id uuid references user_profiles(id) on delete cascade,
    status text not null default 'pending' check (status in ('pending', 'accepted', 'rejected')),
    created_at timestamptz default now(),
    unique(sender_id, receiver_id)
);

create table if not exists posts (
    id uuid primary key default gen_random_uuid(),
    author_id uuid references user_profiles(id) on delete cascade,
    content text not null,
    created_at timestamptz default now()
);

create table if not exists post_likes (
    user_id uuid references user_profiles(id) on delete cascade,
    post_id uuid references posts(id) on delete cascade,
    created_at timestamptz default now(),
    primary key(user_id, post_id)
);

create table if not exists comments (
    id uuid primary key default gen_random_uuid(),
    post_id uuid references posts(id) on delete cascade,
    author_id uuid references user_profiles(id) on delete cascade,
    content text not null,
    created_at timestamptz default now()
);

create table if not exists study_materials (
    id uuid primary key default gen_random_uuid(),
    author_id uuid references user_profiles(id) on delete cascade,
    title text not null,
    subject text not null,
    description text default '',
    material_link text default '',
    created_at timestamptz default now()
);

create table if not exists study_questions (
    id uuid primary key default gen_random_uuid(),
    author_id uuid references user_profiles(id) on delete cascade,
    subject text not null,
    question text not null,
    created_at timestamptz default now()
);

create table if not exists study_answers (
    id uuid primary key default gen_random_uuid(),
    question_id uuid references study_questions(id) on delete cascade,
    author_id uuid references user_profiles(id) on delete cascade,
    answer text not null,
    created_at timestamptz default now()
);

create table if not exists study_buddy_requests (
    id uuid primary key default gen_random_uuid(),
    sender_id uuid references user_profiles(id) on delete cascade,
    receiver_id uuid references user_profiles(id) on delete cascade,
    subject text not null,
    topic text not null,
    message text default '',
    preferred_time text default '',
    status text not null default 'pending' check (status in ('pending', 'accepted', 'rejected')),
    created_at timestamptz default now()
);

create table if not exists messages (
    id uuid primary key default gen_random_uuid(),
    sender_id uuid references user_profiles(id) on delete cascade,
    receiver_id uuid references user_profiles(id) on delete cascade,
    content text not null,
    created_at timestamptz default now()
);

create table if not exists notifications (
    id uuid primary key default gen_random_uuid(),
    user_id uuid references user_profiles(id) on delete cascade,
    type text default 'general',
    message text not null,
    is_read boolean default false,
    created_at timestamptz default now()
);

-- Helpful indexes
create index if not exists idx_posts_author on posts(author_id);
create index if not exists idx_posts_created on posts(created_at desc);
create index if not exists idx_comments_post on comments(post_id);
create index if not exists idx_messages_sender_receiver on messages(sender_id, receiver_id);
create index if not exists idx_notifications_user on notifications(user_id, created_at desc);
