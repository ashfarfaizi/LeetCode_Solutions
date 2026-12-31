// cli-todo: a tiny task list stored in a plain text file.
#pragma once

#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace todo {

enum class Priority { Low = 0, Normal = 1, High = 2 };

// "low"/"normal"/"high" (also "l"/"n"/"h"), case-sensitive.
std::optional<Priority> parsePriority(const std::string& s);
const char* priorityName(Priority p);

struct Task {
    int id = 0;
    std::string text;
    bool done = false;
    Priority priority = Priority::Normal;
};

struct Stats {
    int total = 0;
    int done = 0;
    int pending = 0;
    int pendingByPriority[3] = {0, 0, 0};  // indexed by Priority
};

class TodoList {
public:
    // Appends a task and returns its id. Ids are never reused.
    int add(const std::string& text, Priority p = Priority::Normal);

    // Marks a task done; returns false if no task has that id.
    bool complete(int id);

    // Marks a completed task as pending again; returns false if no task has
    // that id.
    bool reopen(int id);

    // Deletes a task; returns false if no task has that id.
    bool remove(int id);

    // Replaces a task's text; returns false if no task has that id.
    bool edit(int id, const std::string& text);

    // Adds `more` to the end of a task's text, separated by one space (no
    // space if the text was empty); returns false if no task has that id.
    bool append(int id, const std::string& more);

    // Adds `more` to the start of a task's text, the mirror of append();
    // returns false if no task has that id.
    bool prepend(int id, const std::string& more);

    // Replaces every occurrence of `from` in a task's text with `to` and
    // returns how many were replaced (0 when `from` does not occur or is
    // empty), or nothing if no task has that id. Handy for fixing a typo
    // without retyping the whole task.
    std::optional<int> substitute(int id, const std::string& from, const std::string& to);

    // Adds a new pending task with the same text and priority as task `id`
    // and returns the new id, or nothing if no task has that id. Handy for
    // recurring chores: duplicate the done task instead of retyping it.
    std::optional<int> duplicate(int id);

    // Changes a task's priority; returns false if no task has that id.
    bool setPriority(int id, Priority p);

    // Marks every pending task done and returns how many changed.
    int completeAll();
    // Marks every pending task whose text contains `needle` (ignoring ASCII
    // case, like search()) as done and returns how many changed. An empty
    // needle changes nothing, so a missing argument can't finish everything.
    int completeMatching(const std::string& needle);

    // Marks every completed task pending again and returns how many changed.
    int reopenAll();
    // Reopens every completed task whose text contains `needle` (ignoring
    // ASCII case) and returns how many changed; the inverse of
    // completeMatching(). An empty needle changes nothing.
    int reopenMatching(const std::string& needle);

    // Deletes every completed task and returns how many were removed.
    int clearDone();

    // Deletes every task (pending or done) whose text contains `needle`,
    // ignoring ASCII case, and returns how many were removed. An empty needle
    // removes nothing, so a missing argument can't wipe the list.
    int removeMatching(const std::string& needle);

    // Sets the priority of every task (pending or done) whose text contains
    // `needle`, ignoring ASCII case, and returns how many actually changed
    // (tasks already at `p` are not counted). An empty needle changes nothing.
    int setPriorityMatching(const std::string& needle, Priority p);

    // Tasks ordered for display: higher priority first, then by id.
    std::vector<Task> sorted() const;

    // Tasks whose text contains `needle`, ignoring ASCII case, in display
    // order. An empty needle matches every task.
    std::vector<Task> search(const std::string& needle) const;

    Stats stats() const;

    // The pending task that would be listed first (highest priority, then
    // lowest id), or nothing when every task is done.
    std::optional<Task> nextPending() const;

    std::optional<Task> find(int id) const;
    const std::vector<Task>& tasks() const { return tasks_; }
    int nextId() const { return nextId_; }

    // Text format: a "# cli-todo v2" header, then one
    // "id<TAB>done<TAB>priority<TAB>text" line per task, where done is 0 or 1
    // and priority is L, N or H. Files with a v1 header (no priority column)
    // still load, with every task at normal priority.
    void save(std::ostream& out) const;
    static TodoList load(std::istream& in);  // throws std::runtime_error

    // A missing file loads as an empty list.
    static TodoList loadFile(const std::string& path);
    void saveFile(const std::string& path) const;

private:
    Task* findMut(int id);

    std::vector<Task> tasks_;
    int nextId_ = 1;
};

// The list as a Markdown task list in display order, one
// "- [ ] text" / "- [x] **text**" line per task (high priority in bold,
// low priority in italics). Markdown-special characters in the text are
// backslash-escaped.
std::string toMarkdown(const TodoList& list);

// Parses a Markdown task list such as toMarkdown() produces and adds every
// item to `list` as a new task, returning how many were added. Items start
// with "- [ ] ", "- [x] " (or "* ", or an upper-case X); bold text becomes
// high priority, "_text_" / "*text*" low priority, and backslash escapes are
// undone, so export --md followed by import --md round-trips text,
// done state and priority. Other lines (headings, prose) are ignored.
int importMarkdown(TodoList& list, std::istream& in);

// The list as RFC 4180 CSV in display order: an "id,done,priority,text"
// header, then one row per task with done as "yes"/"no" and the priority
// name. Text containing a comma, quote or CR/LF is quoted, with embedded
// quotes doubled.
std::string toCsv(const TodoList& list);

// The list as a JSON array in display order, one object per line:
// {"id":1,"done":false,"priority":"normal","text":"buy milk"}. Quotes,
// backslashes and control characters in the text are escaped.
std::string toJson(const TodoList& list);

// "[ ] 3  buy milk" / "[x] 4  call mum" / "[ ] 5  (high) pay rent"
std::string format(const Task& t);

}  // namespace todo
