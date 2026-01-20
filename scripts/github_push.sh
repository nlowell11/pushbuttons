#!/bin/bash
#
# github_push.sh - Automated GitHub push workflow for pushbuttons project
#
# This script handles the complete push workflow:
# 1. Checks for uncommitted changes
# 2. Validates remote configuration
# 3. Performs the push with proper branch tracking
# 4. Provides detailed output and error handling
#
# Usage: ./scripts/github_push.sh [branch_name]
#   branch_name: Optional. Defaults to current branch or 'master'
#
# Exit codes:
#   0 - Success
#   1 - Git not installed or not in a git repo
#   2 - No remote configured
#   3 - Push failed
#   4 - Authentication failed

set -e  # Exit on error
set -u  # Exit on undefined variable

# ANSI color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
DEFAULT_REMOTE="origin"
DEFAULT_BRANCH="master"
REPO_NAME="pushbuttons"
EXPECTED_REMOTE_URL="github.com:nlowell11/pushbuttons.git"

# Logging functions
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if git is available
check_git_installed() {
    if ! command -v git &> /dev/null; then
        log_error "Git is not installed. Please install git first."
        exit 1
    fi
    log_info "Git is installed: $(git --version)"
}

# Check if we're in a git repository
check_git_repo() {
    if ! git rev-parse --is-inside-work-tree &> /dev/null; then
        log_error "Not inside a git repository."
        exit 1
    fi
    log_info "Working in git repository: $(git rev-parse --show-toplevel)"
}

# Check remote configuration
check_remote_config() {
    local remote_url

    if ! remote_url=$(git remote get-url "$DEFAULT_REMOTE" 2>/dev/null); then
        log_error "No remote '$DEFAULT_REMOTE' configured."
        log_info "To add a remote, run:"
        log_info "  git remote add origin git@github.com:nlowell11/pushbuttons.git"
        exit 2
    fi

    log_info "Remote '$DEFAULT_REMOTE' configured: $remote_url"

    # Validate remote URL matches expected
    if [[ "$remote_url" != *"$EXPECTED_REMOTE_URL"* ]]; then
        log_warning "Remote URL doesn't match expected: $EXPECTED_REMOTE_URL"
        log_warning "Current URL: $remote_url"
    fi
}

# Get current branch name
get_current_branch() {
    local branch
    branch=$(git symbolic-ref --short HEAD 2>/dev/null) || branch="$DEFAULT_BRANCH"
    echo "$branch"
}

# Check for uncommitted changes
check_uncommitted_changes() {
    local status_output
    status_output=$(git status --porcelain)

    if [ -n "$status_output" ]; then
        log_warning "Uncommitted changes detected:"
        git status --short
        echo ""
        log_info "You may want to commit these changes first."
        log_info "Use: git add . && git commit -m 'Your message'"
        return 1
    fi

    log_info "Working tree is clean."
    return 0
}

# Check for unpushed commits
check_unpushed_commits() {
    local branch="$1"
    local count

    # Check if remote branch exists
    if ! git rev-parse --verify "$DEFAULT_REMOTE/$branch" &>/dev/null; then
        log_info "Remote branch '$DEFAULT_REMOTE/$branch' doesn't exist yet. Will be created on first push."
        return 0
    fi

    count=$(git rev-list --count "$DEFAULT_REMOTE/$branch..$branch" 2>/dev/null) || count=0

    if [ "$count" -gt 0 ]; then
        log_info "Found $count unpushed commit(s) to push."
    else
        log_info "No new commits to push."
    fi
}

# Perform the actual push
do_push() {
    local branch="$1"

    log_info "Pushing branch '$branch' to '$DEFAULT_REMOTE'..."

    # Push with upstream tracking
    if git push -u "$DEFAULT_REMOTE" "$branch" 2>&1; then
        log_success "Successfully pushed to $DEFAULT_REMOTE/$branch"
        return 0
    else
        log_error "Push failed. This could be due to:"
        log_error "  - Authentication issues (check SSH keys or tokens)"
        log_error "  - Network connectivity problems"
        log_error "  - Remote repository doesn't exist"
        log_error "  - Branch protection rules"
        return 3
    fi
}

# Show final status
show_status() {
    local branch="$1"

    echo ""
    log_info "=== Push Summary ==="
    log_info "Repository: $REPO_NAME"
    log_info "Branch: $branch"
    log_info "Remote: $DEFAULT_REMOTE"

    # Show the remote URL
    local remote_url
    remote_url=$(git remote get-url "$DEFAULT_REMOTE")
    log_info "URL: $remote_url"

    # Show latest commit
    log_info "Latest commit: $(git log -1 --oneline)"
    echo ""
}

# Main execution
main() {
    local branch="${1:-}"

    echo ""
    echo "========================================="
    echo "  GitHub Push Workflow - $REPO_NAME"
    echo "========================================="
    echo ""

    # Pre-flight checks
    check_git_installed
    check_git_repo
    check_remote_config

    # Determine branch
    if [ -z "$branch" ]; then
        branch=$(get_current_branch)
    fi
    log_info "Target branch: $branch"

    # Check for changes
    check_uncommitted_changes || true
    check_unpushed_commits "$branch"

    # Perform push
    echo ""
    if do_push "$branch"; then
        show_status "$branch"
        log_success "Push completed successfully!"
        exit 0
    else
        exit 3
    fi
}

# Run main with all arguments
main "$@"
