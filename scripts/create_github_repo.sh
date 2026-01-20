#!/bin/bash
#
# create_github_repo.sh - Create GitHub repository via API
#
# This script creates a new GitHub repository using the GitHub API.
# Requires a GitHub personal access token with 'repo' scope.
#
# Usage: ./scripts/create_github_repo.sh [repo_name] [--private]
#   repo_name: Repository name (default: pushbuttons)
#   --private: Create as private repository (default: public)
#
# Environment:
#   GITHUB_TOKEN: Personal access token (required)
#   GITHUB_USER:  GitHub username (optional, auto-detected if not set)
#
# Exit codes:
#   0 - Success (repository created or already exists)
#   1 - Missing dependencies
#   2 - Missing GITHUB_TOKEN
#   3 - API request failed
#   4 - Repository creation failed

set -e  # Exit on error

# ANSI color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# Configuration
DEFAULT_REPO_NAME="pushbuttons"
DEFAULT_DESCRIPTION="PushButton library - GPIO button handling with debouncing for embedded systems"
GITHUB_API_URL="https://api.github.com"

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

# Check dependencies
check_dependencies() {
    log_step "Checking dependencies..."

    if ! command -v curl &> /dev/null; then
        log_error "curl is required but not installed."
        exit 1
    fi

    if ! command -v jq &> /dev/null; then
        log_warning "jq not found - JSON parsing will be limited"
        HAS_JQ=false
    else
        HAS_JQ=true
    fi

    log_info "Dependencies OK"
}

# Check for GitHub token
check_token() {
    log_step "Checking GitHub authentication..."

    if [ -z "${GITHUB_TOKEN:-}" ]; then
        log_error "GITHUB_TOKEN environment variable is not set."
        echo ""
        echo "To set up authentication:"
        echo "1. Go to: https://github.com/settings/tokens"
        echo "2. Generate a new token with 'repo' scope"
        echo "3. Export it: export GITHUB_TOKEN='your_token_here'"
        echo ""
        exit 2
    fi

    log_info "GitHub token found"
}

# Get GitHub username from token
get_github_user() {
    if [ -n "${GITHUB_USER:-}" ]; then
        echo "$GITHUB_USER"
        return
    fi

    log_step "Detecting GitHub username..."

    local response
    response=$(curl -s -H "Authorization: token $GITHUB_TOKEN" \
        "$GITHUB_API_URL/user" 2>/dev/null) || {
        log_error "Failed to get user info from GitHub API"
        exit 3
    }

    local username
    if [ "$HAS_JQ" = true ]; then
        username=$(echo "$response" | jq -r '.login // empty')
    else
        username=$(echo "$response" | grep -o '"login":"[^"]*"' | head -1 | cut -d'"' -f4)
    fi

    if [ -z "$username" ]; then
        log_error "Could not determine GitHub username"
        log_info "API response: $response"
        exit 3
    fi

    log_info "Detected GitHub user: $username"
    echo "$username"
}

# Check if repository exists
repo_exists() {
    local owner="$1"
    local repo="$2"

    local status_code
    status_code=$(curl -s -o /dev/null -w "%{http_code}" \
        -H "Authorization: token $GITHUB_TOKEN" \
        "$GITHUB_API_URL/repos/$owner/$repo")

    [ "$status_code" = "200" ]
}

# Create repository
create_repo() {
    local repo_name="$1"
    local is_private="$2"
    local description="$3"

    log_step "Creating repository: $repo_name"

    local private_flag="false"
    if [ "$is_private" = "true" ]; then
        private_flag="true"
    fi

    local response
    local http_code

    # Create the repository
    response=$(curl -s -w "\n%{http_code}" \
        -H "Authorization: token $GITHUB_TOKEN" \
        -H "Accept: application/vnd.github.v3+json" \
        -X POST "$GITHUB_API_URL/user/repos" \
        -d "{
            \"name\": \"$repo_name\",
            \"description\": \"$description\",
            \"private\": $private_flag,
            \"auto_init\": false
        }" 2>/dev/null)

    # Extract HTTP code from response
    http_code=$(echo "$response" | tail -1)
    response=$(echo "$response" | sed '$d')

    case "$http_code" in
        201)
            log_success "Repository created successfully!"
            return 0
            ;;
        422)
            # Repository might already exist
            if echo "$response" | grep -q "already exists"; then
                log_warning "Repository already exists."
                return 0
            fi
            log_error "Validation failed: $response"
            return 4
            ;;
        401)
            log_error "Authentication failed. Check your GITHUB_TOKEN."
            return 4
            ;;
        *)
            log_error "Unexpected response (HTTP $http_code): $response"
            return 4
            ;;
    esac
}

# Show repository info
show_repo_info() {
    local owner="$1"
    local repo="$2"

    echo ""
    log_info "=== Repository Information ==="
    echo ""
    echo "  Repository: $owner/$repo"
    echo "  SSH URL:    git@github.com:$owner/$repo.git"
    echo "  HTTPS URL:  https://github.com/$owner/$repo.git"
    echo "  Web URL:    https://github.com/$owner/$repo"
    echo ""
}

# Show help
show_help() {
    echo "Usage: $0 [repo_name] [--private]"
    echo ""
    echo "Create a new GitHub repository via the API."
    echo ""
    echo "Arguments:"
    echo "  repo_name    Repository name (default: $DEFAULT_REPO_NAME)"
    echo "  --private    Create as private repository (default: public)"
    echo ""
    echo "Environment Variables:"
    echo "  GITHUB_TOKEN Required. Personal access token with 'repo' scope."
    echo "  GITHUB_USER  Optional. GitHub username (auto-detected if not set)."
    echo ""
    echo "Examples:"
    echo "  export GITHUB_TOKEN='ghp_xxxx'"
    echo "  $0                    # Create public 'pushbuttons' repo"
    echo "  $0 myrepo             # Create public 'myrepo'"
    echo "  $0 myrepo --private   # Create private 'myrepo'"
    echo ""
}

# Main execution
main() {
    local repo_name="$DEFAULT_REPO_NAME"
    local is_private="false"

    # Parse arguments
    while [ $# -gt 0 ]; do
        case "$1" in
            --private)
                is_private="true"
                shift
                ;;
            --help|-h)
                show_help
                exit 0
                ;;
            *)
                repo_name="$1"
                shift
                ;;
        esac
    done

    echo ""
    echo "========================================="
    echo "  GitHub Repository Creator"
    echo "========================================="
    echo ""

    # Pre-flight checks
    check_dependencies
    check_token

    # Get username
    local github_user
    github_user=$(get_github_user)

    # Check if repo already exists
    log_step "Checking if repository exists..."
    if repo_exists "$github_user" "$repo_name"; then
        log_warning "Repository $github_user/$repo_name already exists!"
        show_repo_info "$github_user" "$repo_name"
        exit 0
    fi
    log_info "Repository does not exist. Creating..."

    # Create the repository
    if create_repo "$repo_name" "$is_private" "$DEFAULT_DESCRIPTION"; then
        show_repo_info "$github_user" "$repo_name"

        echo "Next steps:"
        echo "  1. Configure remote: git remote add origin git@github.com:$github_user/$repo_name.git"
        echo "  2. Push code: ./scripts/github_push.sh"
        echo ""

        exit 0
    else
        exit 4
    fi
}

# Run main with all arguments
main "$@"
