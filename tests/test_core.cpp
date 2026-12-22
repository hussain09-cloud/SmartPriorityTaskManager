#include "PriorityEngine.h"
#include "TaskManager.h"

#include <QCoreApplication>
#include <QDate>
#include <QTemporaryDir>
#include <cassert>
#include <iostream>

using namespace sptm;

static void check(bool condition, const char* msg) {
    if (!condition) {
        std::cerr << "FAIL: " << msg << std::endl;
        std::exit(1);
    }
    std::cout << "PASS: " << msg << std::endl;
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QDate refDate(2026, 12, 22);

    // 1. Test Smart Priority Formula & Urgency Tiers
    PriorityEngine engine;
    {
        Task overdue;
        overdue.title = "Overdue critical";
        overdue.userPriority = 5;
        overdue.dueDate = refDate.addDays(-3); // 3 days late
        overdue.estimatedMinutes = 60;
        auto b = engine.evaluate(overdue, refDate);
        // 5*10 + 40 + (3*3) = 99
        check(b.tier == UrgencyTier::Overdue, "Overdue tier detected");
        check(b.totalScore == 99, "Overdue score equals 50 + 40 + 9 = 99");
    }
    {
        Task dueTodayQuick;
        dueTodayQuick.title = "Quick email";
        dueTodayQuick.userPriority = 3;
        dueTodayQuick.dueDate = refDate;
        dueTodayQuick.estimatedMinutes = 15; // quick win <= 30m
        auto b = engine.evaluate(dueTodayQuick, refDate);
        // 3*10 + 32 + 5 = 67
        check(b.tier == UrgencyTier::DueToday, "DueToday tier detected");
        check(b.quickWinBonus == 5, "Quick-win bonus applied for <=30m task due today");
        check(b.totalScore == 67, "DueToday quick-win score equals 67");
    }
    {
        Task dueIn3Days;
        dueIn3Days.title = "Lab prep";
        dueIn3Days.userPriority = 4;
        dueIn3Days.dueDate = refDate.addDays(3);
        dueIn3Days.estimatedMinutes = 60;
        auto b = engine.evaluate(dueIn3Days, refDate);
        // 4*10 + 20 = 60
        check(b.tier == UrgencyTier::Approaching, "Approaching (1-3d) tier detected");
        check(b.totalScore == 60, "Approaching score equals 40 + 20 = 60");
    }
    {
        Task completed;
        completed.title = "Already done";
        completed.userPriority = 5;
        completed.dueDate = refDate.addDays(-5);
        completed.completed = true;
        auto b = engine.evaluate(completed, refDate);
        check(b.tier == UrgencyTier::Completed && b.totalScore == 0,
              "Completed task always has score 0 and Completed tier");
    }
    {
        Task overdueLow;
        overdueLow.title = "Overdue low priority";
        overdueLow.userPriority = 2;
        overdueLow.dueDate = refDate.addDays(-1);
        overdueLow.estimatedMinutes = 45;
        Task futureHigh;
        futureHigh.title = "Future high priority";
        futureHigh.userPriority = 5;
        futureHigh.dueDate = refDate.addDays(20);
        futureHigh.estimatedMinutes = 45;
        check(engine.evaluate(overdueLow, refDate).totalScore >
                  engine.evaluate(futureHigh, refDate).totalScore,
              "Urgency boost elevates overdue priority-2 task above far-future priority-5 task");
    }

    // 2. Test TaskManager std::vector, std::sort, linear search, Undo/Redo
    TaskManager mgr;
    mgr.setAutoSave(false);
    mgr.setReferenceDate(refDate);

    Task a;
    a.title = "Submit OS Lab";
    a.category = "Assignment";
    a.tags = {"linux", "C++"};
    a.userPriority = 3;
    a.dueDate = refDate.addDays(10); // 30 + 4 = 34
    const QString idA = mgr.addTask(a);

    Task b;
    b.title = "Fix Critical Memory Leak";
    b.category = "Project";
    b.tags = {"Qt", "debug"};
    b.userPriority = 5;
    b.dueDate = refDate.addDays(-1); // 50 + 40 + 3 = 93
    const QString idB = mgr.addTask(b);

    Task c;
    c.title = "Study Binary Trees";
    c.category = "Study";
    c.userPriority = 4;
    c.dueDate = refDate; // 40 + 32 = 72
    const QString idC = mgr.addTask(c);

    auto sorted = mgr.queryTasks("", ViewFilter::All, "All Categories", SortMode::SmartPriorityDesc);
    check(sorted.size() == 3, "Three tasks stored in std::vector");
    check(sorted[0].id == idB && sorted[1].id == idC && sorted[2].id == idA,
          "std::sort orders tasks strictly by smart priority descending");

    // Linear search test
    auto searchRes = mgr.queryTasks("memory", ViewFilter::All, "All Categories", SortMode::SmartPriorityDesc);
    check(searchRes.size() == 1 && searchRes[0].id == idB,
          "Linear search finds case-insensitive match in title");

    auto tagRes = mgr.queryTasks("linux", ViewFilter::All, "All Categories", SortMode::SmartPriorityDesc);
    check(tagRes.size() == 1 && tagRes[0].id == idA,
          "Linear search finds match inside tags");

    // Complete & Undo/Redo test
    mgr.toggleComplete(idB);
    auto afterComplete = mgr.queryTasks("", ViewFilter::All, "All Categories", SortMode::SmartPriorityDesc);
    check(afterComplete[0].id == idC && afterComplete.back().id == idB,
          "Completed task sinks to bottom after std::sort");

    check(mgr.undo(), "Undo reverts completion");
    check(!mgr.findById(idB)->completed, "Task is pending again after Undo");
    check(mgr.redo(), "Redo reapplies completion");
    check(mgr.findById(idB)->completed, "Task is completed again after Redo");

    // Statistics test
    auto stats = mgr.computeStats();
    check(stats.total == 3 && stats.completed == 1 && stats.pending == 2 && stats.dueToday == 1,
          "Statistics accurately count total, completed, pending, and due today");

    // JSON persistence round-trip test
    QTemporaryDir tmpDir;
    check(tmpDir.isValid(), "Temporary directory created for JSON round-trip");
    const QString jsonPath = tmpDir.filePath("tasks_test.json");
    QString err;
    check(mgr.saveToJson(jsonPath, &err), "JSON save succeeds");

    TaskManager mgr2;
    mgr2.setAutoSave(false);
    mgr2.setReferenceDate(refDate);
    check(mgr2.loadFromJson(jsonPath, &err), "JSON load succeeds");
    check(mgr2.allTasks().size() == 3, "Loaded JSON retains all 3 tasks");
    check(mgr2.findById(idB) != nullptr && mgr2.findById(idB)->completed,
          "Loaded JSON preserves ID and completion state");

    // CSV export test
    const QString csvPath = tmpDir.filePath("tasks_test.csv");
    check(mgr2.exportToCsv(csvPath, &err), "CSV export succeeds");

    // 3. Test Recurring Tasks (Daily / Weekly / Monthly spawn + Undo + JSON round-trip)
    TaskManager mgrRec;
    mgrRec.setAutoSave(false);
    mgrRec.setReferenceDate(refDate);

    Task recTask;
    recTask.title = "Weekly supervisor update";
    recTask.category = "Work";
    recTask.userPriority = 3;
    recTask.dueDate = refDate;
    recTask.recurrence = Recurrence::Weekly;
    const QString recId = mgrRec.addTask(recTask);

    check(mgrRec.toggleComplete(recId), "Completing recurring task succeeds");
    check(mgrRec.allTasks().size() == 2, "Recurring task completion spawns next occurrence");
    const Task* origRec = mgrRec.findById(recId);
    check(origRec && origRec->completed, "Original recurring task is marked completed");
    bool foundNextWeekly = false;
    for (const Task& t : mgrRec.allTasks()) {
        if (!t.completed && t.title == "Weekly supervisor update" &&
            t.dueDate == refDate.addDays(7) && t.recurrence == Recurrence::Weekly) {
            foundNextWeekly = true;
        }
    }
    check(foundNextWeekly, "Spawned weekly task is due exactly +7 days later");
    check(mgrRec.undo(), "Undo cleanly reverts recurring completion");
    check(mgrRec.allTasks().size() == 1 && !mgrRec.findById(recId)->completed,
          "Undo removes spawned occurrence and reopens original task");

    // 4. Test Kanban drag-drop moveTaskToTier
    check(mgrRec.moveTaskToTier(recId, UrgencyTier::Overdue), "moveTaskToTier to Overdue succeeds");
    check(mgrRec.findById(recId)->priority.tier == UrgencyTier::Overdue,
          "Task moved to Overdue recalculates as Overdue tier");
    check(mgrRec.moveTaskToTier(recId, UrgencyTier::Completed), "moveTaskToTier to Completed succeeds");
    check(mgrRec.findById(recId)->completed, "Task dropped onto Completed marks it done");

    // Recurrence JSON round-trip
    const QString recJsonPath = tmpDir.filePath("rec_test.json");
    check(mgrRec.saveToJson(recJsonPath, &err), "Recurring JSON save succeeds");
    TaskManager mgrRecLoaded;
    mgrRecLoaded.setAutoSave(false);
    mgrRecLoaded.setReferenceDate(refDate);
    check(mgrRecLoaded.loadFromJson(recJsonPath, &err), "Recurring JSON load succeeds");
    check(mgrRecLoaded.findById(recId)->recurrence == Recurrence::Weekly,
          "JSON round-trip preserves Weekly recurrence");

    std::cout << "\nALL CORE UNIT TESTS PASSED!" << std::endl;
    return 0;
}
