# Architecture & Viva Preparation Guide

## 1. Software Architecture

The project strictly separates **Core Business Logic** (`sptm_core` static library — pure Qt Core + C++17 STL, zero GUI dependency) from the **Qt Widgets GUI** (`SmartPriorityTaskManager` executable). This makes the core logic independently unit-testable via `ctest`.

```mermaid
flowchart TD
    UI["MainWindow (Qt Widgets)"] --> Model["TaskTableModel + TaskItemDelegate"]
    UI --> Charts["StatsChartWidget (QPainter)"]
    UI --> Focus["FocusTimerWidget (QTimer)"]
    UI --> Dlg["TaskDialog / AlgorithmInspectorDialog"]
    UI --> Theme["Theme (Light & Dark QSS)"]
    UI --> Mgr["TaskManager (sptm_core)"]
    Model --> Mgr
    Mgr --> Engine["PriorityEngine (Rule-Based Scoring)"]
    Mgr --> Vec["std::vector&lt;Task&gt; (Dynamic Array)"]
    Mgr --> Stacks["std::stack&lt;UndoSnapshot&gt; (Undo / Redo)"]
    Mgr --> IO["QSaveFile + QJsonDocument (JSON / CSV)"]
    Tests["test_core (CTest)"] --> Mgr
    Tests --> Engine
```

## 2. Class Responsibilities

- **`Task`** (`src/Task.h/.cpp`): Plain C++ data model containing `id`, `title`, `notes`, `category`, `tags`, `userPriority (1–5)`, `dueDate`, `completed`, `estimatedMinutes`, timestamps, and cached `PriorityBreakdown`. Handles JSON serialization (`toJson` / `fromJson`) and human-friendly due date labels.
- **`PriorityEngine`** (`src/PriorityEngine.h/.cpp`): Pure scoring engine evaluating a `Task` against a `referenceDate` using configurable `PriorityWeights`. Returns both numeric score and an explanation string so users understand *why* a task is ranked at the top.
- **`TaskManager`** (`src/TaskManager.h/.cpp`): Manages the in-memory `std::vector<Task>`, custom `std::sort` comparator, linear search filter, statistics aggregation, two-stack Undo/Redo history, live `AlgorithmMetrics` telemetry, and atomic JSON/CSV persistence.
- **`TaskTableModel` & `TaskItemDelegate`** (`src/TaskTableModel.*`, `src/TaskDelegates.*`): Qt Model-View separation with custom-painted checkboxes, pill badges, and dot indicators.
- **`StatsChartWidget`** (`src/StatsChartWidget.*`): Custom `QPainter` widgets rendering 4 live charts without external chart libraries.
- **`AlgorithmInspectorDialog`** (`src/AlgorithmInspectorDialog.*`): Displays live runtime metrics (`std::vector` capacity, `std::sort` comparison counts & microseconds, linear search scan count, `std::stack` depth) and allows live tuning of scoring weights.

## 3. Time & Space Complexity Summary

| Operation | Algorithm / Data Structure | Time Complexity | Space Complexity |
| :--- | :--- | :--- | :--- |
| Store tasks | `std::vector<Task>` | `O(1)` amortized append | `O(n)` |
| Score calculation | Rule-based `PriorityEngine::evaluate` | `O(1)` per task | `O(1)` |
| Sort tasks | `std::sort` (Introsort) | `O(n log n)` | `O(log n)` |
| Search & filter | Linear search (`matchesSearch`) | `O(n · m)` | `O(n)` output |
| Statistics | Single pass aggregation | `O(n)` | `O(c)` categories |
| Undo / Redo | Two `std::stack<UndoSnapshot>` | `O(1)` push/pop (snapshot copy `O(n)`) | `O(k · n)`, `k ≤ 40` |
| Save / Load JSON | `QJsonDocument` + `QSaveFile` | `O(n)` | `O(n)` |

## 4. Likely Viva Questions & Strong Answers

1. **Why did you use `std::vector` instead of a linked list?**
   - Tasks are frequently sorted with `std::sort` (which requires random-access iterators) and iterated sequentially for display, search, and statistics. `std::vector` provides contiguous memory, CPU cache locality, `O(1)` indexing, and amortized `O(1)` append.
2. **Why choose `std::sort` over Bubble Sort or Selection Sort?**
   - Bubble/Selection sort take `O(n²)`. `std::sort` uses Introsort (Quicksort + Heapsort fallback + Insertion sort for small slices), guaranteeing `O(n log n)` worst-case time.
3. **Why is linear search appropriate here?**
   - For a personal desktop task list (typically tens to a few hundred tasks), linear search takes only a few microseconds, supports arbitrary substring matching across title, category, notes, and tags without building an inverted index, and avoids extra memory overhead.
4. **How does the Smart Priority formula prevent starvation of important long-term tasks?**
   - Base user priority (`P × 10`) stays present for every task (`10` to `50`), while overdue escalation is capped (`maxOverduePenalty = 30`), so critical tasks stay balanced and predictable.
5. **How do you prevent JSON data corruption on crash during save?**
   - We use Qt's `QSaveFile`, which writes to a temporary file first and atomically renames it over the target JSON file only when `commit()` succeeds.
6. **How did you test your core logic?**
   - `sptm_core` is decoupled from Qt Widgets, and `tests/test_core.cpp` verifies 25 assertions covering urgency tiers, formula math, tie-breaking sort, linear search, Undo/Redo stacks, statistics, JSON round-trips, and CSV export.
