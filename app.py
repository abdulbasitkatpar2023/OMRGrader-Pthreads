from flask import Flask, render_template, request, jsonify, send_from_directory
from pathlib import Path
from werkzeug.utils import secure_filename
import subprocess, csv, io, os, shutil

BASE = Path(__file__).resolve().parent
UPLOAD_DIR = BASE / 'data' / 'answer_sheets'
OUTPUT_DIR = BASE / 'output'
KEY_FILE = BASE / 'data' / 'answer_key' / 'answer_key.txt'
EXE = BASE / 'omrgrader.exe'
ALLOWED_IMAGES = {'.png', '.jpg', '.jpeg', '.bmp', '.tif', '.tiff'}
app = Flask(__name__)
app.config['MAX_CONTENT_LENGTH'] = 50 * 1024 * 1024


def validate_key(value):
    cleaned = ''.join(value.upper().split())
    if len(cleaned) != 20 or any(ch not in 'ABCD' for ch in cleaned):
        raise ValueError('Answer key must contain exactly 20 answers using A, B, C, or D.')
    return cleaned


def ensure_engine():
    if not EXE.exists():
        raise RuntimeError('C++ engine not found. Build src/main.cpp first; see README.md.')


def clear_dir(path):
    path.mkdir(parents=True, exist_ok=True)
    for item in path.iterdir():
        if item.is_file() or item.is_symlink(): item.unlink()
        elif item.is_dir(): shutil.rmtree(item)


def read_csv(name):
    path = OUTPUT_DIR / name
    if not path.exists(): return []
    with path.open(newline='', encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))


def convert_pdf(pdf_path):
    try:
        import fitz
    except ImportError:
        raise RuntimeError('PDF support requires PyMuPDF. Run: pip install pymupdf')
    doc = fitz.open(pdf_path)
    saved = []
    for i, page in enumerate(doc, start=1):
        pix = page.get_pixmap(matrix=fitz.Matrix(2, 2), alpha=False)
        name = f'{Path(pdf_path).stem}_page_{i}.png'
        pix.save(UPLOAD_DIR / name)
        saved.append(name)
    doc.close()
    return saved


@app.get('/')
def index():
    return render_template('index.html')

@app.get('/api/status')
def status():
    return jsonify({'engine_ready': EXE.exists(), 'answer_key': KEY_FILE.read_text().strip() if KEY_FILE.exists() else ''})

@app.post('/api/answer-key')
def save_key():
    data = request.get_json(silent=True) or {}
    try: key = validate_key(data.get('answer_key', ''))
    except ValueError as e: return jsonify({'error': str(e)}), 400
    KEY_FILE.parent.mkdir(parents=True, exist_ok=True)
    KEY_FILE.write_text(key + '\n', encoding='utf-8')
    return jsonify({'message': 'Answer key saved successfully.', 'answer_key': key})

@app.post('/api/upload')
def upload():
    files = request.files.getlist('files')
    if not files or not any(f.filename for f in files): return jsonify({'error':'Select at least one image or PDF file.'}), 400
    clear_dir(UPLOAD_DIR)
    accepted=[]
    try:
        for f in files:
            if not f.filename: continue
            original=secure_filename(f.filename)
            ext=Path(original).suffix.lower()
            if ext == '.pdf':
                temp=BASE/'uploads'/original
                f.save(temp)
                accepted.extend(convert_pdf(temp))
                temp.unlink(missing_ok=True)
            elif ext in ALLOWED_IMAGES:
                target=UPLOAD_DIR/original
                f.save(target)
                accepted.append(original)
            else:
                return jsonify({'error':f'Unsupported file type: {original}'}), 400
    except Exception as e:
        return jsonify({'error':str(e)}), 400
    return jsonify({'message':f'{len(accepted)} sheet image(s) ready for grading.', 'files':accepted})

@app.post('/api/demo')
def demo():
    try:
        ensure_engine(); clear_dir(UPLOAD_DIR)
        run=subprocess.run([str(EXE),'--generate-samples'],cwd=BASE,capture_output=True,text=True,timeout=60)
        if run.returncode: return jsonify({'error':run.stderr or run.stdout}),500
        return jsonify({'message':'Four sample sheets generated. You can now run grading.'})
    except Exception as e: return jsonify({'error':str(e)}),500

@app.post('/api/grade')
def grade():
    data=request.get_json(silent=True) or {}
    try:
        ensure_engine()
        key=validate_key(KEY_FILE.read_text())
        threads=int(data.get('threads',4))
        if not 1 <= threads <= 64: raise ValueError('Thread count must be between 1 and 64.')
        images=[p for p in UPLOAD_DIR.iterdir() if p.is_file() and p.suffix.lower() in ALLOWED_IMAGES]
        if not images: raise ValueError('Upload answer sheets or generate sample sheets first.')
        clear_dir(OUTPUT_DIR)
        run=subprocess.run([str(EXE),'--threads',str(threads)],cwd=BASE,capture_output=True,text=True,timeout=300)
        if run.returncode: raise RuntimeError(run.stderr or run.stdout or 'Grading engine failed.')
        results=read_csv('results.csv'); reviews=read_csv('manual_review.csv'); stats=read_csv('question_stats.csv')
        scores=[int(r['score']) for r in results]
        return jsonify({'message':'Grading completed successfully.','console':run.stdout,'results':results,'reviews':reviews,'stats':stats,
            'summary':{'total':len(results),'review':len(reviews),'graded':len(results)-len(reviews),'average':round(sum(scores)/len(scores),2) if scores else 0,'threads':threads}})
    except Exception as e: return jsonify({'error':str(e)}),400

@app.get('/exports/<path:filename>')
def exports(filename):
    if filename not in {'results.csv','manual_review.csv','question_stats.csv'}: return 'Not found',404
    return send_from_directory(OUTPUT_DIR,filename,as_attachment=True)

if __name__ == '__main__':
    app.run(host='127.0.0.1',port=5000,debug=True)
