#include <opencv2/opencv.hpp>
#include <pthread.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace cv;
using namespace std;

// OMR template settings. Generated sheets use exactly this layout.
static const int SHEET_WIDTH = 1000;
static const int SHEET_HEIGHT = 1400;
static const int QUESTION_COUNT = 20;
static const int OPTION_COUNT = 4;
static const char OPTIONS[OPTION_COUNT] = {'A', 'B', 'C', 'D'};
static const int OPTION_X[OPTION_COUNT] = {480, 570, 660, 750};
static const int FIRST_QUESTION_Y = 250;
static const int QUESTION_GAP = 45;
static const int BUBBLE_RADIUS = 16;
static const double FILLED_THRESHOLD = 0.28;

struct SheetResult {
    string filename;
    vector<char> answers;
    int score = 0;
    int unanswered = 0;
    int multiple_marks = 0;
    bool image_read_error = false;
    bool needs_review = false;
};

struct WorkQueue {
    vector<fs::path> files;
    vector<SheetResult> results;
    size_t next_index = 0;
    pthread_mutex_t mutex;
    vector<char> answer_key;
};

static string csvEscape(const string& value) {
    string out = "\"";
    for (char c : value) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

static bool isImageFile(const fs::path& p) {
    string ext = p.extension().string();
    transform(ext.begin(), ext.end(), ext.begin(),
              [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" ||
           ext == ".bmp" || ext == ".tif" || ext == ".tiff";
}

static vector<char> loadAnswerKey(const fs::path& keyPath) {
    ifstream in(keyPath);
    if (!in) throw runtime_error("Cannot open answer key: " + keyPath.string());

    string line, combined;
    while (getline(in, line)) {
        for (char c : line) {
            if (!isspace(static_cast<unsigned char>(c))) {
                combined += static_cast<char>(toupper(static_cast<unsigned char>(c)));
            }
        }
    }

    vector<char> key;
    for (char c : combined) {
        if (c == 'A' || c == 'B' || c == 'C' || c == 'D') key.push_back(c);
    }

    if (key.size() != QUESTION_COUNT) {
        throw runtime_error("Answer key must contain exactly 20 answers (A/B/C/D).");
    }
    return key;
}

static double bubbleFillRatio(const Mat& binary, int centerX, int centerY) {
    // Measure dark pixels inside the bubble, excluding the printed outer ring.
    Mat mask = Mat::zeros(binary.size(), CV_8UC1);
    circle(mask, Point(centerX, centerY), 9, Scalar(255), FILLED);
    Mat inside;
    bitwise_and(binary, mask, inside);
    int darkPixels = countNonZero(inside);
    int area = countNonZero(mask);
    return area == 0 ? 0.0 : static_cast<double>(darkPixels) / area;
}

static SheetResult processSheet(const fs::path& file, const vector<char>& key) {
    SheetResult result;
    result.filename = file.filename().string();
    result.answers.assign(QUESTION_COUNT, '?');

    Mat image = imread(file.string(), IMREAD_COLOR);
    if (image.empty()) {
        result.image_read_error = true;
        result.needs_review = true;
        return result;
    }

    // MVP assumption: all answer sheets use the supplied template and are aligned.
    resize(image, image, Size(SHEET_WIDTH, SHEET_HEIGHT));
    Mat gray, blurred, binary;
    cvtColor(image, gray, COLOR_BGR2GRAY);
    GaussianBlur(gray, blurred, Size(3, 3), 0);
    threshold(blurred, binary, 160, 255, THRESH_BINARY_INV);

    for (int q = 0; q < QUESTION_COUNT; ++q) {
        int y = FIRST_QUESTION_Y + q * QUESTION_GAP;
        vector<int> marked;
        for (int option = 0; option < OPTION_COUNT; ++option) {
            double ratio = bubbleFillRatio(binary, OPTION_X[option], y);
            if (ratio >= FILLED_THRESHOLD) marked.push_back(option);
        }

        if (marked.empty()) {
            result.answers[q] = '?';
            result.unanswered++;
            result.needs_review = true;
        } else if (marked.size() > 1) {
            result.answers[q] = '*';
            result.multiple_marks++;
            result.needs_review = true;
        } else {
            char selected = OPTIONS[marked[0]];
            result.answers[q] = selected;
            if (selected == key[q]) result.score++;
        }
    }
    return result;
}

static void* worker(void* raw) {
    WorkQueue* queue = static_cast<WorkQueue*>(raw);
    while (true) {
        size_t index;
        pthread_mutex_lock(&queue->mutex);
        if (queue->next_index >= queue->files.size()) {
            pthread_mutex_unlock(&queue->mutex);
            break;
        }
        index = queue->next_index++;
        pthread_mutex_unlock(&queue->mutex);

        // Each worker writes to a distinct result slot.
        queue->results[index] = processSheet(queue->files[index], queue->answer_key);
    }
    return nullptr;
}

static void generateSampleSheet(const fs::path& outputPath,
                                const vector<char>& answers,
                                bool addMultipleMark = false) {
    Mat sheet(SHEET_HEIGHT, SHEET_WIDTH, CV_8UC3, Scalar(255, 255, 255));
    putText(sheet, "OMRGRADER - SAMPLE ANSWER SHEET", Point(220, 75),
            FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 0, 0), 2);
    putText(sheet, "Use this fixed template for the project demo",
            Point(250, 120), FONT_HERSHEY_SIMPLEX, 0.65, Scalar(0, 0, 0), 1);

    for (int q = 0; q < QUESTION_COUNT; ++q) {
        int y = FIRST_QUESTION_Y + q * QUESTION_GAP;
        putText(sheet, "Q" + to_string(q + 1), Point(340, y + 6),
                FONT_HERSHEY_SIMPLEX, 0.55, Scalar(0, 0, 0), 1);

        for (int option = 0; option < OPTION_COUNT; ++option) {
            circle(sheet, Point(OPTION_X[option], y), BUBBLE_RADIUS,
                   Scalar(0, 0, 0), 2);
            putText(sheet, string(1, OPTIONS[option]),
                    Point(OPTION_X[option] - 7, y + 5),
                    FONT_HERSHEY_SIMPLEX, 0.35, Scalar(0, 0, 0), 1);
        }

        char selected = answers[q];
        for (int option = 0; option < OPTION_COUNT; ++option) {
            if (OPTIONS[option] == selected) {
                circle(sheet, Point(OPTION_X[option], y), 9,
                       Scalar(0, 0, 0), FILLED);
            }
        }
        if (addMultipleMark && q == 4) {
            circle(sheet, Point(OPTION_X[1], y), 9, Scalar(0, 0, 0), FILLED);
        }
    }
    imwrite(outputPath.string(), sheet);
}

static void generateSamples() {
    fs::create_directories("data/answer_sheets");
    vector<vector<char>> samples = {
        {'A','B','C','D','A','B','C','D','A','B','C','D','A','B','C','D','A','B','C','D'},
        {'A','A','C','D','B','B','C','D','A','B','A','D','A','B','C','D','A','B','C','D'},
        {'B','B','C','A','A','B','C','D','A','B','C','D','A','B','C','D','A','B','C','D'},
        {'A','B','C','D','A','B','C','D','A','B','C','D','A','B','C','D','A','B','C','D'}
    };
    for (size_t i = 0; i < samples.size(); ++i) {
        string name = "student_" + to_string(i + 1) + ".png";
        generateSampleSheet(fs::path("data/answer_sheets") / name, samples[i], i == 3);
    }
    cout << "Generated 4 sample sheets in data/answer_sheets\n";
    cout << "Note: student_4 contains a deliberate multiple mark for manual review.\n";
}

static void writeCsvReports(const vector<SheetResult>& results,
                            const vector<char>& key) {
    fs::create_directories("output");
    ofstream resultCsv("output/results.csv");
    resultCsv << "student_file,score,total_questions,status,unanswered,multiple_marks,detected_answers\n";

    ofstream reviewCsv("output/manual_review.csv");
    reviewCsv << "student_file,reason\n";

    vector<int> correct(QUESTION_COUNT, 0), incorrect(QUESTION_COUNT, 0), review(QUESTION_COUNT, 0);

    for (const auto& r : results) {
        string answers;
        for (char a : r.answers) answers += a;

        string status = r.needs_review ? "MANUAL_REVIEW" : "OK";
        resultCsv << csvEscape(r.filename) << "," << r.score << "," << QUESTION_COUNT
                  << "," << status << "," << r.unanswered << ","
                  << r.multiple_marks << "," << answers << "\n";

        if (r.needs_review) {
            string reason = r.image_read_error ? "Image could not be opened"
                         : (r.multiple_marks > 0 ? "Multiple bubbles marked"
                         : "One or more questions unanswered/unclear");
            reviewCsv << csvEscape(r.filename) << "," << csvEscape(reason) << "\n";
        }

        if (!r.image_read_error) {
            for (int q = 0; q < QUESTION_COUNT; ++q) {
                char a = r.answers[q];
                if (a == '?' || a == '*') review[q]++;
                else if (a == key[q]) correct[q]++;
                else incorrect[q]++;
            }
        }
    }

    ofstream statsCsv("output/question_stats.csv");
    statsCsv << "question,correct,incorrect,manual_review\n";
    for (int q = 0; q < QUESTION_COUNT; ++q) {
        statsCsv << (q + 1) << "," << correct[q] << ","
                 << incorrect[q] << "," << review[q] << "\n";
    }

    cout << "\nReports saved:\n"
         << "  output/results.csv\n"
         << "  output/manual_review.csv\n"
         << "  output/question_stats.csv\n";
}

int main(int argc, char* argv[]) {
    try {
        fs::path inputDir = "data/answer_sheets";
        fs::path keyPath = "data/answer_key/answer_key.txt";
        int threadCount = 4;

        for (int i = 1; i < argc; ++i) {
            string arg = argv[i];

            if (arg == "--help" || arg == "-h") {
                cout << "OMRGrader - Pthreads Thread Pool\n\n"
                     << "Usage:\n"
                     << "  omrgrader.exe [options]\n\n"
                     << "Options:\n"
                     << "  --input <folder>    Folder containing answer-sheet images\n"
                     << "  --threads <number>  Number of worker threads (minimum 1)\n"
                     << "  --key <file>        Answer-key text file\n"
                     << "  --generate-samples  Generate the 4 default demo sheets\n"
                     << "  --help, -h          Show this help message\n\n"
                     << "Example:\n"
                     << "  omrgrader.exe --input data/benchmark/20 --threads 2\n";
                return 0;
            } else if (arg == "--generate-samples") {
                generateSamples();
                return 0;
            } else if (arg == "--input") {
                if (i + 1 >= argc) throw runtime_error("Missing folder after --input.");
                inputDir = argv[++i];
            } else if (arg == "--threads") {
                if (i + 1 >= argc) throw runtime_error("Missing number after --threads.");
                string value = argv[++i];
                size_t parsed = 0;
                threadCount = stoi(value, &parsed);
                if (parsed != value.size() || threadCount < 1)
                    throw runtime_error("Thread count must be a positive integer.");
            } else if (arg == "--key") {
                if (i + 1 >= argc) throw runtime_error("Missing file path after --key.");
                keyPath = argv[++i];
            } else {
                throw runtime_error("Unknown option: " + arg + ". Use --help for options.");
            }
        }

        if (!fs::exists(inputDir) || !fs::is_directory(inputDir))
            throw runtime_error("Input folder does not exist: " + inputDir.string());

        vector<char> answerKey = loadAnswerKey(keyPath);

        WorkQueue queue;
        queue.answer_key = answerKey;
        for (const auto& entry : fs::directory_iterator(inputDir)) {
            if (entry.is_regular_file() && isImageFile(entry.path()))
                queue.files.push_back(entry.path());
        }
        sort(queue.files.begin(), queue.files.end());

        if (queue.files.empty()) {
            cout << "No supported image sheets found in " << inputDir.string() << ".\n";
            return 0;
        }

        queue.results.resize(queue.files.size());
        pthread_mutex_init(&queue.mutex, nullptr);

        threadCount = min(threadCount, static_cast<int>(queue.files.size()));
        vector<pthread_t> threads(threadCount);

        cout << "OMRGrader - Pthreads Thread Pool\n";
        cout << "Input folder: " << inputDir.string() << "\n";
        cout << "Sheets: " << queue.files.size()
             << " | Worker threads: " << threadCount << "\n\n";

        for (int i = 0; i < threadCount; ++i) {
            int rc = pthread_create(&threads[i], nullptr, worker, &queue);
            if (rc != 0) {
                for (int j = 0; j < i; ++j) pthread_join(threads[j], nullptr);
                pthread_mutex_destroy(&queue.mutex);
                throw runtime_error("Could not create worker thread.");
            }
        }
        for (int i = 0; i < threadCount; ++i) pthread_join(threads[i], nullptr);
        pthread_mutex_destroy(&queue.mutex);

        for (const auto& r : queue.results) {
            cout << r.filename << " | Score: " << r.score << "/" << QUESTION_COUNT
                 << " | " << (r.needs_review ? "MANUAL REVIEW" : "OK") << "\n";
        }

        writeCsvReports(queue.results, answerKey);
    } catch (const exception& ex) {
        cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
