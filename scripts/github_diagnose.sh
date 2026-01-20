#!/bin/bash
#
# github_diagnose.sh - Diagnose GitHub push issues for pushbuttons project
#
# This script helps identify why git push operations may be failing:
# 1. Checks if SSH keys are configured correctly
# 2. Verifies remote repository accessibility
# 3. Tests GitHub authentication
# 4. Checks local git state
#
# Usage: ./scripts/github_diagnose.sh
#
# Exit codes:
#   0 - All checks passed
#   1 - Some checks failed (see output for details)

set -u  # Exit on undefined variable

# ANSI color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
BOLD='\033[1m'
NC='\033[0m' # No Color

# Configuration
REPO_OWNER="nlowell11"
REPO_NAME="pushbuttons"
REMOTE_NAME="origin"
GITHUB_SSH_URL="git@github.com:${REPO_OWNER}/${REPO_NAME}.git"
GITHUB_HTTPS_URL="https://github.com/${REPO_OWNER}/${REPO_NAME}"
GITHUB_API_URL="https://api.github.com/repos/${REPO_OWNER}/${REPO_NAME}"

# Track failures
FAILURES=0

# Logging functions
log_section() {
    echo ""
    echo -e "${BOLD}${CYAN}=== $1 ===${NC}"
    echo ""
}

log_check() {
    echo -n -e "${BLUE}[CHECK]${NC} $1... "
}

log_pass() {
    echo -e "${GREEN}[PASS]${NC} $1"
}

log_fail() {
    echo -e "${RED}[FAIL]${NC} $1"
    ((FAILURES++))
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

# Check 1: Is git installed?
check_git_installed() {
    log_check "Git installation"
    if command -v git &> /dev/null; then
        echo -e "${GREEN}OK${NC}"
        log_info "Git version: $(git --version)"
        return 0
    else
        echo -e "${RED}MISSING${NC}"
        log_fail "Git is not installed"
        return 1
    fi
}

# Check 2: Are we in a git repository?
check_is_git_repo() {
    log_check "Git repository status"
    if git rev-parse --is-inside-work-tree &> /dev/null; then
        echo -e "${GREEN}OK${NC}"
        log_info "Repository root: $(git rev-parse --show-toplevel)"
        return 0
    else
        echo -e "${RED}NO${NC}"
        log_fail "Current directory is not a git repository"
        return 1
    fi
}

# Check 3: Is remote configured?
check_remote_configured() {
    log_check "Remote 'origin' configuration"
    local url
    if url=$(git remote get-url origin 2>/dev/null); then
        echo -e "${GREEN}OK${NC}"
        log_info "Remote URL: $url"
        return 0
    else
        echo -e "${RED}MISSING${NC}"
        log_fail "No 'origin' remote configured"
        log_info "To fix: git remote add origin ${GITHUB_SSH_URL}"
        return 1
    fi
}

# Check 4: Does the repository exist on GitHub?
check_repo_exists_on_github() {
    log_check "GitHub repository existence"

    local http_code
    http_code=$(curl -s -o /dev/null -w "%{http_code}" "${GITHUB_HTTPS_URL}" 2>/dev/null)

    case "$http_code" in
        200)
            echo -e "${GREEN}EXISTS${NC}"
            log_pass "Repository found at ${GITHUB_HTTPS_URL}"
            return 0
            ;;
        404)
            echo -e "${RED}NOT FOUND${NC}"
            log_fail "Repository does NOT exist on GitHub (HTTP 404)"
            log_warn "The repository must be created on GitHub first!"
            log_info "Create it at: https://github.com/new"
            log_info "Repository name: ${REPO_NAME}"
            log_info "Owner: ${REPO_OWNER}"
            log_info "Do NOT initialize with README (we have existing commits)"
            return 1
            ;;
        000)
            echo -e "${YELLOW}UNKNOWN${NC}"
            log_warn "Could not reach GitHub (network issue?)"
            log_info "Check your internet connection"
            return 1
            ;;
        *)
            echo -e "${YELLOW}HTTP ${http_code}${NC}"
            log_warn "Unexpected response from GitHub: HTTP ${http_code}"
            return 1
            ;;
    esac
}

# Check 5: SSH key authentication
check_ssh_auth() {
    log_check "SSH authentication to GitHub"

    local ssh_output
    ssh_output=$(ssh -o BatchMode=yes -o ConnectTimeout=5 -T git@github.com 2>&1) || true

    if echo "$ssh_output" | grep -q "successfully authenticated"; then
        echo -e "${GREEN}OK${NC}"
        log_pass "SSH authentication working"
        log_info "$ssh_output"
        return 0
    elif echo "$ssh_output" | grep -q "Permission denied"; then
        echo -e "${RED}DENIED${NC}"
        log_fail "SSH authentication failed - permission denied"
        log_info "Your SSH key may not be added to GitHub"
        log_info "Add your key at: https://github.com/settings/keys"
        log_info "Local key: $(ls -la ~/.ssh/id_*.pub 2>/dev/null | head -1 || echo 'No SSH keys found')"
        return 1
    elif echo "$ssh_output" | grep -q "Connection"; then
        echo -e "${YELLOW}TIMEOUT${NC}"
        log_warn "Could not connect to GitHub via SSH"
        log_info "Check firewall settings or try HTTPS instead"
        return 1
    else
        echo -e "${YELLOW}UNKNOWN${NC}"
        log_warn "SSH result unclear: $ssh_output"
        return 1
    fi
}

# Check 6: Local commits exist?
check_local_commits() {
    log_check "Local commits"

    local commit_count
    commit_count=$(git rev-list --count HEAD 2>/dev/null) || commit_count=0

    if [ "$commit_count" -gt 0 ]; then
        echo -e "${GREEN}${commit_count} commits${NC}"
        log_info "Latest commit: $(git log -1 --oneline)"
        return 0
    else
        echo -e "${YELLOW}NONE${NC}"
        log_warn "No commits in repository"
        log_info "Create a commit first: git add . && git commit -m 'Initial commit'"
        return 1
    fi
}

# Check 7: gh CLI available?
check_gh_cli() {
    log_check "GitHub CLI (gh) availability"

    if command -v gh &> /dev/null; then
        echo -e "${GREEN}INSTALLED${NC}"
        log_info "gh version: $(gh --version | head -1)"

        # Check if authenticated
        if gh auth status &>/dev/null; then
            log_pass "gh CLI is authenticated"
        else
            log_warn "gh CLI installed but not authenticated"
            log_info "Run: gh auth login"
        fi
        return 0
    else
        echo -e "${YELLOW}NOT INSTALLED${NC}"
        log_warn "GitHub CLI not installed (optional but useful)"
        log_info "With gh CLI, you could create repos automatically:"
        log_info "  gh repo create ${REPO_OWNER}/${REPO_NAME} --public --source=. --push"
        return 0  # Not a failure, just a warning
    fi
}

# Check 8: Current branch status
check_branch_status() {
    log_check "Current branch"

    local branch
    branch=$(git symbolic-ref --short HEAD 2>/dev/null) || branch="(detached)"

    echo -e "${GREEN}${branch}${NC}"
    log_info "Branch: $branch"

    # Check tracking
    local tracking
    tracking=$(git rev-parse --abbrev-ref --symbolic-full-name @{u} 2>/dev/null) || tracking=""

    if [ -n "$tracking" ]; then
        log_info "Tracking: $tracking"
    else
        log_warn "No upstream tracking branch set"
        log_info "Will be set on first push with: git push -u origin $branch"
    fi

    return 0
}

# Print summary and recommendations
print_summary() {
    log_section "DIAGNOSIS SUMMARY"

    if [ "$FAILURES" -eq 0 ]; then
        log_pass "All checks passed!"
        log_info "You should be able to push with: git push -u origin master"
    else
        log_fail "$FAILURES issue(s) found"
        echo ""
        echo -e "${BOLD}Recommended actions:${NC}"
        echo ""

        # Check specific failures and give advice
        if ! curl -s -o /dev/null -w "%{http_code}" "${GITHUB_HTTPS_URL}" 2>/dev/null | grep -q "200"; then
            echo "  1. CREATE THE REPOSITORY ON GITHUB:"
            echo "     - Go to: https://github.com/new"
            echo "     - Name: ${REPO_NAME}"
            echo "     - Do NOT check 'Initialize with README'"
            echo "     - Click 'Create repository'"
            echo ""
        fi

        local ssh_test
        ssh_test=$(ssh -o BatchMode=yes -o ConnectTimeout=5 -T git@github.com 2>&1) || true
        if echo "$ssh_test" | grep -q "Permission denied"; then
            echo "  2. FIX SSH AUTHENTICATION:"
            echo "     - Check if you have an SSH key: ls -la ~/.ssh/id_*.pub"
            echo "     - Add key to GitHub: https://github.com/settings/keys"
            echo "     - Or use HTTPS: git remote set-url origin https://github.com/${REPO_OWNER}/${REPO_NAME}.git"
            echo ""
        fi
    fi

    echo ""
    log_info "For more details, see: docs/GITHUB_SETUP.md"
}

# Main execution
main() {
    echo ""
    echo -e "${BOLD}=================================================${NC}"
    echo -e "${BOLD}  GitHub Push Diagnostics - ${REPO_NAME}${NC}"
    echo -e "${BOLD}=================================================${NC}"

    log_section "SYSTEM CHECKS"
    check_git_installed
    check_is_git_repo

    log_section "GIT CONFIGURATION"
    check_remote_configured
    check_local_commits
    check_branch_status

    log_section "GITHUB ACCESS"
    check_repo_exists_on_github
    check_ssh_auth
    check_gh_cli

    print_summary

    exit $FAILURES
}

# Run main
main "$@"
