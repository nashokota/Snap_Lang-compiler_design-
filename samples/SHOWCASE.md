# SnapLang Showcase Cases

These samples are designed to demonstrate the compiler's parser and semantic diagnostics.

## Valid programs
- showcase_01_types_and_literals.snap
- showcase_02_operators.snap
- showcase_03_io_and_scope.snap
- showcase_04_functions.snap
- showcase_05_control_flow.snap
- showcase_06_ladder_condition.snap

## Semantic error demos
- showcase_07_semantic_assignment_errors.snap
- showcase_08_semantic_function_errors.snap
- showcase_09_semantic_loop_errors.snap

## Syntax error demo
- showcase_10_syntax_error.snap

## Run all showcase files (PowerShell)

```powershell
Get-ChildItem .\samples\showcase_*.snap | ForEach-Object {
  Write-Host "`n=== $($_.Name) ==="
  .\snapc.exe $_.FullName
  Write-Host "ExitCode=$LASTEXITCODE"
}
```
