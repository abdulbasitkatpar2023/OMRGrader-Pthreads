# Architecture and UI Design

## System architecture
```mermaid
flowchart TD
  U[User / Browser] --> UI[HTML CSS JavaScript Dashboard]
  UI --> API[Flask REST API]
  API --> KEY[Answer Key File]
  API --> UP[Uploaded Image Batch]
  API --> ENG[C++ OpenCV Engine]
  ENG --> Q[Shared Work Queue + Mutex]
  Q --> T1[Pthreads Worker 1]
  Q --> T2[Pthreads Worker 2]
  Q --> TN[Pthreads Worker N]
  T1 --> CSV[CSV Reports]
  T2 --> CSV
  TN --> CSV
  CSV --> API
  API --> UI
```

## Parallel decomposition
The application uses sheet-level data decomposition. Each answer sheet is an independent work item. Worker threads lock the queue briefly to claim the next sheet, release the mutex, process the image, then write to their own result slot. The main thread joins all workers and creates aggregate CSV reports. Raw image processing is not performed while holding the queue mutex.

## Communication pattern
Shared-memory communication: workers access a shared work queue and answer key. A pthread mutex protects the next-work index. Each worker writes to a distinct result array index, avoiding simultaneous writes to the same result.

## UI mockup description
The dashboard includes: (1) four summary cards, (2) answer-key editor, (3) bulk upload panel, (4) worker-count selector and run button, (5) results table, (6) question-statistics panel, and (7) manual-review queue. The implemented web page is the working UI mockup.
