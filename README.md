# OMRGrader Web Application

A web-based front end for the existing C++17 / OpenCV / Pthreads OMR grading engine. Flask handles browser uploads and API requests; the C++ program performs the actual parallel sheet processing.

## Implemented in this package
- Dashboard summary after grading.
- 20-answer answer-key editor with validation.
- Bulk image upload (PNG/JPG/JPEG/BMP/TIFF) and PDF page conversion (PyMuPDF).
- Configurable Pthreads worker count (1–64).
- Student results, per-question statistics and manual-review queue.
- Downloadable Excel-compatible CSV reports.
- Demo-sheet generation using the C++ engine.
- Basic automated Flask/API validation tests.

## Important detector limitation
The included C++ detector is designed for the project's fixed 20-question, A/B/C/D template and aligned scans. It resizes images to a fixed size and samples known bubble coordinates. It does not yet perform automatic deskew/perspective correction, detect arbitrary answer-sheet templates, or robustly handle faint marks. PDF pages are converted to images; PDF itself is not interpreted by the C++ engine. Treat this as a course-project web MVP, not a universal OMR product.

## 1. Build the C++ engine (Windows)
You need MSYS2 UCRT64, G++, pthread support and OpenCV 5 installed. From the project root, in PowerShell:

```powershell
g++ -std=c++17 -IC:/msys64/ucrt64/include/opencv5 src/main.cpp -o omrgrader.exe -pthread -LC:/msys64/ucrt64/lib -lopencv_core -lopencv_imgproc -lopencv_imgcodecs
```

Confirm `omrgrader.exe` appears in the project root. Keep the MSYS2 UCRT64 runtime DLLs available on PATH (normally `C:\msys64\ucrt64\bin`).

## 2. Start the web application
Open PowerShell in this folder:

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
python app.py
```

Open `http://127.0.0.1:5000` in your browser. If PowerShell blocks activation, run `Set-ExecutionPolicy -Scope Process Bypass` for that terminal and activate again.

## 3. Demo workflow
1. Save the 20-answer key in Answer Key Editor.
2. Choose image files or a PDF and click Upload Files; OR click Generate 4 Demo Sheets.
3. Select 1, 2, 4 or 8 worker threads.
4. Click Start Grading.
5. Review student results, question statistics and manual review.
6. Download the three CSV exports and open them in Excel.

Uploading a new batch replaces the previous batch in `data/answer_sheets`.

## 4. Tests
Install dependencies first, then:

```powershell
pytest -q
```

These tests cover answer-key validation and basic web/API behavior. They are not a substitute for end-to-end testing with real scanned sheets.

## 5. Recommended manual test plan
| Test | Action | Expected result |
|---|---|---|
| T01 | Enter 20 valid A/B/C/D answers | Key saves successfully |
| T02 | Enter fewer than 20 answers | Validation error |
| T03 | Enter an invalid letter | Validation error |
| T04 | Upload supported aligned images | Files accepted |
| T05 | Upload PDF | Each PDF page converted to an image |
| T06 | Generate demo sheets and grade with 1 thread | Four sample sheets processed |
| T07 | Grade same batch with 2 or 4 threads | Same scores and statuses |
| T08 | Inspect student_4 demo sheet | Manual-review flag for multiple mark |
| T09 | Download all CSV exports | Files open in Excel |
| T10 | Upload unsupported file type | Clear error message |

For correctness, compare the results from 1, 2 and 4 threads. The output should be identical. For performance evaluation, run the same batch at 1, 2, 4 and 8 threads, record elapsed time, repeat at least three times, and report average time. Use at least three batch sizes (e.g. 10, 50, 100 sheets) if you can generate/acquire enough valid sheets. Do not claim speedup until measured.

## 6. GitHub upload (beginner steps)
1. Create/sign in to GitHub at https://github.com.
2. Click **New repository**. Name it `OMRGrader-Pthreads`, choose Public if your instructor needs a public link, and create it. Do not initialize with another README if you plan to push this folder as-is.
3. Install Git for Windows if `git --version` is not recognized.
4. Open PowerShell in the project root and run:

```powershell
git init
git add .
git status
git commit -m "Initial OMRGrader web application"
git branch -M main
git remote add origin https://github.com/YOUR-USERNAME/OMRGrader-Pthreads.git
git push -u origin main
```

Replace `YOUR-USERNAME` with your GitHub username. The `.gitignore` excludes virtual environments, generated uploads/results and the compiled executable; your instructor can build the engine using the README command. Do not upload private student scans or personal data.

After push, copy the repository URL from your browser and share it with your instructor. GitHub stores the source code; it does not automatically host/run this Flask app. For a live demo, run it locally using the steps above. Public deployment requires a separate hosting setup and a compatible C++/OpenCV runtime.

## Architecture
Browser UI (HTML/CSS/JS) → Flask API → uploaded image batch + answer key → C++ OpenCV processing → Pthreads worker pool → CSV reports → dashboard and downloads.
