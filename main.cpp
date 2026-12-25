// FILE NAME: Task-Tracker                                                   **
// CREATOR: Godspower Government                                             **
// DATE: 12/15/2025                                                          **
// DESCRIPTION: This is a CLI Task-Tracker Program.                          **
//                                                                           **
// Copyright: Do not modify or make copy of this code without authorization  **
// ****************************************************************************

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <vector>
using namespace std;

struct Task {
    int id;
    string description;
    string status;
};

bool parseId(const string& text, int& id) {
    const char* end = text.data() + text.size();
    auto result = from_chars(text.data(), end, id);
    return result.ec == errc{} && result.ptr == end && id > 0;
}

bool validDescription(const string& text) {
    return text.find_first_not_of(" \t\r\n") != string::npos &&
           text.find_first_of("|\r\n") == string::npos;
}

bool loadTasksFromFile(vector<Task>& tasks) {
    error_code error;
    if (!filesystem::exists("tasks.txt", error)) {
        return !error;  // A missing file is normal on the first run.
    }

    ifstream file("tasks.txt");
    if (!file) return false;

    set<int> ids;
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto first = line.find('|');
        if (first == string::npos) return false;
        auto second = line.find('|', first + 1);
        if (second == string::npos) return false;

        Task task{};
        if (!parseId(line.substr(0, first), task.id) || !ids.insert(task.id).second)
            return false;
        task.description = line.substr(first + 1, second - first - 1);
        task.status = line.substr(second + 1);
        if (!validDescription(task.description) ||
            (task.status != "todo" && task.status != "done"))
            return false;
        tasks.push_back(task);
    }
    return file.eof() && !file.bad();
}

bool saveTasksToFile(const vector<Task>& tasks) {
    ofstream file("tasks.txt");
    for (const auto& task : tasks) {
        file << task.id << '|' << task.description << '|' << task.status << '\n';
    }
    file.close();
    return !file.fail();
}

int main(int argc, char* argv[]) {
    const string command = argc > 1 ? argv[1] : "";
    if (!((command == "list" && argc == 2) ||
          ((command == "add" || command == "mark-done" || command == "delete") && argc == 3))) {
        cerr << "Usage: task list | add \"description\" | mark-done ID | delete ID\n";
        return 1;
    }

    vector<Task> tasks;
    if (!loadTasksFromFile(tasks)) {
        cerr << "Cannot read tasks.txt. Check file permissions, format and duplicate IDs.\n";
        return 1;
    }

    if (command == "list") {
        if (tasks.empty()) cout << "No tasks found.\n";
        for (const auto& task : tasks)
            cout << "[" << task.id << "] " << task.description << " (" << task.status << ")\n";
        return 0;
    }

    string message;
    if (command == "add") {
        string description = argv[2];
        if (!validDescription(description)) {
            cerr << "Use a nonblank, single-line description without '|'.\n";
            return 1;
        }
        // Deleting a task can leave gaps, so the count is not a safe ID.
        int largest = 0;
        for (const auto& task : tasks) largest = max(largest, task.id);
        if (largest == numeric_limits<int>::max()) {
            cerr << "Task ID limit reached.\n";
            return 1;
        }
        int id = largest + 1;
        tasks.push_back({id, description, "todo"});
        message = "Task added: (" + to_string(id) + ") " + description;
    } else {
        int id;
        if (!parseId(argv[2], id)) {
            cerr << "Enter a positive integer task ID.\n";
            return 1;
        }
        auto task = find_if(tasks.begin(), tasks.end(),
                            [id](const Task& item) { return item.id == id; });
        if (task == tasks.end()) {
            cerr << "Task does not exist.\n";
            return 1;
        }
        if (command == "mark-done") {
            task->status = "done";
            message = "Task marked done.";
        } else {
            tasks.erase(task);
            message = "Task deleted.";
        }
    }

    if (!saveTasksToFile(tasks)) {
        cerr << "Could not save tasks.txt.\n";
        return 1;
    }
    cout << message << '\n';
    return 0;
}
