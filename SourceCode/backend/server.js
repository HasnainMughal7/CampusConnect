const express = require('express');
const cors = require('cors');
const bcrypt = require('bcryptjs');
const { randomUUID } = require('crypto');
const { createClient } = require('@supabase/supabase-js');
require('dotenv').config();

const app = express();
const PORT = process.env.PORT || 7575;

app.use(cors());
app.use(express.json({ limit: '1mb' }));

const supabaseUrl = process.env.SUPABASE_URL;
const serviceRoleKey = process.env.SUPABASE_SERVICE_ROLE_KEY;

if (!supabaseUrl || !serviceRoleKey) {
  console.error('Missing SUPABASE_URL or SUPABASE_SERVICE_ROLE_KEY in .env');
  process.exit(1);
}

const supabase = createClient(supabaseUrl, serviceRoleKey);

function success(res, data = {}) {
  return res.json({ success: true, ...data });
}

function fail(res, message, status = 400) {
  return res.status(status).json({ success: false, error: message });
}

function publicUser(user) {
  if (!user) return null;
  return {
    id: user.id,
    username: user.username,
    full_name: user.full_name,
    department: user.department || '',
    semester: user.semester || '',
    bio: user.bio || '',
    skills: user.skills || '',
    created_at: user.created_at
  };
}

function safeText(value) {
  return String(value || '').trim();
}

async function requireAuth(req, res, next) {
  try {
    const header = req.headers.authorization || '';
    const token = header.startsWith('Bearer ') ? header.substring(7) : '';
    if (!token) return fail(res, 'Missing auth token', 401);

    const { data: session, error: sessionError } = await supabase
      .from('sessions')
      .select('token, user_id')
      .eq('token', token)
      .single();

    if (sessionError || !session) return fail(res, 'Invalid session', 401);

    const { data: user, error: userError } = await supabase
      .from('user_profiles')
      .select('*')
      .eq('id', session.user_id)
      .single();

    if (userError || !user) return fail(res, 'User not found', 401);

    req.user = user;
    req.token = token;
    next();
  } catch (err) {
    return fail(res, err.message, 500);
  }
}

async function createNotification(userId, type, message) {
  if (!userId || !message) return;
  await supabase.from('notifications').insert({
    user_id: userId,
    type,
    message
  });
}

async function getFriendIds(userId) {
  const { data: sent } = await supabase
    .from('friend_requests')
    .select('receiver_id')
    .eq('sender_id', userId)
    .eq('status', 'accepted');

  const { data: received } = await supabase
    .from('friend_requests')
    .select('sender_id')
    .eq('receiver_id', userId)
    .eq('status', 'accepted');

  const ids = [];
  (sent || []).forEach(row => ids.push(row.receiver_id));
  (received || []).forEach(row => ids.push(row.sender_id));
  return [...new Set(ids)];
}

async function getUsersByIds(ids) {
  if (!ids || ids.length === 0) return [];
  const { data } = await supabase
    .from('user_profiles')
    .select('id, username, full_name, department, semester, bio, skills, created_at')
    .in('id', ids);
  return data || [];
}

app.get('/health', (req, res) => {
  success(res, { message: 'Campus Connect API is running' });
});

// ---------- AUTH ----------
app.post('/auth/signup', async (req, res) => {
  try {
    const username = safeText(req.body.username).toLowerCase();
    const password = safeText(req.body.password);
    const fullName = safeText(req.body.fullName);
    const department = safeText(req.body.department);
    const semester = safeText(req.body.semester);

    if (!username || !password || !fullName) {
      return fail(res, 'Username, password, and full name are required');
    }
    if (password.length < 4) return fail(res, 'Password must be at least 4 characters');

    const { data: existing } = await supabase
      .from('user_profiles')
      .select('id')
      .eq('username', username)
      .maybeSingle();

    if (existing) return fail(res, 'Username already exists');

    const passwordHash = await bcrypt.hash(password, 10);
    const { data: user, error } = await supabase
      .from('user_profiles')
      .insert({
        username,
        password_hash: passwordHash,
        full_name: fullName,
        department,
        semester
      })
      .select('*')
      .single();

    if (error) return fail(res, error.message);

    const token = randomUUID();
    await supabase.from('sessions').insert({ token, user_id: user.id });

    success(res, { token, user: publicUser(user) });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/auth/login', async (req, res) => {
  try {
    const username = safeText(req.body.username).toLowerCase();
    const password = safeText(req.body.password);

    const { data: user, error } = await supabase
      .from('user_profiles')
      .select('*')
      .eq('username', username)
      .maybeSingle();

    if (error || !user) return fail(res, 'Invalid username or password', 401);

    const isValid = await bcrypt.compare(password, user.password_hash);
    if (!isValid) return fail(res, 'Invalid username or password', 401);

    const token = randomUUID();
    await supabase.from('sessions').insert({ token, user_id: user.id });

    success(res, { token, user: publicUser(user) });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/me', requireAuth, async (req, res) => {
  success(res, { user: publicUser(req.user) });
});

app.put('/profile', requireAuth, async (req, res) => {
  try {
    const updates = {
      full_name: safeText(req.body.fullName) || req.user.full_name,
      department: safeText(req.body.department),
      semester: safeText(req.body.semester),
      bio: safeText(req.body.bio),
      skills: safeText(req.body.skills)
    };

    const { data, error } = await supabase
      .from('user_profiles')
      .update(updates)
      .eq('id', req.user.id)
      .select('*')
      .single();

    if (error) return fail(res, error.message);
    success(res, { user: publicUser(data) });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/auth/logout', requireAuth, async (req, res) => {
  try {
    await supabase.from('sessions').delete().eq('token', req.token);
    success(res, { message: 'Logged out successfully' });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.delete('/account', requireAuth, async (req, res) => {
  try {
    const { error } = await supabase
      .from('user_profiles')
      .delete()
      .eq('id', req.user.id);

    if (error) return fail(res, error.message);
    success(res, { message: 'Account deleted successfully' });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

// ---------- USERS ----------
app.get('/users/search', requireAuth, async (req, res) => {
  try {
    const q = safeText(req.query.q).toLowerCase();
    if (!q) return success(res, { users: [] });

    const { data, error } = await supabase
      .from('user_profiles')
      .select('id, username, full_name, department, semester, bio, skills, created_at')
      .or(`username.ilike.%${q}%,full_name.ilike.%${q}%,department.ilike.%${q}%`)
      .neq('id', req.user.id)
      .limit(20);

    if (error) return fail(res, error.message);
    success(res, { users: data || [] });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

// ---------- FRIENDS ----------
app.post('/friends/request', requireAuth, async (req, res) => {
  try {
    const receiverId = safeText(req.body.receiverId);
    if (!receiverId || receiverId === req.user.id) return fail(res, 'Invalid receiver');

    const { data: existing1 } = await supabase
      .from('friend_requests')
      .select('*')
      .eq('sender_id', req.user.id)
      .eq('receiver_id', receiverId)
      .maybeSingle();

    const { data: existing2 } = await supabase
      .from('friend_requests')
      .select('*')
      .eq('sender_id', receiverId)
      .eq('receiver_id', req.user.id)
      .maybeSingle();

    if (existing1 || existing2) return fail(res, 'Friend request already exists');

    const { error } = await supabase.from('friend_requests').insert({
      sender_id: req.user.id,
      receiver_id: receiverId,
      status: 'pending'
    });

    if (error) return fail(res, error.message);
    await createNotification(receiverId, 'friend', `${req.user.full_name} sent you a friend request.`);
    success(res, { message: 'Friend request sent' });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/friends/respond', requireAuth, async (req, res) => {
  try {
    const requestId = safeText(req.body.requestId);
    const status = safeText(req.body.status);
    if (!['accepted', 'rejected'].includes(status)) return fail(res, 'Invalid status');

    const { data: request, error: findError } = await supabase
      .from('friend_requests')
      .select('*')
      .eq('id', requestId)
      .single();

    if (findError || !request) return fail(res, 'Request not found');
    if (request.receiver_id !== req.user.id) return fail(res, 'You cannot respond to this request', 403);

    const { error } = await supabase
      .from('friend_requests')
      .update({ status })
      .eq('id', requestId);

    if (error) return fail(res, error.message);

    if (status === 'accepted') {
      await createNotification(request.sender_id, 'friend', `${req.user.full_name} accepted your friend request.`);
    }

    success(res, { message: `Request ${status}` });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.delete('/friends/:friendId', requireAuth, async (req, res) => {
  try {
    const friendId = safeText(req.params.friendId);
    const condition = `and(sender_id.eq.${req.user.id},receiver_id.eq.${friendId}),and(sender_id.eq.${friendId},receiver_id.eq.${req.user.id})`;

    const { error } = await supabase
      .from('friend_requests')
      .delete()
      .eq('status', 'accepted')
      .or(condition);

    if (error) return fail(res, error.message);
    success(res, { message: 'Friend removed' });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/friends', requireAuth, async (req, res) => {
  try {
    const ids = await getFriendIds(req.user.id);
    const friends = await getUsersByIds(ids);
    success(res, { friends });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/friends/requests', requireAuth, async (req, res) => {
  try {
    const { data: requests, error } = await supabase
      .from('friend_requests')
      .select('*')
      .eq('receiver_id', req.user.id)
      .eq('status', 'pending')
      .order('created_at', { ascending: false });

    if (error) return fail(res, error.message);

    const senderIds = [...new Set((requests || []).map(r => r.sender_id))];
    const users = await getUsersByIds(senderIds);
    const userMap = new Map(users.map(u => [u.id, u]));

    const enriched = (requests || []).map(r => ({ ...r, sender: userMap.get(r.sender_id) || null }));
    success(res, { requests: enriched });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

// ---------- POSTS ----------
app.post('/posts', requireAuth, async (req, res) => {
  try {
    const content = safeText(req.body.content);
    if (!content) return fail(res, 'Post cannot be empty');

    const { data, error } = await supabase
      .from('posts')
      .insert({ author_id: req.user.id, content })
      .select('*')
      .single();

    if (error) return fail(res, error.message);
    success(res, { post: data });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/posts/feed', requireAuth, async (req, res) => {
  try {
    const friendIds = await getFriendIds(req.user.id);
    const friendSet = new Set(friendIds);

    const { data: posts, error } = await supabase
      .from('posts')
      .select('*')
      .order('created_at', { ascending: false })
      .limit(80);

    if (error) return fail(res, error.message);

    const postList = posts || [];
    const authorIds = [...new Set(postList.map(p => p.author_id))];
    const postIds = postList.map(p => p.id);

    const users = await getUsersByIds(authorIds);
    const userMap = new Map(users.map(u => [u.id, u]));

    let likes = [];
    let comments = [];
    let myLikes = [];

    if (postIds.length > 0) {
      const likeResult = await supabase.from('post_likes').select('post_id').in('post_id', postIds);
      likes = likeResult.data || [];

      const commentResult = await supabase.from('comments').select('post_id').in('post_id', postIds);
      comments = commentResult.data || [];

      const myLikeResult = await supabase
        .from('post_likes')
        .select('post_id')
        .eq('user_id', req.user.id)
        .in('post_id', postIds);
      myLikes = myLikeResult.data || [];
    }

    const likeCounts = new Map();
    likes.forEach(l => likeCounts.set(l.post_id, (likeCounts.get(l.post_id) || 0) + 1));

    const commentCounts = new Map();
    comments.forEach(c => commentCounts.set(c.post_id, (commentCounts.get(c.post_id) || 0) + 1));

    const myLikeSet = new Set(myLikes.map(l => l.post_id));

    const enriched = postList.map(post => ({
      ...post,
      author: userMap.get(post.author_id) || null,
      likes_count: likeCounts.get(post.id) || 0,
      comments_count: commentCounts.get(post.id) || 0,
      liked_by_me: myLikeSet.has(post.id),
      is_friend_post: friendSet.has(post.author_id)
    }));

    const friendPosts = enriched.filter(p => p.is_friend_post).sort((a, b) => new Date(b.created_at) - new Date(a.created_at));
    const otherPosts = enriched.filter(p => !p.is_friend_post).sort(() => Math.random() - 0.5);

    success(res, { posts: [...friendPosts, ...otherPosts].slice(0, 60) });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.put('/posts/:id', requireAuth, async (req, res) => {
  try {
    const id = safeText(req.params.id);
    const content = safeText(req.body.content);
    if (!content) return fail(res, 'Post cannot be empty');

    const { data: post } = await supabase.from('posts').select('*').eq('id', id).single();
    if (!post) return fail(res, 'Post not found');
    if (post.author_id !== req.user.id) return fail(res, 'You can edit only your own post', 403);

    const { data, error } = await supabase
      .from('posts')
      .update({ content })
      .eq('id', id)
      .select('*')
      .single();

    if (error) return fail(res, error.message);
    success(res, { post: data });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.delete('/posts/:id', requireAuth, async (req, res) => {
  try {
    const id = safeText(req.params.id);
    const { data: post } = await supabase.from('posts').select('*').eq('id', id).single();
    if (!post) return fail(res, 'Post not found');
    if (post.author_id !== req.user.id) return fail(res, 'You can delete only your own post', 403);

    const { error } = await supabase.from('posts').delete().eq('id', id);
    if (error) return fail(res, error.message);
    success(res, { message: 'Post deleted' });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/posts/:id/like', requireAuth, async (req, res) => {
  try {
    const postId = safeText(req.params.id);

    const { data: existing } = await supabase
      .from('post_likes')
      .select('*')
      .eq('user_id', req.user.id)
      .eq('post_id', postId)
      .maybeSingle();

    let liked = false;
    if (existing) {
      await supabase.from('post_likes').delete().eq('user_id', req.user.id).eq('post_id', postId);
    } else {
      await supabase.from('post_likes').insert({ user_id: req.user.id, post_id: postId });
      liked = true;

      const { data: post } = await supabase.from('posts').select('*').eq('id', postId).maybeSingle();
      if (post && post.author_id !== req.user.id) {
        await createNotification(post.author_id, 'like', `${req.user.full_name} liked your post.`);
      }
    }

    success(res, { liked });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/posts/:id/comments', requireAuth, async (req, res) => {
  try {
    const postId = safeText(req.params.id);
    const content = safeText(req.body.content);
    if (!content) return fail(res, 'Comment cannot be empty');

    const { data, error } = await supabase
      .from('comments')
      .insert({ post_id: postId, author_id: req.user.id, content })
      .select('*')
      .single();

    if (error) return fail(res, error.message);

    const { data: post } = await supabase.from('posts').select('*').eq('id', postId).maybeSingle();
    if (post && post.author_id !== req.user.id) {
      await createNotification(post.author_id, 'comment', `${req.user.full_name} commented on your post.`);
    }

    success(res, { comment: data });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/posts/:id/comments', requireAuth, async (req, res) => {
  try {
    const postId = safeText(req.params.id);
    const { data: comments, error } = await supabase
      .from('comments')
      .select('*')
      .eq('post_id', postId)
      .order('created_at', { ascending: true });

    if (error) return fail(res, error.message);

    const authorIds = [...new Set((comments || []).map(c => c.author_id))];
    const users = await getUsersByIds(authorIds);
    const userMap = new Map(users.map(u => [u.id, u]));

    const enriched = (comments || []).map(c => ({ ...c, author: userMap.get(c.author_id) || null }));
    success(res, { comments: enriched });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

// ---------- STUDY SECTION ----------
app.post('/study/materials', requireAuth, async (req, res) => {
  try {
    const title = safeText(req.body.title);
    const subject = safeText(req.body.subject);
    const description = safeText(req.body.description);
    const materialLink = safeText(req.body.materialLink);
    if (!title || !subject) return fail(res, 'Title and subject are required');

    const { data, error } = await supabase
      .from('study_materials')
      .insert({ author_id: req.user.id, title, subject, description, material_link: materialLink })
      .select('*')
      .single();

    if (error) return fail(res, error.message);
    success(res, { material: data });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/study/materials', requireAuth, async (req, res) => {
  try {
    const subject = safeText(req.query.subject);
    let query = supabase.from('study_materials').select('*').order('created_at', { ascending: false }).limit(50);
    if (subject) query = query.ilike('subject', `%${subject}%`);

    const { data: materials, error } = await query;
    if (error) return fail(res, error.message);

    const ids = [...new Set((materials || []).map(m => m.author_id))];
    const users = await getUsersByIds(ids);
    const userMap = new Map(users.map(u => [u.id, u]));

    success(res, { materials: (materials || []).map(m => ({ ...m, author: userMap.get(m.author_id) || null })) });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/study/questions', requireAuth, async (req, res) => {
  try {
    const subject = safeText(req.body.subject);
    const question = safeText(req.body.question);
    if (!subject || !question) return fail(res, 'Subject and question are required');

    const { data, error } = await supabase
      .from('study_questions')
      .insert({ author_id: req.user.id, subject, question })
      .select('*')
      .single();

    if (error) return fail(res, error.message);
    success(res, { question: data });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/study/questions', requireAuth, async (req, res) => {
  try {
    const subject = safeText(req.query.subject);
    let query = supabase.from('study_questions').select('*').order('created_at', { ascending: false }).limit(50);
    if (subject) query = query.ilike('subject', `%${subject}%`);

    const { data: questions, error } = await query;
    if (error) return fail(res, error.message);

    const qIds = (questions || []).map(q => q.id);
    let answers = [];
    if (qIds.length > 0) {
      const answerResult = await supabase.from('study_answers').select('question_id').in('question_id', qIds);
      answers = answerResult.data || [];
    }
    const answerCounts = new Map();
    answers.forEach(a => answerCounts.set(a.question_id, (answerCounts.get(a.question_id) || 0) + 1));

    const ids = [...new Set((questions || []).map(q => q.author_id))];
    const users = await getUsersByIds(ids);
    const userMap = new Map(users.map(u => [u.id, u]));

    success(res, { questions: (questions || []).map(q => ({ ...q, author: userMap.get(q.author_id) || null, answers_count: answerCounts.get(q.id) || 0 })) });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/study/questions/:id/answers', requireAuth, async (req, res) => {
  try {
    const questionId = safeText(req.params.id);
    const answer = safeText(req.body.answer);
    if (!answer) return fail(res, 'Answer cannot be empty');

    const { data, error } = await supabase
      .from('study_answers')
      .insert({ question_id: questionId, author_id: req.user.id, answer })
      .select('*')
      .single();

    if (error) return fail(res, error.message);

    const { data: question } = await supabase.from('study_questions').select('*').eq('id', questionId).maybeSingle();
    if (question && question.author_id !== req.user.id) {
      await createNotification(question.author_id, 'study', `${req.user.full_name} answered your study question.`);
    }

    success(res, { answer: data });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/study/questions/:id/answers', requireAuth, async (req, res) => {
  try {
    const questionId = safeText(req.params.id);
    const { data: answers, error } = await supabase
      .from('study_answers')
      .select('*')
      .eq('question_id', questionId)
      .order('created_at', { ascending: true });

    if (error) return fail(res, error.message);

    const ids = [...new Set((answers || []).map(a => a.author_id))];
    const users = await getUsersByIds(ids);
    const userMap = new Map(users.map(u => [u.id, u]));

    success(res, { answers: (answers || []).map(a => ({ ...a, author: userMap.get(a.author_id) || null })) });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/study/buddy/request', requireAuth, async (req, res) => {
  try {
    const receiverId = safeText(req.body.receiverId);
    const subject = safeText(req.body.subject);
    const topic = safeText(req.body.topic);
    const message = safeText(req.body.message);
    const preferredTime = safeText(req.body.preferredTime);

    if (!receiverId || !subject || !topic) return fail(res, 'Receiver, subject, and topic are required');
    if (receiverId === req.user.id) return fail(res, 'You cannot send a request to yourself');

    const { error } = await supabase.from('study_buddy_requests').insert({
      sender_id: req.user.id,
      receiver_id: receiverId,
      subject,
      topic,
      message,
      preferred_time: preferredTime,
      status: 'pending'
    });

    if (error) return fail(res, error.message);
    await createNotification(receiverId, 'study_buddy', `${req.user.full_name} sent you a study buddy request for ${subject}.`);
    success(res, { message: 'Study buddy request sent' });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/study/buddy/respond', requireAuth, async (req, res) => {
  try {
    const requestId = safeText(req.body.requestId);
    const status = safeText(req.body.status);
    if (!['accepted', 'rejected'].includes(status)) return fail(res, 'Invalid status');

    const { data: request, error: findError } = await supabase
      .from('study_buddy_requests')
      .select('*')
      .eq('id', requestId)
      .single();

    if (findError || !request) return fail(res, 'Request not found');
    if (request.receiver_id !== req.user.id) return fail(res, 'You cannot respond to this request', 403);

    const { error } = await supabase
      .from('study_buddy_requests')
      .update({ status })
      .eq('id', requestId);

    if (error) return fail(res, error.message);
    await createNotification(request.sender_id, 'study_buddy', `${req.user.full_name} ${status} your study buddy request.`);
    success(res, { message: `Study buddy request ${status}` });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.get('/study/buddy/requests', requireAuth, async (req, res) => {
  try {
    const { data: received } = await supabase
      .from('study_buddy_requests')
      .select('*')
      .eq('receiver_id', req.user.id)
      .order('created_at', { ascending: false });

    const { data: sent } = await supabase
      .from('study_buddy_requests')
      .select('*')
      .eq('sender_id', req.user.id)
      .order('created_at', { ascending: false });

    const ids = [
      ...((received || []).map(r => r.sender_id)),
      ...((sent || []).map(r => r.receiver_id))
    ];
    const users = await getUsersByIds([...new Set(ids)]);
    const userMap = new Map(users.map(u => [u.id, u]));

    success(res, {
      received: (received || []).map(r => ({ ...r, sender: userMap.get(r.sender_id) || null })),
      sent: (sent || []).map(r => ({ ...r, receiver: userMap.get(r.receiver_id) || null }))
    });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

// ---------- CHAT ----------
app.get('/chat/messages/:otherUserId', requireAuth, async (req, res) => {
  try {
    const otherUserId = safeText(req.params.otherUserId);
    const condition = `and(sender_id.eq.${req.user.id},receiver_id.eq.${otherUserId}),and(sender_id.eq.${otherUserId},receiver_id.eq.${req.user.id})`;

    const { data, error } = await supabase
      .from('messages')
      .select('*')
      .or(condition)
      .order('created_at', { ascending: true })
      .limit(100);

    if (error) return fail(res, error.message);
    success(res, { messages: data || [] });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/chat/messages', requireAuth, async (req, res) => {
  try {
    const receiverId = safeText(req.body.receiverId);
    const content = safeText(req.body.content);
    if (!receiverId || !content) return fail(res, 'Receiver and message are required');

    const { data, error } = await supabase
      .from('messages')
      .insert({ sender_id: req.user.id, receiver_id: receiverId, content })
      .select('*')
      .single();

    if (error) return fail(res, error.message);
    await createNotification(receiverId, 'message', `${req.user.full_name} sent you a message.`);
    success(res, { message: data });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

// ---------- NOTIFICATIONS ----------
app.get('/notifications', requireAuth, async (req, res) => {
  try {
    const { data, error } = await supabase
      .from('notifications')
      .select('*')
      .eq('user_id', req.user.id)
      .eq('is_read', false)
      .order('created_at', { ascending: false })
      .limit(50);

    if (error) return fail(res, error.message);
    success(res, { notifications: data || [] });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.post('/notifications/:id/read', requireAuth, async (req, res) => {
  try {
    const id = safeText(req.params.id);
    const { error } = await supabase
      .from('notifications')
      .update({ is_read: true })
      .eq('id', id)
      .eq('user_id', req.user.id);

    if (error) return fail(res, error.message);
    success(res, { message: 'Notification marked as read' });
  } catch (err) {
    fail(res, err.message, 500);
  }
});

app.listen(PORT, () => {
  console.log(`Campus Connect API running on Port:${PORT}`);
});
