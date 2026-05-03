# GitHub Workflow

## Team Lead

```bat
git init
git branch -M main
git add .
git commit -m "chore: add final Campus Connect source"
git remote add origin YOUR_REPO_URL
git push -u origin main
```

## Team Members

```bat
git clone YOUR_REPO_URL
cd CampusConnect-OOP
git checkout -b member-branch-name
```

After adding their assigned code:

```bat
git add .
git commit -m "feat: add assigned feature"
git push -u origin member-branch-name
```

Then create a Pull Request on GitHub.

## Suggested Branch Names

- `hasnain-backend-integration`
- `member2-auth-profile`
- `member3-feed-posts`
- `member4-friends-notifications`
- `member5-study-chat`
