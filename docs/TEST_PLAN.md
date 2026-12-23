# Test Plan and Results Template

## Functional test cases
| ID | Test | Expected result | Actual result | Status |
|---|---|---|---|---|
| T01 | Save 20 valid A-D answers | Key saved | Fill after run | Pending |
| T02 | Save fewer than 20 answers | Validation error | Fill after run | Pending |
| T03 | Save key with invalid character | Validation error | Fill after run | Pending |
| T04 | Upload supported image files | Files accepted | Fill after run | Pending |
| T05 | Upload PDF | Pages converted to PNG | Fill after run | Pending |
| T06 | Generate demo sheets | Four sample sheets generated | Fill after run | Pending |
| T07 | Grade with 1, 2 and 4 threads | Same results for each run | Fill after run | Pending |
| T08 | Check deliberate multiple mark | Sheet flagged for manual review | Fill after run | Pending |
| T09 | Download CSV reports | CSVs open in spreadsheet software | Fill after run | Pending |
| T10 | Upload unsupported file | Clear validation error | Fill after run | Pending |

## Automated tests
Run `pytest -q` from the project root. Current tests cover key validation, dashboard response and invalid-key API response.

## Performance evaluation
Do not invent measurements. For each batch size (e.g. 10, 50, 100 sheets), run the same batch with 1, 2, 4 and 8 threads. Repeat each configuration at least three times and record elapsed seconds. Compare the output files for correctness. Calculate:

- Speedup = T1 / Tp
- Efficiency = Speedup / p

where T1 is the one-thread execution time, Tp is execution time using p threads. Use measured averages to create graphs in the final report.

| Sheets | Threads | Run 1 (s) | Run 2 (s) | Run 3 (s) | Average (s) | Speedup | Efficiency |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 10 | 1 | | | | | 1.00 | 1.00 |
| 10 | 2 | | | | | | |
| 10 | 4 | | | | | | |
| 10 | 8 | | | | | | |
