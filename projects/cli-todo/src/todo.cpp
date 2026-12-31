#include "todo.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>

namespace todo {

namespace {

const char* const kHeaderV1 = "# cli-todo v1";
const char* const kHeaderV2 = "# cli-todo v2";
const std::string kNextIdPrefix = "# next-id ";

char priorityCode(Priority p) {
    switch (p) {
        case Priority::Low: return 'L';
        case Priority::High: return 'H';
        default: return 'N';
    }
}

// Keep each task on a single line of the file.
std::string sanitize(std::string s) {
    std::replace(s.begin(), s.end(), '\n', ' ');
    std::replace(s.begin(), s.end(), '\r', ' ');
    return s;
}

}  // namespace

std::optional<Priority> parsePriority(const std::string& s) {
    if (s == "low" || s == "l") return Priority::Low;
    if (s == "normal" || s == "n") return Priority::Normal;
    if (s == "high" || s == "h") return Priority::High;
    return std::nullopt;
}

const char* priorityName(Priority p) {
    switch (p) {
        case Priority::Low: return "low";
        case Priority::High: return "high";
        default: return "normal";
    }
}

int TodoList::add(const std::string& text, Priority p) {
    Task t;
    t.id = nextId_++;
    t.text = sanitize(text);
    t.priority = p;
    tasks_.push_back(t);
    return t.id;
}

Task* TodoList::findMut(int id) {
    for (auto& t : tasks_)
        if (t.id == id) return &t;
    return nullptr;
}

std::optional<Task> TodoList::find(int id) const {
    for (const auto& t : tasks_)
        if (t.id == id) return t;
    return std::nullopt;
}

bool TodoList::complete(int id) {
    Task* t = findMut(id);
    if (!t) return false;
    t->done = true;
    return true;
}

bool TodoList::reopen(int id) {
    Task* t = findMut(id);
    if (!t) return false;
    t->done = false;
    return true;
}

bool TodoList::remove(int id) {
    auto it = std::find_if(tasks_.begin(), tasks_.end(),
                           [id](const Task& t) { return t.id == id; });
    if (it == tasks_.end()) return false;
    tasks_.erase(it);
    return true;
}

bool TodoList::edit(int id, const std::string& text) {
    Task* t = findMut(id);
    if (!t) return false;
    t->text = sanitize(text);
    return true;
}

bool TodoList::append(int id, const std::string& more) {
    Task* t = findMut(id);
    if (!t) return false;
    const std::string extra = sanitize(more);
    if (extra.empty()) return true;
    if (!t->text.empty()) t->text += ' ';
    t->text += extra;
    return true;
}

bool TodoList::prepend(int id, const std::string& more) {
    Task* t = findMut(id);
    if (!t) return false;
    const std::string extra = sanitize(more);
    if (extra.empty()) return true;
    t->text = t->text.empty() ? extra : extra + ' ' + t->text;
    return true;
}

std::optional<int> TodoList::substitute(int id, const std::string& from,
                                        const std::string& to) {
    Task* t = findMut(id);
    if (!t) return std::nullopt;
    const std::string needle = sanitize(from);
    if (needle.empty()) return 0;
    const std::string repl = sanitize(to);
    std::string out;
    int count = 0;
    std::size_t pos = 0;
    for (std::size_t hit; (hit = t->text.find(needle, pos)) != std::string::npos;) {
        out.append(t->text, pos, hit - pos);
        out += repl;
        pos = hit + needle.size();
        ++count;
    }
    if (count == 0) return 0;
    out.append(t->text, pos, std::string::npos);
    t->text = out;
    return count;
}

std::optional<int> TodoList::duplicate(int id) {
    const std::optional<Task> src = find(id);
    if (!src) return std::nullopt;
    return add(src->text, src->priority);
}

bool TodoList::setPriority(int id, Priority p) {
    Task* t = findMut(id);
    if (!t) return false;
    t->priority = p;
    return true;
}

int TodoList::completeAll() {
    int n = 0;
    for (Task& t : tasks_) {
        if (!t.done) {
            t.done = true;
            ++n;
        }
    }
    return n;
}

int TodoList::completeMatching(const std::string& needle) {
    if (needle.empty()) return 0;
    int n = 0;
    for (const Task& match : search(needle)) {
        Task* t = findMut(match.id);
        if (t && !t->done) {
            t->done = true;
            ++n;
        }
    }
    return n;
}

int TodoList::setPriorityMatching(const std::string& needle, Priority p) {
    if (needle.empty()) return 0;
    int n = 0;
    for (const Task& match : search(needle)) {
        Task* t = findMut(match.id);
        if (t && t->priority != p) {
            t->priority = p;
            ++n;
        }
    }
    return n;
}

int TodoList::reopenMatching(const std::string& needle) {
    if (needle.empty()) return 0;
    int n = 0;
    for (const Task& match : search(needle)) {
        Task* t = findMut(match.id);
        if (t && t->done) {
            t->done = false;
            ++n;
        }
    }
    return n;
}

int TodoList::removeMatching(const std::string& needle) {
    if (needle.empty()) return 0;
    int n = 0;
    for (const Task& match : search(needle)) {
        if (remove(match.id)) ++n;
    }
    return n;
}

int TodoList::reopenAll() {
    int n = 0;
    for (Task& t : tasks_) {
        if (t.done) {
            t.done = false;
            ++n;
        }
    }
    return n;
}

int TodoList::clearDone() {
    auto before = tasks_.size();
    tasks_.erase(std::remove_if(tasks_.begin(), tasks_.end(),
                                [](const Task& t) { return t.done; }),
                 tasks_.end());
    return static_cast<int>(before - tasks_.size());
}

std::vector<Task> TodoList::sorted() const {
    std::vector<Task> out = tasks_;
    std::stable_sort(out.begin(), out.end(), [](const Task& a, const Task& b) {
        if (a.priority != b.priority) return a.priority > b.priority;
        return a.id < b.id;
    });
    return out;
}

std::vector<Task> TodoList::search(const std::string& needle) const {
    auto lower = [](std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    const std::string n = lower(needle);
    std::vector<Task> out;
    for (const auto& t : sorted())
        if (lower(t.text).find(n) != std::string::npos) out.push_back(t);
    return out;
}

std::optional<Task> TodoList::nextPending() const {
    const Task* best = nullptr;
    for (const auto& t : tasks_) {
        if (t.done) continue;
        if (!best || t.priority > best->priority ||
            (t.priority == best->priority && t.id < best->id))
            best = &t;
    }
    if (!best) return std::nullopt;
    return *best;
}

Stats TodoList::stats() const {
    Stats s;
    for (const auto& t : tasks_) {
        ++s.total;
        if (t.done) {
            ++s.done;
        } else {
            ++s.pending;
            ++s.pendingByPriority[static_cast<int>(t.priority)];
        }
    }
    return s;
}

void TodoList::save(std::ostream& out) const {
    out << kHeaderV2 << '\n';
    // Remember the id counter so ids of removed or cleared tasks are not
    // handed out again after a reload. Older readers skip it as a comment.
    out << kNextIdPrefix << nextId_ << '\n';
    for (const auto& t : tasks_)
        out << t.id << '\t' << (t.done ? 1 : 0) << '\t' << priorityCode(t.priority) << '\t'
            << t.text << '\n';
}

TodoList TodoList::load(std::istream& in) {
    TodoList list;
    std::string line;
    int lineNo = 0;
    int version = 1;
    while (std::getline(in, line)) {
        ++lineNo;
        if (line == kHeaderV2) version = 2;
        if (line == kHeaderV1) version = 1;
        if (line.compare(0, kNextIdPrefix.size(), kNextIdPrefix) == 0) {
            // Ignore an unparsable counter: ids are still derived from tasks.
            try {
                int n = std::stoi(line.substr(kNextIdPrefix.size()));
                if (n > 0) list.nextId_ = std::max(list.nextId_, n);
            } catch (const std::logic_error&) {
            }
            continue;
        }
        if (line.empty() || line[0] == '#') continue;
        auto bad = [&] {
            return std::runtime_error("malformed task on line " + std::to_string(lineNo));
        };
        size_t a = line.find('\t');
        if (a == std::string::npos) throw bad();
        size_t b = line.find('\t', a + 1);
        if (b == std::string::npos) throw bad();
        Task t;
        try {
            size_t used = 0;
            t.id = std::stoi(line.substr(0, a), &used);
            if (used != a || t.id <= 0) throw bad();
        } catch (const std::logic_error&) {
            throw bad();
        }
        std::string done = line.substr(a + 1, b - a - 1);
        if (done != "0" && done != "1") throw bad();
        t.done = done == "1";
        if (version >= 2) {
            size_t c = line.find('\t', b + 1);
            if (c != b + 2) throw bad();
            switch (line[b + 1]) {
                case 'L': t.priority = Priority::Low; break;
                case 'N': t.priority = Priority::Normal; break;
                case 'H': t.priority = Priority::High; break;
                default: throw bad();
            }
            b = c;
        }
        t.text = line.substr(b + 1);
        if (list.findMut(t.id)) throw bad();
        list.tasks_.push_back(t);
        list.nextId_ = std::max(list.nextId_, t.id + 1);
    }
    return list;
}

TodoList TodoList::loadFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) return TodoList{};
    return load(in);
}

void TodoList::saveFile(const std::string& path) const {
    // Write to a sibling temp file and rename it over the target, so an
    // interrupted save never leaves a truncated or half-written list behind.
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) throw std::runtime_error("cannot write " + tmp);
        save(out);
        out.flush();
        if (!out) {
            std::remove(tmp.c_str());
            throw std::runtime_error("error writing " + tmp);
        }
    }
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        std::remove(tmp.c_str());
        throw std::runtime_error("cannot replace " + path);
    }
}

std::string format(const Task& t) {
    std::string out = std::string(t.done ? "[x] " : "[ ] ") + std::to_string(t.id) + "  ";
    if (t.priority != Priority::Normal) out += std::string("(") + priorityName(t.priority) + ") ";
    return out + t.text;
}

std::string toCsv(const TodoList& list) {
    std::string out = "id,done,priority,text\r\n";
    for (const auto& t : list.sorted()) {
        std::string text = t.text;
        if (text.find_first_of(",\"\r\n") != std::string::npos) {
            std::string quoted = "\"";
            for (char c : text) {
                if (c == '"') quoted += '"';
                quoted += c;
            }
            text = quoted + '"';
        }
        out += std::to_string(t.id) + (t.done ? ",yes," : ",no,") + priorityName(t.priority) +
               "," + text + "\r\n";
    }
    return out;
}

std::string toJson(const TodoList& list) {
    static const char* const kHex = "0123456789abcdef";
    std::string out = "[";
    bool first = true;
    for (const auto& t : list.sorted()) {
        std::string text;
        for (char ch : t.text) {
            const unsigned char c = static_cast<unsigned char>(ch);
            if (c == '"' || c == '\\') {
                text += '\\';
                text += ch;
            } else if (c < 0x20) {
                text += "\\u00";
                text += kHex[c >> 4];
                text += kHex[c & 0xF];
            } else {
                text += ch;
            }
        }
        out += first ? "\n  " : ",\n  ";
        first = false;
        out += "{\"id\":" + std::to_string(t.id) + ",\"done\":" + (t.done ? "true" : "false") +
               ",\"priority\":\"" + priorityName(t.priority) + "\",\"text\":\"" + text + "\"}";
    }
    out += first ? "]\n" : "\n]\n";
    return out;
}

std::string toMarkdown(const TodoList& list) {
    std::string out;
    for (const auto& t : list.sorted()) {
        std::string text;
        for (char c : t.text) {
            if (std::string("\\`*_[]<>#|").find(c) != std::string::npos) text += '\\';
            text += c;
        }
        if (t.priority == Priority::High) text = "**" + text + "**";
        else if (t.priority == Priority::Low) text = "_" + text + "_";
        out += t.done ? "- [x] " : "- [ ] ";
        out += text;
        out += '\n';
    }
    return out;
}

namespace {

bool wrappedIn(const std::string& s, const std::string& mark) {
    // The closing mark must not itself be backslash-escaped.
    if (s.size() < 2 * mark.size() + 1) return false;
    if (s.compare(0, mark.size(), mark) != 0) return false;
    if (s.compare(s.size() - mark.size(), mark.size(), mark) != 0) return false;
    std::size_t backslashes = 0;
    for (std::size_t i = s.size() - mark.size(); i > 0 && s[i - 1] == '\\'; --i) ++backslashes;
    return backslashes % 2 == 0;
}

std::string unescapeMarkdown(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) ++i;
        out += s[i];
    }
    return out;
}

}  // namespace

int importMarkdown(TodoList& list, std::istream& in) {
    int added = 0;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        line = line.substr(start);
        if (line.size() < 6 || (line[0] != '-' && line[0] != '*') || line[1] != ' ' ||
            line[2] != '[' || line[4] != ']' || line[5] != ' ')
            continue;
        const char box = line[3];
        if (box != ' ' && box != 'x' && box != 'X') continue;
        std::string text = line.substr(6);
        while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) text.pop_back();

        Priority prio = Priority::Normal;
        if (wrappedIn(text, "**")) {
            prio = Priority::High;
            text = text.substr(2, text.size() - 4);
        } else if (wrappedIn(text, "_") || wrappedIn(text, "*")) {
            prio = Priority::Low;
            text = text.substr(1, text.size() - 2);
        }
        text = unescapeMarkdown(text);
        if (text.empty()) continue;
        const int id = list.add(text, prio);
        if (box != ' ') list.complete(id);
        ++added;
    }
    return added;
}

}  // namespace todo
