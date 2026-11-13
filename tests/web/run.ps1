$ErrorActionPreference = "Stop"
node --test (Join-Path $PSScriptRoot "core.test.mjs")
