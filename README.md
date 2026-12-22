# Smart Priority Task Manager

[![Build & Test (Qt 6)](https://github.com/hussain09-cloud/SmartPriorityTaskManager/actions/workflows/ci.yml/badge.svg)](https://github.com/hussain09-cloud/SmartPriorityTaskManager/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6%20Widgets-41CD52?logo=qt&logoColor=white)
![Tests](https://img.shields.io/badge/tests-38%2F38%20passing-brightgreen)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A modern, cross-platform desktop task manager built with **C++17** and **Qt 6 (Widgets)** for the **Third-Semester Software Engineering Project**.

Unlike basic to-do lists that treat every task equally, **Smart Priority Task Manager** automatically elevates tasks whose deadlines are approaching or overdue using a transparent, configurable rule-based scoring formula—helping students and professionals instantly see what to work on next.

> 📄 **Documentation:** [Final Project Report (PDF)](docs/Final_Project_Report_Smart_Priority_Task_Manager.pdf) · [Architecture & Viva Guide](docs/VIVA_AND_ARCHITECTURE.md)
>
> 🪟 **Install on Any Windows 10/11 PC (No Qt Required):** Download **`SmartPriorityTaskManager-Windows-x64.zip`** from the [Latest Release](https://github.com/hussain09-cloud/SmartPriorityTaskManager/releases/latest), unzip it, and double-click **`SmartPriorityTaskManager.exe`** (or run **`Install_Shortcuts.bat`** to add it to your Windows Start Menu Search & Desktop!).

![Priority Table — Light Theme](docs/screenshots/qt_table_light.png)

---

## Features

- **Smart Priority Scoring Engine**: Combines user importance (`1–5`), deadline urgency boost (`Overdue`, `Due Today`, `1–3 Days`, `4–7 Days`, `Scheduled`), daily overdue escalation (capped), and an optional **Quick-Win Bonus** (`≤ 30 min` tasks due soon).
- **Multi-View Workspace**:
  - **Priority Table**: Custom-painted task rows with circular checkboxes, color-coded smart score pills, category chips, 5-dot user priority bars, recurrence badges (`↻ Daily / Weekly / Monthly`), countdown dates, and a live **Task Inspector** panel displaying the exact formula breakdown.
  - **Quick-Add Bar**: Type a task title right above the table, pick category & priority (`P1–P5`), and press `Enter` to add immediately.
  - **Urgency Board (Drag-and-Drop)**: 5-column Kanban board (`Overdue`, `Due Today`, `Next 3 Days`, `Scheduled`, `Completed`) — drag any task card between columns to automatically reschedule its due date or mark it complete.
  - **Analytics & Insights**: Custom `QPainter` visualizations — Completion Progress Donut, Workload by Category, Urgency Tier Distribution, and 7-Day Deadline Load.
- **Recurring Tasks (`Daily` / `Weekly` / `Monthly`)**: Completing a recurring task automatically schedules the next occurrence with the rolled-forward due date (`+1d`, `+7d`, or `+1m`) and stays 100% reversible via `Ctrl+Z` Undo.
- **Smart Focus Pomodoro Timer**: Sidebar widget permanently synced to your #1 highest-scoring task with Start / Pause / Reset and one-click completion.
- **Live DSA & Algorithm Inspector (`F1`)**: Shows real-time metrics from `std::vector` (`size / capacity`), `std::sort` comparison counts & runtime in microseconds, linear search scan counts, `std::stack` Undo/Redo depth, plus interactive sliders to tune formula weights live.
- **Undo / Redo (`Ctrl+Z` / `Ctrl+Y`)**: Powered by two `std::stack<UndoSnapshot>` LIFO stacks (up to 40 snapshots).
- **Live Linear Search & Filtering (`Ctrl+F`)**: Instant case-insensitive matching across title, category, notes, urgency tier, and `#tags`.
- **Automatic JSON Persistence + CSV Export/Import**: Uses atomic safe writes (`QSaveFile`) and `QJsonDocument` so data is never lost when closing the app.
- **Light & Dark Themes (`Ctrl+T`)**: Handcrafted QSS themes built on Qt Fusion style with persisted preferences (`QSettings`).
- **Keyboard Shortcuts**: `Ctrl+N` (New), `Ctrl+E` (Edit), `Delete` (Delete), `Ctrl+F` (Search), `Ctrl+Z` / `Ctrl+Y` (Undo/Redo), `Ctrl+T` (Theme), `F1` (DSA Lab).

---

## Proposal DSA Mapping (Sections 5.1 – 5.4)

| Proposal Section | Concept | Implementation | Complexity |
| :--- | :--- | :--- | :--- |
| **5.1 Sorting** | Custom comparison sort | `std::sort` in [`TaskManager::sortTasks`](src/TaskManager.cpp) with tie-breakers (Smart Score ↓, Due Date ↑, User Priority ↓, Title ↑) | `O(n log n)` |
| **5.2 Smart Priority** | Rule-based scoring | [`PriorityEngine::evaluate`](src/PriorityEngine.cpp) | `O(1)` per task |
| **5.3 Linear Search** | Substring matching | [`TaskManager::matchesSearch`](src/TaskManager.cpp) (title, category, notes, tier, tags) | `O(n · m)` |
| **5.4 Dynamic Array** | Contiguous task list | `std::vector<Task>` inside [`TaskManager`](src/TaskManager.h) | `O(1)` access / amortized push |
| **Bonus Extension** | Undo / Redo history | Two `std::stack<UndoSnapshot>` stacks inside [`TaskManager`](src/TaskManager.h) | `O(1)` push/pop |

---

## Smart Priority Formula

```text
SmartScore = (userPriority × baseMultiplier)
           + urgencyBoost(daysUntilDue)
           + overduePenalty(daysOverdue)      // capped
           + quickWinBonus(estimatedMinutes)  // optional: ≤ 30 min & due ≤ 3d
```

Default weights (all editable live inside **DSA Lab → Scoring Formula Weights**):

| Component | Default Value |
| :--- | :--- |
| Base priority multiplier | `+10` pts per level (`P1 = 10` … `P5 = 50`) |
| Overdue base boost | `+40` pts |
| Overdue daily escalation | `+3` pts/day (capped at `+30` pts) |
| Due today | `+32` pts |
| Due within 1–3 days | `+20` pts |
| Due within 4–7 days | `+10` pts |
| Due within 8–14 days | `+4` pts |
| Quick-Win bonus (`≤ 30 min`, due `≤ 3d`) | `+5` pts |
| Completed tasks | `0` pts (archived below active tasks) |

---

## Screenshots

| Urgency Board (Dark) | Analytics & Insights (Light) |
| :---: | :---: |
| ![Urgency Board Dark](docs/screenshots/qt_board_dark.png) | ![Analytics Light](docs/screenshots/qt_analytics_light.png) |

![Priority Table — Dark Theme](docs/screenshots/qt_table_dark.png)

---

## Project Structure

```text
SmartPriorityTaskManager/
├── CMakeLists.txt
├── README.md
├── data/
│   └── sample_tasks.json              # Ready-to-import sample dataset (14 tasks)
├── docs/
│   ├── VIVA_AND_ARCHITECTURE.md       # UML diagram, complexity table & viva Q&A
│   └── screenshots/                   # Real Qt6 desktop screenshots
├── src/
│   ├── main.cpp                       # Entry point, Fusion style, CLI options
│   ├── Task.h / Task.cpp              # Task struct, JSON serialization, due labels
│   ├── PriorityEngine.h / .cpp        # Rule-based Smart Priority scoring engine
│   ├── TaskManager.h / .cpp           # std::vector, std::sort, search, undo/redo, JSON/CSV
│   ├── Theme.h / Theme.cpp            # Light & Dark QSS palettes
│   ├── TaskTableModel.h / .cpp        # Qt MVC table model
│   ├── TaskDelegates.h / .cpp         # Custom-painted cells (badges, dots, checkboxes)
│   ├── StatsChartWidget.h / .cpp      # Custom QPainter charts (donut, bars, 7-day load)
│   ├── TaskDialog.h / .cpp            # Add/Edit dialog with live score preview
│   ├── AlgorithmInspectorDialog.*     # Live DSA metrics & weight tuner dialog
│   ├── FocusTimerWidget.h / .cpp      # Sidebar Pomodoro timer for top priority task
│   ├── UrgencyBoardWidgets.h / .cpp   # Draggable Kanban cards & drop-zone columns
│   └── MainWindow.h / .cpp            # Main application shell
└── tests/
    └── test_core.cpp                  # 38 unit assertions (run via ctest)
```

---

## How to Build & Run

### Prerequisites
- C++17 compiler (`g++`, `clang++`, or MSVC)
- CMake `>= 3.16`
- Qt `6.x` (`Core`, `Gui`, `Widgets`)

### Option 1: Qt Creator
1. Open `CMakeLists.txt` in Qt Creator.
2. Select your Qt 6 Desktop kit.
3. Click **Build & Run** (`Ctrl+R`).

### Option 2: Command Line (Linux / macOS / Windows)
```bash
# Ubuntu / Debian dependencies:
sudo apt-get install build-essential cmake qt6-base-dev

# Configure, build, and run tests:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure

# Launch the desktop app:
./build/SmartPriorityTaskManager
```

### Option 3: Install as a Standalone Windows App (Start Menu & Search Bar)
After building once in Qt Creator (so `SmartPriorityTaskManager.exe` exists), simply double-click **`install_windows_app.bat`** in the project folder. It will:
1. Bundle all required Qt 6 DLLs automatically using `windeployqt.exe`.
2. Install the standalone app into `%LOCALAPPDATA%\Programs\SmartPriorityTaskManager\`.
3. Create **Start Menu** and **Desktop** shortcuts with the custom app icon (`resources/app_icon.ico`).

Then just press the **Windows key**, type **`Smart Priority Task Manager`**, and hit **Enter** — no Qt Creator needed! *(Run `uninstall_windows_app.bat` anytime to remove the shortcuts while keeping your saved tasks safe.)*

### Optional CLI Flags
```bash
./build/SmartPriorityTaskManager --theme dark --tab 1 --data data/sample_tasks.json
```
- `--theme light|dark` — override starting theme
- `--tab 0|1|2` — open directly on Table (`0`), Urgency Board (`1`), or Analytics (`2`)
- `--data <path>` — specify a custom JSON storage file

---

## License & Credits

Released under the [MIT License](LICENSE). Prepared for the **Third-Semester Software Engineering Project** submission — clean, documented C++17/Qt6 codebase ready for portfolio, resume, and GitHub showcase.
