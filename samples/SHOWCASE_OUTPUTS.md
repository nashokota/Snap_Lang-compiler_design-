# Showcase Compiler Outputs

Generated on: 2026-03-30

| Sample | Exit Code | Output File |
|---|---:|---|
| showcase_01_types_and_literals.snap | 0 | samples/outputs/showcase_01_types_and_literals.out.txt |
| showcase_02_operators.snap | 0 | samples/outputs/showcase_02_operators.out.txt |
| showcase_03_io_and_scope.snap | 0 | samples/outputs/showcase_03_io_and_scope.out.txt |
| showcase_04_functions.snap | 0 | samples/outputs/showcase_04_functions.out.txt |
| showcase_05_control_flow.snap | 0 | samples/outputs/showcase_05_control_flow.out.txt |
| showcase_06_ladder_condition.snap | 0 | samples/outputs/showcase_06_ladder_condition.out.txt |
| showcase_07_semantic_assignment_errors.snap | 0 | samples/outputs/showcase_07_semantic_assignment_errors.out.txt |
| showcase_08_semantic_function_errors.snap | 0 | samples/outputs/showcase_08_semantic_function_errors.out.txt |
| showcase_09_semantic_loop_errors.snap | 0 | samples/outputs/showcase_09_semantic_loop_errors.out.txt |
| showcase_10_syntax_error.snap | 1 | samples/outputs/showcase_10_syntax_error.out.txt |

Run command used:
```powershell
Get-ChildItem .\samples\showcase_*.snap | Sort-Object Name | ForEach-Object { .\snapc.exe $_.FullName }
```
