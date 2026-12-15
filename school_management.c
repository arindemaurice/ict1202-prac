/*
 * SCHOOL STUDENT MANAGEMENT SYSTEM
 * Language: C (C99)
 *
 * Features:
 * - Student registration and deletion
 * - Subject registration and removal
 * - Marks entry and editing by student and subject
 * - Individual report: subject marks, total, average, grade and status
 * - Class results and ranking
 * - Subject performance statistics
 * - Automatic file saving in students.txt, subjects.txt and marks.txt
 *
 * Compile:
 *   gcc -std=c99 -Wall -Wextra -pedantic school_management.c -o school_management
 *
 * Run:
 *   ./school_management       (Linux/macOS)
 *   .\school_management.exe  (Windows PowerShell)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define MAX_STUDENTS 500
#define MAX_SUBJECTS 100
#define MAX_NAME 100
#define MAX_CODE 20
#define LINE_SIZE 256

#define STUDENTS_FILE "students.txt"
#define SUBJECTS_FILE "subjects.txt"
#define MARKS_FILE "marks.txt"

typedef struct {
    int id;
    char name[MAX_NAME];
    int age;
} Student;

typedef struct {
    char code[MAX_CODE];
    char name[MAX_NAME];
} Subject;

typedef struct {
    int student_id;
    char subject_code[MAX_CODE];
    double mark;
} MarkRecord;

static Student students[MAX_STUDENTS];
static Subject subjects[MAX_SUBJECTS];
static MarkRecord marks[MAX_STUDENTS * MAX_SUBJECTS];

static int student_count = 0;
static int subject_count = 0;
static int mark_count = 0;

/* ---------- Input and utility functions ---------- */

static void trim_newline(char *text) {
    size_t length = strlen(text);
    while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r')) {
        text[--length] = '\0';
    }
}

static void read_text(const char *prompt, char *output, size_t capacity) {
    for (;;) {
        size_t i;
        int has_pipe = 0;

        printf("%s", prompt);
        if (fgets(output, (int)capacity, stdin) == NULL) {
            printf("\nInput ended. Exiting.\n");
            exit(EXIT_SUCCESS);
        }

        trim_newline(output);

        /* Discard excess characters if the input did not fit. */
        if (strchr(output, '\n') == NULL && strlen(output) == capacity - 1) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
                /* discard */
            }
        }

        for (i = 0; output[i] != '\0'; ++i) {
            if (output[i] == '|') {
                has_pipe = 1;
                break;
            }
        }

        if (output[0] != '\0' && !has_pipe) {
            return;
        }

        printf("Please enter a value. The | character is not allowed.\n");
    }
}

static int read_int(const char *prompt, int minimum, int maximum) {
    char input[LINE_SIZE];
    char *end;
    long value;

    for (;;) {
        printf("%s", prompt);
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nInput ended. Exiting.\n");
            exit(EXIT_SUCCESS);
        }

        errno = 0;
        value = strtol(input, &end, 10);

        while (isspace((unsigned char)*end)) {
            ++end;
        }

        if (errno == 0 && end != input && *end == '\0' &&
            value >= minimum && value <= maximum) {
            return (int)value;
        }

        printf("Enter a whole number from %d to %d.\n", minimum, maximum);
    }
}

static double read_mark(const char *prompt) {
    char input[LINE_SIZE];
    char *end;
    double value;

    for (;;) {
        printf("%s", prompt);
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nInput ended. Exiting.\n");
            exit(EXIT_SUCCESS);
        }

        errno = 0;
        value = strtod(input, &end);

        while (isspace((unsigned char)*end)) {
            ++end;
        }

        if (errno == 0 && end != input && *end == '\0' &&
            value >= 0.0 && value <= 100.0) {
            return value;
        }

        printf("Enter a valid mark from 0 to 100.\n");
    }
}

static void read_code(const char *prompt, char *code, size_t capacity) {
    size_t i;

    for (;;) {
        read_text(prompt, code, capacity);

        if (strlen(code) >= capacity) {
            printf("Code is too long.\n");
            continue;
        }

        for (i = 0; code[i] != '\0'; ++i) {
            unsigned char ch = (unsigned char)code[i];
            if (!isalnum(ch) && ch != '_' && ch != '-') {
                break;
            }
            code[i] = (char)toupper(ch);
        }

        if (code[i] == '\0') {
            return;
        }

        printf("Use letters, numbers, hyphens or underscores only.\n");
    }
}

static int find_student(int id) {
    int i;
    for (i = 0; i < student_count; ++i) {
        if (students[i].id == id) {
            return i;
        }
    }
    return -1;
}

static int find_subject(const char *code) {
    int i;
    for (i = 0; i < subject_count; ++i) {
        if (strcmp(subjects[i].code, code) == 0) {
            return i;
        }
    }
    return -1;
}

static int find_mark(int student_id, const char *subject_code) {
    int i;
    for (i = 0; i < mark_count; ++i) {
        if (marks[i].student_id == student_id &&
            strcmp(marks[i].subject_code, subject_code) == 0) {
            return i;
        }
    }
    return -1;
}

static char grade_for(double average) {
    if (average >= 80.0) return 'A';
    if (average >= 70.0) return 'B';
    if (average >= 60.0) return 'C';
    if (average >= 50.0) return 'D';
    return 'F';
}

static const char *status_for(double average) {
    return average >= 50.0 ? "PASS" : "BELOW PASS";
}

/* ---------- File storage ---------- */

static void save_students(void) {
    FILE *file = fopen(STUDENTS_FILE, "w");
    int i;

    if (file == NULL) {
        printf("Warning: Could not save %s.\n", STUDENTS_FILE);
        return;
    }

    for (i = 0; i < student_count; ++i) {
        fprintf(file, "%d|%s|%d\n",
                students[i].id, students[i].name, students[i].age);
    }
    fclose(file);
}

static void save_subjects(void) {
    FILE *file = fopen(SUBJECTS_FILE, "w");
    int i;

    if (file == NULL) {
        printf("Warning: Could not save %s.\n", SUBJECTS_FILE);
        return;
    }

    for (i = 0; i < subject_count; ++i) {
        fprintf(file, "%s|%s\n", subjects[i].code, subjects[i].name);
    }
    fclose(file);
}

static void save_marks(void) {
    FILE *file = fopen(MARKS_FILE, "w");
    int i;

    if (file == NULL) {
        printf("Warning: Could not save %s.\n", MARKS_FILE);
        return;
    }

    for (i = 0; i < mark_count; ++i) {
        fprintf(file, "%d|%s|%.2f\n",
                marks[i].student_id, marks[i].subject_code, marks[i].mark);
    }
    fclose(file);
}

static void save_all(void) {
    save_students();
    save_subjects();
    save_marks();
}

static void load_students(void) {
    FILE *file = fopen(STUDENTS_FILE, "r");
    char line[LINE_SIZE];

    if (file == NULL) return;

    while (fgets(line, sizeof(line), file) != NULL &&
           student_count < MAX_STUDENTS) {
        Student item;
        char *id_text;
        char *name_text;
        char *age_text;

        trim_newline(line);
        id_text = strtok(line, "|");
        name_text = strtok(NULL, "|");
        age_text = strtok(NULL, "|");

        if (id_text == NULL || name_text == NULL || age_text == NULL) continue;

        item.id = atoi(id_text);
        item.age = atoi(age_text);

        if (item.id <= 0 || item.age <= 0 ||
            strlen(name_text) >= sizeof(item.name) ||
            find_student(item.id) != -1) {
            continue;
        }

        strcpy(item.name, name_text);
        students[student_count++] = item;
    }

    fclose(file);
}

static void load_subjects(void) {
    FILE *file = fopen(SUBJECTS_FILE, "r");
    char line[LINE_SIZE];

    if (file == NULL) return;

    while (fgets(line, sizeof(line), file) != NULL &&
           subject_count < MAX_SUBJECTS) {
        Subject item;
        char *code_text;
        char *name_text;

        trim_newline(line);
        code_text = strtok(line, "|");
        name_text = strtok(NULL, "|");

        if (code_text == NULL || name_text == NULL) continue;
        if (strlen(code_text) >= sizeof(item.code) ||
            strlen(name_text) >= sizeof(item.name) ||
            find_subject(code_text) != -1) {
            continue;
        }

        strcpy(item.code, code_text);
        strcpy(item.name, name_text);
        subjects[subject_count++] = item;
    }

    fclose(file);
}

static void load_marks(void) {
    FILE *file = fopen(MARKS_FILE, "r");
    char line[LINE_SIZE];

    if (file == NULL) return;

    while (fgets(line, sizeof(line), file) != NULL &&
           mark_count < MAX_STUDENTS * MAX_SUBJECTS) {
        char *id_text;
        char *code_text;
        char *mark_text;
        int id;
        double value;

        trim_newline(line);
        id_text = strtok(line, "|");
        code_text = strtok(NULL, "|");
        mark_text = strtok(NULL, "|");

        if (id_text == NULL || code_text == NULL || mark_text == NULL) continue;

        id = atoi(id_text);
        value = atof(mark_text);

        if (find_student(id) == -1 || find_subject(code_text) == -1 ||
            value < 0.0 || value > 100.0 ||
            find_mark(id, code_text) != -1) {
            continue;
        }

        marks[mark_count].student_id = id;
        strcpy(marks[mark_count].subject_code, code_text);
        marks[mark_count].mark = value;
        ++mark_count;
    }

    fclose(file);
}

/* ---------- Academic calculations ---------- */

static double student_total(int student_id, int *count) {
    int i;
    double total = 0.0;
    *count = 0;

    for (i = 0; i < mark_count; ++i) {
        if (marks[i].student_id == student_id) {
            total += marks[i].mark;
            ++(*count);
        }
    }
    return total;
}

static double student_average(int student_id, int *count) {
    double total = student_total(student_id, count);
    if (*count == 0) return -1.0;
    return total / *count;
}

/* ---------- Subject management ---------- */

static void list_subjects(void) {
    int i;

    printf("\n================ REGISTERED SUBJECTS ================\n");
    if (subject_count == 0) {
        printf("No subjects have been registered.\n");
        return;
    }

    printf("%-16s %-40s\n", "SUBJECT CODE", "SUBJECT NAME");
    printf("-----------------------------------------------------\n");

    for (i = 0; i < subject_count; ++i) {
        printf("%-16s %-40s\n",
               subjects[i].code, subjects[i].name);
    }
}

static void add_subject(void) {
    Subject item;

    if (subject_count >= MAX_SUBJECTS) {
        printf("Subject storage is full.\n");
        return;
    }

    printf("\n--- ADD SUBJECT ---\n");
    read_code("Subject code (e.g. MATH): ", item.code, sizeof(item.code));

    if (find_subject(item.code) != -1) {
        printf("That subject code already exists.\n");
        return;
    }

    read_text("Subject name: ", item.name, sizeof(item.name));
    subjects[subject_count++] = item;
    save_subjects();

    printf("Subject registered successfully.\n");
}

static void remove_subject(void) {
    char code[MAX_CODE];
    int index;
    int i;
    int answer;

    list_subjects();
    if (subject_count == 0) return;

    read_code("Enter subject code to remove: ", code, sizeof(code));
    index = find_subject(code);

    if (index == -1) {
        printf("Subject not found.\n");
        return;
    }

    printf("Remove %s and all marks recorded for it? (1 = Yes, 0 = No): ",
           subjects[index].name);
    answer = read_int("", 0, 1);

    if (answer != 1) {
        printf("Removal cancelled.\n");
        return;
    }

    for (i = index; i < subject_count - 1; ++i) {
        subjects[i] = subjects[i + 1];
    }
    --subject_count;

    /* Remove every mark belonging to this subject. */
    for (i = 0; i < mark_count;) {
        if (strcmp(marks[i].subject_code, code) == 0) {
            int j;
            for (j = i; j < mark_count - 1; ++j) {
                marks[j] = marks[j + 1];
            }
            --mark_count;
        } else {
            ++i;
        }
    }

    save_all();
    printf("Subject and its marks have been removed.\n");
}

static void subject_menu(void) {
    int choice;

    do {
        printf("\n============== SUBJECT MANAGEMENT ==============\n");
        printf("1. Add subject\n");
        printf("2. View subjects\n");
        printf("3. Remove subject\n");
        printf("0. Return to main menu\n");

        choice = read_int("Choose: ", 0, 3);

        switch (choice) {
            case 1: add_subject(); break;
            case 2: list_subjects(); break;
            case 3: remove_subject(); break;
            case 0: break;
        }
    } while (choice != 0);
}

/* ---------- Student management ---------- */

static void add_student(void) {
    Student item;

    if (student_count >= MAX_STUDENTS) {
        printf("Student storage is full.\n");
        return;
    }

    printf("\n--- REGISTER STUDENT ---\n");
    item.id = read_int("Admission number: ", 1, 999999999);

    if (find_student(item.id) != -1) {
        printf("That admission number is already registered.\n");
        return;
    }

    read_text("Student full name: ", item.name, sizeof(item.name));
    item.age = read_int("Age: ", 1, 120);

    students[student_count++] = item;
    save_students();

    printf("Student registered successfully.\n");
}

static void list_students(void) {
    int i;

    printf("\n================ REGISTERED STUDENTS ================\n");
    if (student_count == 0) {
        printf("No students registered.\n");
        return;
    }

    printf("%-14s %-35s %-8s\n", "ADMISSION NO.", "STUDENT NAME", "AGE");
    printf("-----------------------------------------------------\n");

    for (i = 0; i < student_count; ++i) {
        printf("%-14d %-35s %-8d\n",
               students[i].id, students[i].name, students[i].age);
    }
}

static void delete_student(void) {
    int id;
    int index;
    int answer;
    int i;

    id = read_int("Admission number to delete: ", 1, 999999999);
    index = find_student(id);

    if (index == -1) {
        printf("Student not found.\n");
        return;
    }

    printf("Delete %s and all their marks? (1 = Yes, 0 = No): ",
           students[index].name);
    answer = read_int("", 0, 1);

    if (answer != 1) {
        printf("Deletion cancelled.\n");
        return;
    }

    for (i = index; i < student_count - 1; ++i) {
        students[i] = students[i + 1];
    }
    --student_count;

    for (i = 0; i < mark_count;) {
        if (marks[i].student_id == id) {
            int j;
            for (j = i; j < mark_count - 1; ++j) {
                marks[j] = marks[j + 1];
            }
            --mark_count;
        } else {
            ++i;
        }
    }

    save_all();
    printf("Student and their marks have been deleted.\n");
}

/* ---------- Marks and reports ---------- */

static void enter_or_update_mark(void) {
    int id;
    int student_index;
    char code[MAX_CODE];
    int subject_index;
    int mark_index;
    double value;

    if (student_count == 0) {
        printf("Register students first.\n");
        return;
    }
    if (subject_count == 0) {
        printf("Register subjects first.\n");
        return;
    }

    printf("\n--- ENTER / UPDATE SUBJECT MARK ---\n");
    id = read_int("Student admission number: ", 1, 999999999);
    student_index = find_student(id);

    if (student_index == -1) {
        printf("Student not found.\n");
        return;
    }

    list_subjects();
    read_code("Subject code: ", code, sizeof(code));
    subject_index = find_subject(code);

    if (subject_index == -1) {
        printf("Subject not found. Register the subject first.\n");
        return;
    }

    mark_index = find_mark(id, code);
    if (mark_index != -1) {
        printf("Existing mark for %s: %.2f\n",
               subjects[subject_index].name, marks[mark_index].mark);
    } else if (mark_count >= MAX_STUDENTS * MAX_SUBJECTS) {
        printf("Mark storage is full.\n");
        return;
    }

    value = read_mark("Enter mark out of 100: ");

    if (mark_index == -1) {
        mark_index = mark_count++;
        marks[mark_index].student_id = id;
        strcpy(marks[mark_index].subject_code, code);
    }

    marks[mark_index].mark = value;
    save_marks();

    printf("Mark saved for %s in %s.\n",
           students[student_index].name, subjects[subject_index].name);
}

static void individual_report(void) {
    int id;
    int student_index;
    int i;
    int count;
    double total;
    double average;

    id = read_int("Student admission number: ", 1, 999999999);
    student_index = find_student(id);

    if (student_index == -1) {
        printf("Student not found.\n");
        return;
    }

    total = student_total(id, &count);
    average = count > 0 ? total / count : -1.0;

    printf("\n================ STUDENT ACADEMIC REPORT ================\n");
    printf("Student name : %s\n", students[student_index].name);
    printf("Admission no.: %d\n", students[student_index].id);
    printf("Age          : %d\n", students[student_index].age);
    printf("---------------------------------------------------------\n");
    printf("%-14s %-28s %10s\n", "SUBJECT CODE", "SUBJECT", "MARK / 100");
    printf("---------------------------------------------------------\n");

    for (i = 0; i < subject_count; ++i) {
        int mark_index = find_mark(id, subjects[i].code);

        if (mark_index == -1) {
            printf("%-14s %-28s %10s\n",
                   subjects[i].code, subjects[i].name, "Not entered");
        } else {
            printf("%-14s %-28s %10.2f\n",
                   subjects[i].code, subjects[i].name, marks[mark_index].mark);
        }
    }

    printf("---------------------------------------------------------\n");
    printf("Subjects assessed: %d\n", count);

    if (count == 0) {
        printf("No marks have been entered for this student.\n");
        return;
    }

    printf("Total marks     : %.2f\n", total);
    printf("Average         : %.2f%%\n", average);
    printf("Grade           : %c\n", grade_for(average));
    printf("Status          : %s\n", status_for(average));
    printf("=========================================================\n");
}

static void class_results(void) {
    int i;
    int count;
    double total;
    double average;

    printf("\n================ CLASS RESULTS ================\n");
    if (student_count == 0) {
        printf("No students registered.\n");
        return;
    }

    printf("%-10s %-25s %10s %10s %8s %10s\n",
           "ADM NO.", "STUDENT", "TOTAL", "AVERAGE", "GRADE", "SUBJECTS");
    printf("--------------------------------------------------------------------------\n");

    for (i = 0; i < student_count; ++i) {
        total = student_total(students[i].id, &count);
        average = count > 0 ? total / count : -1.0;

        if (average < 0.0) {
            printf("%-10d %-25.25s %10s %10s %8s %10d\n",
                   students[i].id, students[i].name,
                   "-", "-", "-", count);
        } else {
            printf("%-10d %-25.25s %10.2f %9.2f%% %8c %10d\n",
                   students[i].id, students[i].name,
                   total, average, grade_for(average), count);
        }
    }

    printf("\nTotals and averages use subjects with marks entered only.\n");
}

/* ---------- Ranking and class statistics ---------- */

static void class_ranking(void) {
    int order[MAX_STUDENTS];
    int valid_count = 0;
    int i;
    int j;

    for (i = 0; i < student_count; ++i) {
        int count;
        (void)student_average(students[i].id, &count);
        if (count > 0) {
            order[valid_count++] = i;
        }
    }

    if (valid_count == 0) {
        printf("No student marks are available for ranking.\n");
        return;
    }

    /* Sort student indexes by average, highest first. */
    for (i = 0; i < valid_count - 1; ++i) {
        for (j = i + 1; j < valid_count; ++j) {
            int count_a;
            int count_b;
            double average_a = student_average(students[order[i]].id, &count_a);
            double average_b = student_average(students[order[j]].id, &count_b);

            if (average_b > average_a) {
                int temporary = order[i];
                order[i] = order[j];
                order[j] = temporary;
            }
        }
    }

    printf("\n================ CLASS RANKING ================\n");
    printf("%-10s %-28s %12s %12s %8s\n",
           "POSITION", "STUDENT", "TOTAL", "AVERAGE", "GRADE");
    printf("--------------------------------------------------------------------\n");

    for (i = 0; i < valid_count; ++i) {
        int index = order[i];
        int count;
        double total = student_total(students[index].id, &count);
        double average = total / count;

        printf("%-10d %-28.28s %12.2f %11.2f%% %8c\n",
               i + 1, students[index].name, total, average, grade_for(average));
    }

    printf("\nRanking is based on the average of each student's entered marks.\n");
}

static void class_performance(void) {
    int i;
    int assessed_students = 0;
    int passed = 0;
    int below_pass = 0;
    double sum_of_averages = 0.0;

    printf("\n================ CLASS PERFORMANCE ================\n");
    printf("Registered students: %d\n", student_count);
    printf("Registered subjects: %d\n", subject_count);

    for (i = 0; i < student_count; ++i) {
        int count;
        double average = student_average(students[i].id, &count);

        if (count > 0) {
            sum_of_averages += average;
            ++assessed_students;
            if (average >= 50.0) ++passed;
            else ++below_pass;
        }
    }

    printf("Students with marks: %d\n", assessed_students);

    if (assessed_students == 0) {
        printf("Enter marks to generate class statistics.\n");
        return;
    }

    printf("Class average: %.2f%%\n", sum_of_averages / assessed_students);
    printf("Passed: %d\n", passed);
    printf("Below pass mark: %d\n", below_pass);

    printf("\n---------------- SUBJECT PERFORMANCE ----------------\n");
    for (i = 0; i < subject_count; ++i) {
        int j;
        int count = 0;
        double total = 0.0;
        double highest = -1.0;
        double lowest = 101.0;
        char top_student[MAX_NAME] = "";

        for (j = 0; j < mark_count; ++j) {
            if (strcmp(marks[j].subject_code, subjects[i].code) == 0) {
                int student_index = find_student(marks[j].student_id);
                total += marks[j].mark;
                ++count;

                if (marks[j].mark > highest) {
                    highest = marks[j].mark;
                    if (student_index != -1) {
                        strcpy(top_student, students[student_index].name);
                    }
                }
                if (marks[j].mark < lowest) {
                    lowest = marks[j].mark;
                }
            }
        }

        if (count == 0) {
            printf("%-25s No marks entered.\n", subjects[i].name);
        } else {
            printf("%-25s Average: %6.2f%% | Highest: %6.2f%% (%s) | Lowest: %6.2f%%\n",
                   subjects[i].name, total / count, highest, top_student, lowest);
        }
    }
}

/* ---------- Main menu ---------- */

static void show_menu(void) {
    printf("\n====================================================\n");
    printf("          SCHOOL STUDENT MANAGEMENT SYSTEM\n");
    printf("====================================================\n");
    printf(" 1. Register student\n");
    printf(" 2. View all students\n");
    printf(" 3. Subject management\n");
    printf(" 4. Enter / update subject marks\n");
    printf(" 5. View individual student report\n");
    printf(" 6. View class results (totals and averages)\n");
    printf(" 7. View class ranking / positions\n");
    printf(" 8. Class and subject performance report\n");
    printf(" 9. Delete student\n");
    printf(" 0. Save and exit\n");
    printf("====================================================\n");
}

int main(void) {
    int choice;

    load_students();
    load_subjects();
    load_marks();

    printf("\nWelcome to the School Student Management System.\n");
    printf("%d student(s), %d subject(s), and %d mark record(s) loaded.\n",
           student_count, subject_count, mark_count);

    do {
        show_menu();
        choice = read_int("Select an option: ", 0, 9);

        switch (choice) {
            case 1: add_student(); break;
            case 2: list_students(); break;
            case 3: subject_menu(); break;
            case 4: enter_or_update_mark(); break;
            case 5: individual_report(); break;
            case 6: class_results(); break;
            case 7: class_ranking(); break;
            case 8: class_performance(); break;
            case 9: delete_student(); break;
            case 0:
                save_all();
                printf("All records saved. Goodbye.\n");
                break;
            default:
                printf("Invalid menu option.\n");
        }
    } while (choice != 0);

    return 0;
}
