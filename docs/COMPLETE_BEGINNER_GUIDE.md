# Complete Beginner's Guide: How Smart Priority Task Manager Works & Every Line of Code Explained

> **You do NOT need to be a coding expert to understand or explain this project.**
> This guide explains **everything in simple, everyday English** — how the app works, which file holds which code, what every concept means, and **exact words you can say to your teacher**.

---

## Part 1: The Big Picture (Explain This First!)

### What problem does this software solve?
Imagine you write 10 tasks on a piece of paper: *"Buy markers"*, *"Submit DSA lab due yesterday"*, *"Archive old slides due next month"*. A normal to-do list just shows them in the order you wrote them. **Important and urgent tasks get buried.**

**Our app is smarter.** Every task gets a **Smart Priority Score** automatically:
- You tell the app how important the task is (**1 to 5**).
- You give it a **due date**.
- The app **automatically adds extra urgency points** if the task is overdue, due today, or due soon.
- Then it **automatically sorts the list** so the #1 most urgent task is **always at the top**!

### How the app works from start to finish (Step-by-Step Story)
Think of the app like a **restaurant**:
1. **You open the app (`src/main.cpp`)** — The manager unlocks the door, sets the app icon, and checks if your saved file (`tasks.json`) exists.
   - If YES → loads your old tasks so nothing is lost.
   - If NO (first time) → loads 14 realistic sample tasks so the screen isn't empty.
2. **The Brain stores & organizes your tasks (`src/TaskManager.cpp` + `src/PriorityEngine.cpp`)** — Like the kitchen manager:
   - Keeps every task inside a flexible list (`std::vector<Task>`).
   - Asks `PriorityEngine` to calculate each task's **Smart Score**.
   - Sorts all tasks from highest score to lowest using `std::sort`.
   - Saves a backup snapshot before every change (`std::stack`) so **Undo / Redo** works.
   - Saves everything safely to `tasks.json` using `QSaveFile`.
3. **The Screen displays everything (`src/MainWindow.cpp` + helper UI files)** — Like the dining room:
   - Shows the **Priority Table**, **Task Inspector**, **Drag-and-Drop Board**, **Analytics Charts**, and **Pomodoro Timer**.
   - When you click a button, type in Search, or drag a card, the UI tells `TaskManager`, `TaskManager` updates the data and saves JSON, and the screen refreshes immediately!

```mermaid
flowchart LR
    U["You (Click / Type / Drag)"] --> UI["GUI Layer\n(MainWindow, Table, Board, Charts)"]
    UI --> M["TaskManager\n(Brain: vector, sort, search, undo)"]
    M --> P["PriorityEngine\n(Calculator: Smart Score formula)"]
    M --> F["tasks.json\n(Memory: auto-saved on disk)"]
```

**Notice how clean this split is!**
- **`sptm_core`** (core brain) = `Task`, `PriorityEngine`, `TaskManager` → **NO screen/UI code!** That's why our automated tests (`tests/test_core.cpp`) can test the brain directly without opening a window!
- **`SmartPriorityTaskManager`** (GUI) = Everything the user sees and clicks.

---

## Part 2: Complete Map of All Files (What Lives Where?)

Whenever you open the project in **Antigravity IDE** or **Qt Creator**, every file has **one clear job**:

### Core Logic Files (The "Brain" — `src/`)
| File | Simple Everyday Job | Key Code Inside |
| :--- | :--- | :--- |
| **`src/Task.h` & `Task.cpp`** | **The Blueprint of ONE task** | `struct Task` (line 39), `enum class UrgencyTier` (line 11), `enum class Recurrence` (line 20), `toJson()` (line 92), `fromJson()` (line 122), `nextOccurrenceDate()` (line 81) |
| **`src/PriorityEngine.h` & `.cpp`** | **The Smart Score Calculator** | `PriorityWeights` (settings), `PriorityEngine::evaluate()` (line 58) — calculates the exact Smart Score + explanation text |
| **`src/TaskManager.h` & `.cpp`** | **The Manager (Heart of DSA!)** | `std::vector<Task> m_tasks` (h:143), `std::stack` Undo/Redo (h:146–147), `addTask` (94), `toggleComplete` (148), `moveTaskToTier` (182), `matchesSearch` (299), `sortTasks` (315), `queryTasks` (382), `computeStats` (483), `saveToJson` (544), `loadFromJson` (581), `exportToCsv` (674) |

### Graphical Interface Files (What You See — `src/`)
| File | Simple Everyday Job |
| :--- | :--- |
| **`src/main.cpp`** | **Starting point** (`main()` function). Sets app icon (`line 15`), loads saved JSON (or seeds sample tasks on `line 44`), and opens `MainWindow`. |
| **`src/MainWindow.h` & `.cpp`** | **The whole app window.** Builds the left sidebar, top search bar, KPI cards, view tabs, Quick-Add bar (`onQuickAddTask`, line 1080), Task Inspector panel, keyboard shortcuts, and Export/Import menus. |
| **`src/TaskTableModel.h` & `.cpp`** | **Translator for the table.** Tells Qt's `QTableView` how many rows/columns exist and what data belongs in each cell (Qt **Model-View** pattern). |
| **`src/TaskDelegates.h` & `.cpp`** | **Custom painter for table rows.** Draws the circular checkboxes, colored score pills (`96`, `82`), category badges, 5-dot priority bars, and `↻ Weekly` recurrence labels. |
| **`src/UrgencyBoardWidgets.h` & `.cpp`** | **Drag-and-drop Kanban board.** `BoardCardWidget::mouseMoveEvent` (line 28) starts dragging a card; `BoardColumnWidget::dropEvent` (line 80) catches it and moves the task! |
| **`src/StatsChartWidget.h` & `.cpp`** | **The 4 charts.** Uses Qt's `QPainter` (`paintEvent`, line 28) to draw the Completion Donut, Category Bars, Urgency Bars, and 7-Day Load — zero external chart libraries! |
| **`src/TaskDialog.h` & `.cpp`** | **The "+ New Task / Edit" popup.** Shows a **live Smart Score preview** that updates as you move the Priority slider or change the Due Date. |
| **`src/AlgorithmInspectorDialog.h` & `.cpp`** | **The "DSA Lab" window (`F1`).** Displays live `std::vector` size/capacity, `std::sort` comparison count & time (µs), linear search scan count, Undo/Redo stack depth, and lets you tune formula weights live! |
| **`src/FocusTimerWidget.h` & `.cpp`** | **Pomodoro timer card** at the bottom-left of the sidebar. Uses `QTimer` to count down 25 minutes for your #1 highest-scoring task. |
| **`src/Theme.h` & `.cpp`** | **Light & Dark colors.** Holds color palettes and Qt Style Sheets (QSS — works just like CSS for web pages!). |

### Other Important Folders & Files
| File / Folder | What It Does |
| :--- | :--- |
| **`CMakeLists.txt`** | **The build recipe.** Tells CMake how to compile `sptm_core`, `SmartPriorityTaskManager`, and `test_core` on Windows, Linux, or macOS. |
| **`tests/test_core.cpp`** | **Automated test script.** Runs **38 checks** on the brain (scoring, sorting, search, undo/redo, JSON, CSV, recurring, drag-drop) in `0.04s`! |
| **`data/sample_tasks.json`** | 14 ready-made student/project tasks in JSON format. |
| **`resources/`** | Custom app icon (`app_icon.png`, `app_icon.ico`), `app_icon.rc` (embeds icon into Windows `.exe`), `resources.qrc` (embeds icon inside Qt). |
| **`install_windows_app.bat`** | One-click Windows script that bundles Qt DLLs (`windeployqt`) and adds Start Menu + Desktop shortcuts. |
| **`scripts/`** | `Install_Shortcuts.bat` & `HOW_TO_RUN.txt` packaged inside the standalone Windows release ZIP. |
| **`.github/workflows/ci.yml`** | **Robot builder on GitHub!** Automatically compiles & tests on Ubuntu + Windows, bundles DLLs, and publishes the `.zip` on every `v*` release tag. |
| **`docs/`** | Final 12-page PDF report, Viva & Architecture guide, real Qt 6 screenshots, and this beginner guide. |
| **`LICENSE` & `.gitignore`** | MIT license (open source) + tells Git to ignore temporary `build/` files. |

---

## Part 3: Simple Code Symbols Cheat Sheet (So You Never Feel Lost!)

If you open a `.cpp` file and see scary symbols, here is all they really mean:

| Symbol / Keyword | Plain-English Meaning | Tiny Example |
| :--- | :--- | :--- |
| **`.h` vs `.cpp`** | `.h` = table of contents (declares *what* exists). `.cpp` = actual recipe (writes *how* it works). | `Task.h` says `toJson()` exists; `Task.cpp` writes the code. |
| **`struct` / `class`** | A custom box that groups related data & actions together. | `struct Task` holds title, priority, due date, etc. |
| **`enum class`** | A fixed list of named choices (no typos allowed!). | `Recurrence::Daily`, `Weekly`, `Monthly`, `None`. |
| **`const`** | Promise: *"I will only READ this, I won't accidentally change it."* | `const Task& task` |
| **`&` (reference)** | Pass the original item directly instead of making a slow copy. | `const QString& query` |
| **`*` and `->`** | Pointer to an object in memory; `->` means *"go inside it"*. | `m_manager->undo()` = call `undo()` on `m_manager`. |
| **`m_` prefix** | Naming style meaning *"member variable belonging to this class"*. | `m_tasks` = this manager's task list. |
| **`std::vector<Task>`** | A smart list that grows and shrinks automatically (Dynamic Array). | `m_tasks.push_back(task)` adds a task. |
| **`std::stack<...>`** | A pile of plates (LIFO: Last In, First Out) — perfect for Undo! | `m_undoStack.push(...)` / `pop()`. |
| **`QString`, `QDate`** | Qt's upgraded versions of text and calendar dates. | `today.daysTo(dueDate)` counts days left! |
| **`signals` / `slots`** | Qt's walkie-talkie system! When data changes (`emit tasksChanged()`), the UI hears it and refreshes automatically. | `connect(button, clicked, this, onAddTask)`. |
| **`[ ... ](...){ ... }`** | A **lambda** — a small mini-function written right where you need it (great for sorting rules and button clicks). | Our `std::sort` comparison rule. |
| **`O(1)`, `O(n)`, `O(n log n)`** | How work grows if you have `n` tasks: `O(1)` = instant, `O(n)` = check each task once, `O(n log n)` = super-fast sorting. | 14 tasks takes ~3 microseconds! |

---

## Part 4: Plain-English Walkthrough of the 6 Most Important Pieces of Code

### 1. The Task Blueprint — `src/Task.h` (Lines 11–45)
Think of this as a form template every task fills out:
```cpp
enum class UrgencyTier { Completed = 0, Scheduled, DueSoon, Approaching, DueToday, Overdue };
enum class Recurrence  { None = 0, Daily, Weekly, Monthly };

struct Task {
    QString id;              // Unique ID so we can always find this exact task
    QString title;           // What you need to do (e.g. "Submit Lab 7")
    QString notes;           // Extra details
    QString category;        // Study, Project, Work, Health, Personal, Assignment
    QStringList tags;        // Keywords like ["DSA", "C++"]
    int userPriority = 3;    // Your importance rating: 1 (low) to 5 (critical)
    QDate dueDate;           // Deadline calendar date
    bool completed = false;  // Done or still pending?
    int estimatedMinutes = 45; // How long it takes
    Recurrence recurrence = Recurrence::None; // Repeat rule
    PriorityBreakdown priority; // Stores the calculated Smart Score + explanation!
};
```
**How to explain it:** *"Each task is a C++ `struct` containing both user data (title, priority 1–5, due date, category, recurrence) and the computed `PriorityBreakdown` score. We use `enum class` for urgency tiers and recurrence so invalid values are impossible."*

---

### 2. Smart Priority Scoring — `src/PriorityEngine.cpp` (Lines 58–132)
**Exact formula:**
$$\text{SmartScore} = (\text{userPriority} \times 10) + \text{urgencyBoost} + \text{overduePenalty} + \text{quickWinBonus}$$

```cpp
// 1. Base score from user importance (P1 = 10 ... P5 = 50)
b.userPriorityPoints = clampedPriority * m_weights.baseMultiplier;

// 2. Completed tasks always get score 0 (sink to the bottom)
if (task.completed) {
    b.tier = UrgencyTier::Completed;
    b.totalScore = 0;
    return b;
}

// 3. How many days until due? (negative = overdue, 0 = today)
const int days = static_cast<int>(referenceDate.daysTo(task.dueDate));

if (days < 0) {           // OVERDUE: +40 base + 3 per day late (capped at +30)
    b.urgencyBoost = m_weights.overdueBaseBoost;
    b.overduePenalty = qMin((-days) * m_weights.overduePerDayPenalty,
                            m_weights.maxOverduePenalty);
} else if (days == 0) {   // DUE TODAY: +32
    b.urgencyBoost = m_weights.dueTodayBoost;
} else if (days <= 3) {   // DUE IN 1–3 DAYS: +20
    b.urgencyBoost = m_weights.dueSoon3DaysBoost;
} else if (days <= 7) {   // DUE IN 4–7 DAYS: +10
    b.urgencyBoost = m_weights.dueWithin7DaysBoost;
}

// 4. Quick-Win Bonus: +5 if short task (<=30 min) due within 3 days
if (m_weights.enableQuickWinBonus && task.estimatedMinutes <= 30 && days <= 3) {
    b.quickWinBonus = m_weights.quickWinBonusPoints;
}

// 5. Add them up!
b.totalScore = b.userPriorityPoints + b.urgencyBoost + b.overduePenalty + b.quickWinBonus;
```
**Easy example to give your teacher:**
- *"Email supervisor progress log"* (Priority `3`, Due **Today**, `15 min`):
  - Base `3 × 10 = 30`
  - Due Today boost = `+32`
  - Quick-Win (≤ 30 min & due ≤ 3 days) = `+5`
  - **Total Smart Score = `67`!**
- **Why cap overdue penalty at `+30`?** So very old tasks don't explode to score `9999` and break the balance.

---

### 3. Sorting with `std::sort` — `src/TaskManager.cpp` (Lines 315–379)
```cpp
std::sort(list.begin(), list.end(),
    [sortMode, &comparisons](const Task& a, const Task& b) {
        ++comparisons;  // Count real comparisons for the DSA Lab!
        if (a.completed != b.completed)
            return !a.completed; // Pending tasks always come BEFORE completed tasks

        if (a.priority.totalScore != b.priority.totalScore)
            return a.priority.totalScore > b.priority.totalScore; // Higher score first

        if (a.dueDate != b.dueDate)
            return a.dueDate < b.dueDate; // Tie-breaker: earlier due date first

        return a.userPriority > b.userPriority; // Tie-breaker: higher priority first
    });
```
**How to explain it:** *"`std::sort` uses **Introsort** (`O(n log n)` — much faster than Bubble Sort's `O(n²)`). Our custom comparator puts pending tasks above completed tasks, highest Smart Score first, and breaks ties by earliest due date then user priority. We even count `comparisons` live and show it in the DSA Lab!"*

---

### 4. Linear Search — `src/TaskManager.cpp` (Lines 299–313)
```cpp
bool TaskManager::matchesSearch(const Task& task, const QString& query) {
    const QString needle = query.trimmed();
    if (needle.isEmpty()) return true; // Empty search shows all tasks

    // Check title, category, notes, urgency label, and every tag (ignoring UPPER/lower case)
    if (task.title.contains(needle, Qt::CaseInsensitive)) return true;
    if (task.category.contains(needle, Qt::CaseInsensitive)) return true;
    if (task.notes.contains(needle, Qt::CaseInsensitive)) return true;
    if (task.priority.tierLabel.contains(needle, Qt::CaseInsensitive)) return true;
    for (const QString& tag : task.tags) {
        if (tag.contains(needle, Qt::CaseInsensitive)) return true;
    }
    return false;
}
```
**How to explain it:** *"Every keystroke in the search bar checks each task one by one (`O(n · m)`). For a personal task list it finishes in ~3 microseconds and matches inside title, category, notes, urgency tier, and `#tags` — case-insensitively."*

---

### 5. Undo / Redo with Two Stacks — `src/TaskManager.h` (146–147) & `.cpp` (64, 254, 272)
Think of **two piles of plates**:
- **Undo Stack** = past versions of your task list.
- **Redo Stack** = versions you undid (in case you change your mind).

1. Whenever you **Add / Edit / Delete / Complete / Drag-Drop** a task → we first save a snapshot onto `m_undoStack` (and clear `m_redoStack`).
2. When you press **`Ctrl + Z` (Undo)** → move current list to `m_redoStack`, pop the top snapshot from `m_undoStack`!
3. When you press **`Ctrl + Y` (Redo)** → move current list back to `m_undoStack`, pop the top snapshot from `m_redoStack`!
4. We cap the stack at **40 snapshots** so memory never grows forever.

---

### 6. Recurring Tasks & Drag-and-Drop Board
- **Recurring Tasks** (`src/TaskManager.cpp`, lines 162–173):
  - Inside `toggleComplete()`, if a task is marked complete AND its `recurrence` is `Daily`, `Weekly`, or `Monthly`, we copy it, give it a **new ID**, mark it pending, and push its due date forward (`+1 day`, `+7 days`, or `+1 month`). Because we saved an Undo snapshot *before* doing both steps, **one `Ctrl + Z` undoes both!**
- **Drag-and-Drop Kanban** (`src/UrgencyBoardWidgets.cpp`, lines 28 & 80):
  - When you drag a card (`mouseMoveEvent`), Qt packs the task's `id` into `QMimeData`.
  - When you drop it on a column (`dropEvent`), the column emits `taskDropped(id, targetTier)`.
  - `MainWindow` catches it and calls `TaskManager::moveTaskToTier(id, tier)` — which updates the due date (or marks complete), recalculates Smart Score, saves JSON, and refreshes all views!
- **Atomic Safe Saving** (`src/TaskManager.cpp`, lines 544–579):
  - Uses `QSaveFile` instead of `QFile`. It writes `tasks.json` into a **temporary file first**, and only swaps it in when `commit()` finishes cleanly — so a power cut cannot corrupt your saved tasks!

---

## Part 5: All Technologies & Concepts Used (And Where!)

| Category | Technology / Concept | Where It Is Used |
| :--- | :--- | :--- |
| **Language** | **C++17** | Entire project (`CMakeLists.txt` sets `CMAKE_CXX_STANDARD 17`) |
| **GUI Framework** | **Qt 6 (Widgets, Gui, Core)** | Windows, dialogs, tables, buttons, themes, icons, dates, JSON |
| **Build System** | **CMake 3.16+ & Ninja** | `CMakeLists.txt` compiles `sptm_core`, app, and `test_core` |
| **OOP** | **Encapsulation** | `TaskManager` keeps `m_tasks`, `m_undoStack`, `m_engine` `private` |
| **OOP** | **Inheritance & Polymorphism** | `MainWindow : public QMainWindow`, `TaskTableModel : public QAbstractTableModel`, `StatsChartWidget : public QWidget`, `TaskItemDelegate : public QStyledItemDelegate` (overriding `paint`, `paintEvent`, `data`, `dropEvent`) |
| **OOP** | **Separation of Concerns** | Core library (`sptm_core`) completely separated from Qt Widgets UI |
| **DSA (Proposal)** | **Dynamic Array (`std::vector`)** | `TaskManager::m_tasks` (`TaskManager.h:143`) |
| **DSA (Proposal)** | **Sorting (`std::sort`)** | `TaskManager::sortTasks()` (`TaskManager.cpp:315`) |
| **DSA (Proposal)** | **Linear Search** | `TaskManager::matchesSearch()` (`TaskManager.cpp:299`) |
| **DSA (Proposal)** | **Rule-Based Scoring** | `PriorityEngine::evaluate()` (`PriorityEngine.cpp:58`) |
| **DSA (Bonus)** | **Two Stacks (`std::stack`)** | Undo / Redo history (`TaskManager.h:146–147`) |
| **Qt Patterns** | **Signals & Slots** | `tasksChanged()` auto-refreshes table, board, charts, KPIs, and focus card |
| **Qt Patterns** | **Model-View-Delegate** | `QTableView` + `TaskTableModel` + `TaskItemDelegate` |
| **Graphics** | **Custom `QPainter` 2D Drawing** | Donut/bar charts (`StatsChartWidget.cpp`) & badges/checkboxes (`TaskDelegates.cpp`) |
| **Persistence** | **JSON (`QJsonDocument` + `QSaveFile`) & CSV** | `saveToJson`, `loadFromJson`, `exportToCsv` (`TaskManager.cpp`) |
| **Testing** | **CTest Automated Unit Tests** | `tests/test_core.cpp` (**38 / 38 PASS**) |
| **DevOps / Release** | **Git, GitHub Actions CI/CD, `windeployqt`** | `.github/workflows/ci.yml` builds Ubuntu + Windows standalone ZIP (`v1.2.0`) |

---

## Part 6: Ready-to-Speak 2-Minute Demo Script (Say This to Your Teacher!)

Just follow these 6 steps live in front of your teacher — it takes ~2 minutes and impresses every examiner:

1. **Opening (15 sec):**
   > *"Assalam-o-Alaikum / Hello Sir/Ma'am. My project is **Smart Priority Task Manager**, a desktop application built with **C++17** and **Qt 6**. Normal to-do lists treat all tasks equally, so urgent deadlines get lost. My app automatically calculates a Smart Priority Score from user priority (1–5) and due date urgency, and keeps the most urgent tasks at the top."*
2. **Show the Priority Table & Task Inspector (25 sec):**
   > *"Look at the top task — it has score **96** because it's Priority 5 (+50), overdue (+40), and 2 days late (+6). Look at the **Task Inspector** on the right — it shows the exact formula breakdown transparently. Even a Priority 3 task due today with 15 minutes gets a **+5 Quick-Win bonus**."*
3. **Show Live Search & Quick-Add (20 sec):**
   > *"Here in the search bar, I type `DSA` — it runs our **linear search** across titles, categories, notes, and `#tags` instantly. And with the **Quick-Add bar**, I can add a new task in 2 seconds by pressing Enter."*
4. **Show Drag-and-Drop Board & Recurring Task (25 sec):**
   > *"On the **Urgency Board**, I can drag any card directly from Scheduled to Due Today or Completed — it automatically updates the due date, recalculates the score, and re-sorts. Also, tasks with the `↻` symbol are **recurring** (Daily, Weekly, or Monthly): when I mark one complete, the next occurrence is scheduled automatically — and pressing **Ctrl+Z** undoes both using our two **Undo/Redo stacks**."*
5. **Show Analytics & DSA Lab (25 sec):**
   > *"In **Analytics & Insights**, all four charts are custom-drawn with Qt's `QPainter`. And if I press **F1** to open the **DSA Lab**, you can see live telemetry from our real C++ `std::vector` size/capacity, `std::sort` comparison count and runtime in microseconds, linear search scans, and stack depths — plus sliders to change the scoring weights live."*
6. **Show Code & Automated Tests (15 sec):**
   > *"The project separates core logic (`sptm_core`) from the Qt GUI so we wrote **38 automated unit tests** in `tests/test_core.cpp`, verified on both Ubuntu Linux and Windows via **GitHub Actions CI**. It also ships as a standalone Windows `.exe` with a custom icon so anyone can run it without Qt Creator."*

---

## Part 7: Quick Cheat Sheet ("Teacher Asks About → Open This File → Say This")

| If Your Teacher Asks... | Open This File | Say This One Simple Line |
| :--- | :--- | :--- |
| *"Where is the program start?"* | `src/main.cpp` | *"Here in `main()`, we set the app icon, load `tasks.json` (or sample data on first run), and launch `MainWindow`."* |
| *"Where is the Task class/struct?"* | `src/Task.h` | *"This `struct Task` defines every field, plus enums for `UrgencyTier` and `Recurrence`."* |
| *"Where is the Smart Priority formula?"* | `src/PriorityEngine.cpp` (line 58) | *"`evaluate()` adds base priority (`P×10`), deadline urgency boost, capped overdue penalty, and optional Quick-Win bonus."* |
| *"Where did you use sorting?"* | `src/TaskManager.cpp` (line 315) | *"`sortTasks()` calls `std::sort` (`O(n log n)`) with our custom tie-breaking comparator and counts comparisons live."* |
| *"Where did you use linear search?"* | `src/TaskManager.cpp` (line 299) | *"`matchesSearch()` does a case-insensitive linear scan across title, category, notes, urgency tier, and `#tags`."* |
| *"Where is the dynamic array?"* | `src/TaskManager.h` (line 143) | *"`std::vector<Task> m_tasks` stores all tasks in contiguous memory so `std::sort` and iteration are super fast."* |
| *"How does Undo / Redo work?"* | `src/TaskManager.h` (146–147) | *"Two `std::stack` containers (`m_undoStack`, `m_redoStack`) save up to 40 snapshots in LIFO order."* |
| *"How do you save data?"* | `src/TaskManager.cpp` (line 544) | *"`saveToJson()` uses `QSaveFile` for atomic writes so a crash cannot corrupt `tasks.json`."* |
| *"How do recurring tasks work?"* | `src/TaskManager.cpp` (line 148) | *"When completing a recurring task, `toggleComplete()` spawns the next occurrence at `+1d`, `+7d`, or `+1m`."* |
| *"How does drag-and-drop work?"* | `src/UrgencyBoardWidgets.cpp` | *"Cards pack their task ID into `QMimeData` with `QDrag`; columns catch the drop and call `moveTaskToTier()`."* |
| *"How are the charts drawn?"* | `src/StatsChartWidget.cpp` | *"Zero external chart libraries — we draw arcs and rounded bars directly with Qt's `QPainter`."* |
| *"How did you test it?"* | `tests/test_core.cpp` | *"38 unit assertions run via `ctest` in 0.04s — testing scoring, sorting, search, undo/redo, JSON, CSV, recurrence, and drag-drop."* |

---

## Part 8: Tricky Viva Questions & Winning Answers

1. **Q: Why use `std::vector` instead of a linked list?**
   - **A:** `std::sort` needs random-access iterators, and `std::vector` stores tasks side-by-side in memory so searching, sorting, and drawing the table are much faster.
2. **Q: Why use `std::sort` instead of Bubble Sort?**
   - **A:** Bubble Sort is `O(n²)` (slow as lists grow). `std::sort` uses **Introsort**, which guarantees `O(n log n)` worst-case speed.
3. **Q: Why is linear search okay here instead of binary search?**
   - **A:** Binary search only finds exact matches on one sorted column. Our linear search checks substrings inside **5 different fields** (title, category, notes, tier, tags) in ~3 microseconds for a personal task list.
4. **Q: Why didn't you put everything inside `MainWindow.cpp`?**
   - **A:** That would be messy and hard to test. Splitting `sptm_core` (data & algorithms) from the GUI follows good Software Engineering architecture and lets `ctest` test all logic without launching a window.
5. **Q: What happens if two tasks have the exact same Smart Score?**
   - **A:** Our comparator breaks ties automatically: (1) earliest due date first, (2) higher user priority first, (3) alphabetical title order.
6. **Q: Why did Windows show "Windows protected your PC" on the downloaded `.exe`?**
   - **A:** Only because it's a free student build without a paid Microsoft code-signing certificate — clicking **More info → Run anyway** launches it normally.
7. **Q: What is `CMakeLists.txt`?**
   - **A:** It is the cross-platform build recipe — it tells any compiler on Windows, Linux, or macOS which `.cpp` files to compile and which Qt libraries to link.
8. **Q: What is GitHub Actions CI doing?**
   - **A:** Every time we push code or a tag (`v1.2.0`), GitHub's cloud computers automatically compile the app on Ubuntu and Windows, run all 38 tests, bundle all Qt DLLs with `windeployqt`, and publish the standalone Windows ZIP!

---

## Part 9: 3-Minute Study Checklist Before Your Viva

- [ ] Read **Part 1** once so you can explain the app in 20 seconds.
- [ ] Practice the **Part 6 demo script** once on your laptop with the standalone app open.
- [ ] Open `PriorityEngine.cpp` (line 58) and `TaskManager.cpp` (lines 299 & 315) in **Antigravity IDE** so they are ready in tabs.
- [ ] Press **`F1`** in the app once to see the **DSA Lab** so you know where every metric is.
- [ ] Click **`Light` / `Dark`** once and drag one card on the **Urgency Board** so you're smooth during the live demo!

**Remember:** You don't need to memorize every line of C++. If you understand *what problem it solves*, *the 4 DSA concepts*, *where the 3 core files live*, and *one worked Smart Score example (`30 + 32 + 5 = 67`)*, you already understand the project better than 95% of students!
