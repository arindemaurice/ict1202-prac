#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

struct Student {
    int id{};
    string name;
    int age{};
    double marks{};
};

const string DATA_FILE = "students.txt";
vector<Student> students;

// ---------- Input helpers ----------
int readInt(const string& prompt, int minValue, int maxValue) {
    int value;

    while (true) {
        cout << prompt;
        if (cin >> value && value >= minValue && value <= maxValue) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        cout << "Invalid input. Enter a number from "
             << minValue << " to " << maxValue << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

double readMarks(const string& prompt) {
    double value;

    while (true) {
        cout << prompt;
        if (cin >> value && value >= 0.0 && value <= 100.0) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        cout << "Marks must be between 0 and 100.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readName(const string& prompt) {
    string value;

    while (true) {
        cout << prompt;
        getline(cin, value);

        if (!value.empty()) {
            return value;
        }

        cout << "Name cannot be empty.\n";
    }
}

int findStudentIndex(int id) {
    for (size_t i = 0; i < students.size(); ++i) {
        if (students[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ---------- File storage ----------
void loadStudents() {
    ifstream file(DATA_FILE);
    if (!file) return;

    Student student;
    while (file >> student.id
                >> student.age
                >> student.marks
                >> quoted(student.name)) {
        students.push_back(student);
    }
}

void saveStudents() {
    ofstream file(DATA_FILE);

    if (!file) {
        cout << "Warning: Could not save student records.\n";
        return;
    }

    for (const Student& student : students) {
        file << student.id << ' '
             << student.age << ' '
             << student.marks << ' '
             << quoted(student.name) << '\n';
    }
}

// ---------- Student operations ----------
void addStudent() {
    cout << "\n--- Add Student ---\n";

    int id = readInt("Student ID: ", 1, 999999999);
    if (findStudentIndex(id) != -1) {
        cout << "A student with that ID already exists.\n";
        return;
    }

    Student student;
    student.id = id;
    student.name = readName("Full name: ");
    student.age = readInt("Age: ", 1, 120);
    student.marks = readMarks("Marks (0-100): ");

    students.push_back(student);
    saveStudents();

    cout << "Student added successfully.\n";
}

void displayStudents() {
    cout << "\n--- Student Records ---\n";

    if (students.empty()) {
        cout << "No student records found.\n";
        return;
    }

    cout << left << setw(12) << "ID"
         << setw(28) << "NAME"
         << setw(8) << "AGE"
         << setw(10) << "MARKS"
         << "GRADE\n";
    cout << string(68, '-') << '\n';

    for (const Student& student : students) {
        char grade = student.marks >= 80 ? 'A' :
                     student.marks >= 70 ? 'B' :
                     student.marks >= 60 ? 'C' :
                     student.marks >= 50 ? 'D' : 'F';

        cout << left << setw(12) << student.id
             << setw(28) << student.name.substr(0, 26)
             << setw(8) << student.age
             << setw(10) << fixed << setprecision(2) << student.marks
             << grade << '\n';
    }
}

void searchStudent() {
    cout << "\n--- Search Student ---\n";
    int id = readInt("Enter student ID: ", 1, 999999999);
    int index = findStudentIndex(id);

    if (index == -1) {
        cout << "Student not found.\n";
        return;
    }

    const Student& student = students[index];
    cout << "\nID: " << student.id
         << "\nName: " << student.name
         << "\nAge: " << student.age
         << "\nMarks: " << fixed << setprecision(2) << student.marks
         << "\n";
}

void updateMarks() {
    cout << "\n--- Update Student Marks ---\n";
    int id = readInt("Enter student ID: ", 1, 999999999);
    int index = findStudentIndex(id);

    if (index == -1) {
        cout << "Student not found.\n";
        return;
    }

    cout << "Current marks: " << students[index].marks << '\n';
    students[index].marks = readMarks("New marks (0-100): ");
    saveStudents();

    cout << "Marks updated successfully.\n";
}

void deleteStudent() {
    cout << "\n--- Delete Student ---\n";
    int id = readInt("Enter student ID: ", 1, 999999999);
    int index = findStudentIndex(id);

    if (index == -1) {
        cout << "Student not found.\n";
        return;
    }

    cout << "Delete record for " << students[index].name << "? (y/n): ";
    char choice;
    cin >> choice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (choice == 'y' || choice == 'Y') {
        students.erase(students.begin() + index);
        saveStudents();
        cout << "Student record deleted.\n";
    } else {
        cout << "Delete cancelled.\n";
    }
}

void showPerformanceReport() {
    cout << "\n--- Performance Report ---\n";

    if (students.empty()) {
        cout << "No records available to calculate.\n";
        return;
    }

    double total = 0.0;
    const Student* highest = &students.front();
    const Student* lowest = &students.front();
    int passed = 0;

    for (const Student& student : students) {
        total += student.marks;

        if (student.marks > highest->marks) highest = &student;
        if (student.marks < lowest->marks) lowest = &student;
        if (student.marks >= 50.0) ++passed;
    }

    cout << fixed << setprecision(2);
    cout << "Number of students: " << students.size() << '\n'
         << "Average marks: " << total / students.size() << '\n'
         << "Highest: " << highest->name << " (" << highest->marks << ")\n"
         << "Lowest: " << lowest->name << " (" << lowest->marks << ")\n"
         << "Passed: " << passed << '\n'
         << "Failed: " << students.size() - passed << '\n';
}

void sortByMarks() {
    if (students.empty()) {
        cout << "\nNo records to sort.\n";
        return;
    }

    sort(students.begin(), students.end(),
         [](const Student& a, const Student& b) {
             return a.marks > b.marks;
         });

    saveStudents();
    cout << "\nStudents sorted from highest to lowest marks.\n";
    displayStudents();
}

// ---------- Main menu ----------
void showMenu() {
    cout << "\n========== STUDENT MANAGEMENT SYSTEM ==========\n"
         << "1. Add student\n"
         << "2. Display all students\n"
         << "3. Search student by ID\n"
         << "4. Update student marks\n"
         << "5. Delete student\n"
         << "6. View performance report\n"
         << "7. Sort students by marks\n"
         << "0. Save and exit\n"
         << "================================================\n";
}

int main() {
    loadStudents();

    cout << "Welcome to the Student Management System.\n";
    cout << students.size() << " student record(s) loaded.\n";

    while (true) {
        showMenu();
        int choice = readInt("Choose an option: ", 0, 7);

        switch (choice) {
            case 1: addStudent(); break;
            case 2: displayStudents(); break;
            case 3: searchStudent(); break;
            case 4: updateMarks(); break;
            case 5: deleteStudent(); break;
            case 6: showPerformanceReport(); break;
            case 7: sortByMarks(); break;
            case 0:
                saveStudents();
                cout << "Records saved. Goodbye!\n";
                return 0;
        }
    }
}
