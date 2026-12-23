import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from app import app, validate_key
import pytest

def test_valid_answer_key():
    assert validate_key(' abcd ' * 5) == 'ABCD' * 5

def test_invalid_answer_key_length():
    with pytest.raises(ValueError): validate_key('ABCD')

def test_invalid_answer_key_character():
    with pytest.raises(ValueError): validate_key('ABCE' * 5)

def test_dashboard_loads():
    app.config['TESTING'] = True
    client = app.test_client()
    response = client.get('/')
    assert response.status_code == 200
    assert b'OMRGrader' in response.data

def test_answer_key_api_rejects_invalid():
    app.config['TESTING'] = True
    response = app.test_client().post('/api/answer-key', json={'answer_key':'ABC'})
    assert response.status_code == 400
