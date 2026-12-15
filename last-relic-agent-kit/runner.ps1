@(
"model: 'ollama_chat/qwen2.5-coder:7b'"
"read:"
"  - AGENTS.md"
"auto-commits: true"
"check-update: false"
) | Set-Content -Encoding ascii .aider.conf.yml

(Get-Content runner.ps1) -replace 'aider --yes-always', 'aider --model ollama_chat/qwen2.5-coder:7b --yes-always' | Set-Content -Encoding ascii runner.ps1

$env:OLLAMA_API_BASE = "http://127.0.0.1:11434"
.\runner.ps1