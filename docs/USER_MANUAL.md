# OMRGrader User Manual

## Start the application
1. Build `omrgrader.exe` using the command in the root README.
2. Install Python requirements: `pip install -r requirements.txt`.
3. Start the server: `python app.py`.
4. Open `http://127.0.0.1:5000` in a browser.

## Grade answer sheets
1. Enter exactly 20 correct answers (A/B/C/D) and save the key.
2. Upload supported images or a PDF. Uploading a new batch replaces the previous batch. For a quick demonstration, use Generate 4 Demo Sheets.
3. Select the worker-thread count.
4. Click Start Grading.
5. Review student scores, per-question statistics and the manual-review queue.
6. Download the three CSV reports and open them in Excel.

## Interpret statuses
- OK: no blank or multiple-mark response was detected.
- MANUAL_REVIEW: at least one blank, multiple-mark or unreadable response needs human checking.

## Known limitations
Use the provided aligned answer-sheet template. Skewed, rotated, faint, cropped or different-layout sheets may be misread. Always manually verify flagged sheets and spot-check a sample of sheets before relying on scores.
