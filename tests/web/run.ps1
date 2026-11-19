$ErrorActionPreference = "Stop"
node --test (Join-Path $PSScriptRoot "*.test.mjs")
