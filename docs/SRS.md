# Software Requirements Specification — OMRGrader

## 1. Purpose
OMRGrader is a course-project web application for grading batches of multiple-choice answer sheets using a C++ OpenCV processing engine and Pthreads worker pool.

## 2. Scope and assumptions
The current detector supports the supplied fixed 20-question, four-option (A–D) template. Input scans must be aligned and use the expected bubble coordinates. PDF pages are rasterized to images before processing. The application is an academic prototype, not a general-purpose OMR product.

## 3. Functional requirements
| ID | Requirement |
|---|---|
| FR-01 | The system shall read and save an answer key containing exactly 20 valid options (A, B, C or D). |
| FR-02 | The system shall accept multiple supported image files and PDF files. |
| FR-03 | The system shall convert each PDF page into an image before grading. |
| FR-04 | The system shall process answer sheets using a configurable Pthreads worker count. |
| FR-05 | The system shall detect a single marked option, a blank response, or multiple marked options for each question. |
| FR-06 | The system shall calculate each sheet's score out of 20. |
| FR-07 | The system shall flag uncertain, blank, multiple-mark and unreadable sheets for manual review. |
| FR-08 | The system shall display student results in a web table. |
| FR-09 | The system shall display per-question correct, incorrect and manual-review statistics. |
| FR-10 | The system shall export results, manual-review records and question statistics as CSV files. |
| FR-11 | The system shall provide sample sheets for demonstration/testing. |

## 4. Non-functional requirements
- Usability: a user can operate the workflow through a browser dashboard.
- Performance: independent sheets are processed concurrently by worker threads.
- Correctness: output scores must be consistent across thread counts.
- Reliability: invalid answer keys and unsupported uploads return clear errors.
- Portability: Windows setup is documented; dependencies are listed.
- Maintainability: UI, Flask API, C++ engine and tests are separated.

## 5. Users and use cases
**Instructor/operator:** configure answer key, upload batch, select thread count, run grading, review flagged sheets and export reports.

## 6. Out of scope / limitations
Automatic perspective correction, arbitrary answer-sheet templates, handwritten name recognition, cloud authentication, multi-user roles and production deployment are not implemented.
