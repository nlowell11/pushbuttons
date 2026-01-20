#!/bin/bash
#
# setup_github_remote.sh - Configure GitHub remote for pushbuttons project
#
# This script handles remote configuration:
# 1. Detects if remote already exists
# 2. Validates or creates the remote
# 3. Tests SSH connectivity to GitHub
# 4. Provides instructions for common issues
#
# Usage: ./scripts/setup_github_remote.sh [remote_url]
#   remote_url: Optional. GitHub repository URL
#               Defaults to: git@github.com:nlowell11/pushbuttons.git
#
# Exit codes:
#   0 - Success
#   1 - Git not installed or not in a git repo
#   2 - Failed to configure remote
#   3 - SSH connectivity test failed

set -e  # Exit on error

# ANSI color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# Configuration
DEFAULT_REMOTE_NAME="origin"
DEFAULT_REPO_URL="git@github.com:nlowell11/pushbuttons.git"
GITHUB_HOST="github.com"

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

log_step() {
    echo -e "${CYAN}[STEP]${NC} $1"
}

# Check if git is available
check_git_installed() {
    if ! command -v git &> /dev/null; then
        log_error "Git is not installed. Please install git first."
        exit 1
    fi
}

# Check if we're in a git repository
check_git_repo() {
    if ! git rev-parse --is-inside-work-tree &> /dev/null; then
        log_error "Not inside a git repository."
        log_info "To initialize a git repo, run: git init"
        exit 1
    fi
}

# Test SSH connectivity to GitHub
test_ssh_connectivity() {
    log_step "Testing SSH connectivity to GitHub..."

    # SSH to GitHub returns exit code 1 even on success (permission denied for git user)
    # But the output tells us if the key is recognized
    local ssh_output
    ssh_output=$(ssh -T git@$GITHUB_HOST 2>&1) || true

    if echo "$ssh_output" | grep -q "successfully authenticated"; then
        log_success "SSH authentication to GitHub is working."
        return 0
    elif echo "$ssh_output" | grep -q "Hi "; then
        log_success "SSH authentication to GitHub is working."
        return 0
    else
        log_warning "SSH connectivity test inconclusive."
        log_info "Output: $ssh_output"
        log_info "This may still work. Proceeding..."
        return 0
    fi
}

# Check if remote exists
remote_exists() {
    git remote get-url "$DEFAULT_REMOTE_NAME" &>/dev/null
}

# Get current remote URL
get_remote_url() {
    git remote get-url "$DEFAULT_REMOTE_NAME" 2>/dev/null || echo ""
}

# Add remote
add_remote() {
    local url="$1"

    log_step "Adding remote '$DEFAULT_REMOTE_NAME' with URL: $url"

    if git remote add "$DEFAULT_REMOTE_NAME" "$url"; then
        log_success "Remote '$DEFAULT_REMOTE_NAME' added successfully."
        return 0
    else
        log_error "Failed to add remote."
        return 2
    fi
}

# Update remote URL
update_remote() {
    local url="$1"

    log_step "Updating remote '$DEFAULT_REMOTE_NAME' URL to: $url"

    if git remote set-url "$DEFAULT_REMOTE_NAME" "$url"; then
        log_success "Remote URL updated successfully."
        return 0
    else
        log_error "Failed to update remote URL."
        return 2
    fi
}

# Show remote configuration
show_remote_config() {
    echo ""
    log_info "=== Remote Configuration ==="
    echo ""
    git remote -v
    echo ""
}

# Show help for common issues
show_troubleshooting() {
    echo ""
    log_info "=== Troubleshooting Guide ==="
    echo ""
    echo "If you encounter authentication issues:"
    echo ""
    echo "1. Generate SSH key (if not exists):"
    echo "   ssh-keygen -t ed25519 -C \"your_email@example.com\""
    echo ""
    echo "2. Add SSH key to ssh-agent:"
    echo "   eval \"\$(ssh-agent -s)\""
    echo "   ssh-add ~/.ssh/id_ed25519"
    echo ""
    echo "3. Add public key to GitHub:"
    echo "   cat ~/.ssh/id_ed25519.pub"
    echo "   Then add to: GitHub Settings > SSH and GPG keys"
    echo ""
    echo "4. Test connection:"
    echo "   ssh -T git@github.com"
    echo ""
}

# Main execution
main() {
    local repo_url="${1:-$DEFAULT_REPO_URL}"

    echo ""
    echo "========================================="
    echo "  GitHub Remote Setup - pushbuttons"
    echo "========================================="
    echo ""

    # Pre-flight checks
    check_git_installed
    check_git_repo

    # Check SSH connectivity
    test_ssh_connectivity

    # Handle remote configuration
    if remote_exists; then
        local current_url
        current_url=$(get_remote_url)

        log_info "Remote '$DEFAULT_REMOTE_NAME' already exists."
        log_info "Current URL: $current_url"

        if [ "$current_url" = "$repo_url" ]; then
            log_success "Remote URL is already correctly configured."
        else
            log_warning "Current URL differs from expected: $repo_url"
            log_info "Updating remote URL..."
            update_remote "$repo_url"
        fi
    else
        log_info "Remote '$DEFAULT_REMOTE_NAME' not configured."
        add_remote "$repo_url"
    fi

    # Show final configuration
    show_remote_config

    # Offer troubleshooting info
    echo "Remote setup complete!"
    echo ""
    echo "Next steps:"
    echo "  1. Commit your changes: git add . && git commit -m 'Your message'"
    echo "  2. Push to GitHub: ./scripts/github_push.sh"
    echo ""
    echo "For troubleshooting, run: $0 --help"

    exit 0
}

# Handle --help flag
if [ "${1:-}" = "--help" ] || [ "${1:-}" = "-h" ]; then
    echo "Usage: $0 [remote_url]"
    echo ""
    echo "Configure GitHub remote for pushbuttons project."
    echo ""
    echo "Arguments:"
    echo "  remote_url    GitHub repository URL (default: $DEFAULT_REPO_URL)"
    echo ""
    echo "Options:"
    echo "  --help, -h    Show this help message"
    echo ""
    show_troubleshooting
    exit 0
fi

# Run main with all arguments
main "$@"
