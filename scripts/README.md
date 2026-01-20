# Scripts Directory

This directory contains automation scripts for the pushbuttons project.

## Available Scripts

### github_push.sh

Automated GitHub push workflow with comprehensive error handling.

**Usage:**
```bash
./scripts/github_push.sh [branch_name]
```

**Features:**
- Pre-flight checks (git installation, repository validation)
- Remote configuration validation
- Detection of uncommitted changes
- Unpushed commit tracking
- Colored output for easy reading
- Detailed error messages and exit codes

**Exit Codes:**
| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Git not installed or not in a git repo |
| 2 | No remote configured |
| 3 | Push failed |
| 4 | Authentication failed |

**Example:**
```bash
# Push current branch
./scripts/github_push.sh

# Push specific branch
./scripts/github_push.sh feature-branch
```

---

### create_github_repo.sh

Create a new GitHub repository via the GitHub API.

**Usage:**
```bash
export GITHUB_TOKEN='your_personal_access_token'
./scripts/create_github_repo.sh [repo_name] [--private]
```

**Features:**
- Creates new GitHub repository via API
- Supports public and private repositories
- Auto-detects GitHub username from token
- Checks if repository already exists
- Provides detailed setup instructions

**Requirements:**
- GitHub Personal Access Token with `repo` scope
- Set via `GITHUB_TOKEN` environment variable

**Example:**
```bash
# Set your token first
export GITHUB_TOKEN='ghp_xxxxxxxxxxxx'

# Create public repository with default name
./scripts/create_github_repo.sh

# Create private repository with custom name
./scripts/create_github_repo.sh myproject --private

# Show help
./scripts/create_github_repo.sh --help
```

**Getting a GitHub Token:**
1. Go to: https://github.com/settings/tokens
2. Click "Generate new token (classic)"
3. Select the `repo` scope
4. Copy the token and export it

---

### setup_github_remote.sh

Configure and validate GitHub remote connection.

**Usage:**
```bash
./scripts/setup_github_remote.sh [remote_url]
```

**Features:**
- Detects existing remote configuration
- Tests SSH connectivity to GitHub
- Adds or updates remote URL as needed
- Provides troubleshooting guidance

**Default Remote URL:**
```
git@github.com:nlowell11/pushbuttons.git
```

**Example:**
```bash
# Use default URL
./scripts/setup_github_remote.sh

# Use custom URL
./scripts/setup_github_remote.sh git@github.com:username/repo.git

# Show help and troubleshooting
./scripts/setup_github_remote.sh --help
```

---

## Workflow

### Initial Setup (one-time)

```bash
# 1. If repository doesn't exist on GitHub, create it:
export GITHUB_TOKEN='your_token'
./scripts/create_github_repo.sh

# 2. Ensure remote is configured
./scripts/setup_github_remote.sh

# 3. Make initial push
./scripts/github_push.sh
```

### Regular Development

```bash
# 1. Make your changes
# 2. Stage and commit
git add .
git commit -m "Your descriptive message"

# 3. Push to GitHub
./scripts/github_push.sh
```

---

## Troubleshooting

### SSH Key Issues

If you see authentication errors:

1. **Check if SSH key exists:**
   ```bash
   ls -la ~/.ssh/id_*.pub
   ```

2. **Generate new key if needed:**
   ```bash
   ssh-keygen -t ed25519 -C "your_email@example.com"
   ```

3. **Add key to ssh-agent:**
   ```bash
   eval "$(ssh-agent -s)"
   ssh-add ~/.ssh/id_ed25519
   ```

4. **Copy public key to GitHub:**
   ```bash
   cat ~/.ssh/id_ed25519.pub
   # Then paste at: GitHub Settings > SSH and GPG keys
   ```

5. **Test connection:**
   ```bash
   ssh -T git@github.com
   ```

### Remote Configuration Issues

If remote is misconfigured:

```bash
# View current remotes
git remote -v

# Remove and re-add
git remote remove origin
./scripts/setup_github_remote.sh
```

---

## Configuration

The scripts use these defaults (can be modified in the script files):

| Setting | Value |
|---------|-------|
| Default remote name | `origin` |
| Default branch | `master` |
| Repository URL | `git@github.com:nlowell11/pushbuttons.git` |
| GitHub host | `github.com` |
