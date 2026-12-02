# File: scripts/register-runner.ps1
# Purpose: Safe placeholder commands for installing/registering GitLab Runner
# Author: Цимбалюк Р. І.

# Install GitLab Runner (example, run as administrator)
# choco install gitlab-runner

# Register runner with placeholder token (replace via CI/CD variables, never commit real token)
# gitlab-runner register `
#   --url "https://gitlab.example.com/" `
#   --registration-token "<RUNNER_REGISTRATION_TOKEN>" `
#   --executor "docker" `
#   --docker-image "node:20-alpine" `
#   --description "lab7-runner"

# Start service
# gitlab-runner run

Write-Host "Placeholder runner registration script. No real token used."

# End of file: scripts/register-runner.ps1