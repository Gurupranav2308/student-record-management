#include "student.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_menu(void) {
    printf("\n========================================\n");
    printf("    Student Record Management System\n");
    printf("========================================\n");
    printf("  1. Add Student\n");
    printf("  2. View All Students\n");
    printf("  3. Search Student\n");
    printf("  4. Update Student (Name / CGPA / All)\n");
    printf("  5. Delete Student\n");
    printf("  6. Sort Students\n");
    printf("  7. View Statistics\n");
    printf("  8. Export to CSV\n");
    printf("  9. Save & Exit\n");
    printf("========================================\n");
}

static int read_nonempty_line(const char *prompt, char *buffer, size_t size) {
    while (1) {
        if (!read_line(prompt, buffer, size)) {
            return 0;
        }
        if (buffer[0] != '\0') {
            return 1;
        }
        printf("  This field cannot be empty.\n");
    }
}

static int read_valid_email(const char *prompt, char *buffer, size_t size, int allow_empty) {
    while (1) {
        if (!read_line(prompt, buffer, size)) {
            return 0;
        }
        if (allow_empty && buffer[0] == '\0') {
            return 1;
        }
        if (is_valid_email(buffer)) {
            return 1;
        }
        printf("  Invalid email format (expected e.g. name@example.com).\n");
    }
}

static int read_valid_phone(const char *prompt, char *buffer, size_t size, int allow_empty) {
    while (1) {
        if (!read_line(prompt, buffer, size)) {
            return 0;
        }
        if (allow_empty && buffer[0] == '\0') {
            return 1;
        }
        if (is_valid_phone(buffer)) {
            return 1;
        }
        printf("  Invalid phone number (7-15 digits; +, -, spaces allowed).\n");
    }
}

static void save_with_notice(const StudentList *list) {
    if (!list_save(list, DEFAULT_DATA_FILE)) {
        printf("  [Warning] Failed to save records to %s.\n", DEFAULT_DATA_FILE);
    }
}

static void handle_add(StudentList *list) {
    Student s;
    memset(&s, 0, sizeof(s));

    printf("\n--- Add New Student ---\n");
    if (!read_int_range("  Roll No (1-999999): ", 1, 999999, &s.roll_no)) return;
    if (list_find_index(list, s.roll_no) != -1) {
        printf("  Error: A student with Roll No %d already exists.\n", s.roll_no);
        return;
    }

    if (!read_nonempty_line("  Full Name         : ", s.name, sizeof(s.name))) return;
    if (!read_int_range("  Age (10-100)      : ", 10, 100, &s.age)) return;
    if (!read_nonempty_line("  Department        : ", s.department, sizeof(s.department))) return;
    if (!read_int_range("  Semester (1-12)   : ", 1, 12, &s.semester)) return;
    if (!read_float_range("  Marks (0-100)     : ", 0.0f, 100.0f, &s.marks)) return;
    if (!read_valid_email("  Email             : ", s.email, sizeof(s.email), 0)) return;
    if (!read_valid_phone("  Phone             : ", s.phone, sizeof(s.phone), 0)) return;

    int res = list_add(list, &s);
    if (res == 1) {
        save_with_notice(list);
        printf("  Student added successfully (Grade: %s).\n", compute_grade(s.marks));
    } else if (res == -1) {
        printf("  Error: Duplicate Roll No %d.\n", s.roll_no);
    } else {
        printf("  Error: Out of memory while adding student.\n");
    }
}

static void handle_search(const StudentList *list) {
    if (list->count == 0) {
        printf("\nNo student records to search.\n");
        return;
    }

    printf("\n--- Search Student ---\n");
    printf("  1. By Roll No\n");
    printf("  2. By Name\n");
    printf("  3. By Department\n");

    int choice = 0;
    if (!read_int_range("  Select option (1-3): ", 1, 3, &choice)) return;

    if (choice == 1) {
        int roll = 0;
        if (!read_int_range("  Enter Roll No: ", 1, 999999, &roll)) return;
        int idx = list_find_index(list, roll);
        if (idx == -1) {
            printf("  No student found with Roll No %d.\n", roll);
        } else {
            print_student_detail(&list->items[idx]);
        }
        return;
    }

    char query[MAX_NAME_LEN];
    if (!read_nonempty_line(choice == 2 ? "  Enter name keyword: " : "  Enter department keyword: ",
                            query, sizeof(query))) {
        return;
    }

    StudentList matches;
    list_init(&matches);
    for (size_t i = 0; i < list->count; i++) {
        const char *field = (choice == 2) ? list->items[i].name : list->items[i].department;
        if (str_contains_ci(field, query)) {
            if (list_add(&matches, &list->items[i]) == 0) {
                printf("  Error: Out of memory.\n");
                list_free(&matches);
                return;
            }
        }
    }

    if (matches.count == 0) {
        printf("  No matching students found for \"%s\".\n", query);
    } else {
        print_student_table(&matches);
    }
    list_free(&matches);
}

static void handle_update(StudentList *list) {
    if (list->count == 0) {
        printf("\nNo student records to update.\n");
        return;
    }

    printf("\n--- Update Student ---\n");
    int roll = 0;
    if (!read_int_range("  Enter Roll No to update: ", 1, 999999, &roll)) return;

    int idx = list_find_index(list, roll);
    if (idx == -1) {
        printf("  No student found with Roll No %d.\n", roll);
        return;
    }

    Student updated = list->items[idx];
    printf("  Current record:");
    print_student_detail(&updated);

    printf("  What would you like to update?\n");
    printf("    1. Name\n");
    printf("    2. CGPA (0.0 - 10.0)\n");
    printf("    3. All Fields\n");
    printf("    4. Cancel\n");

    int choice = 0;
    if (!read_int_range("  Select option (1-4): ", 1, 4, &choice)) return;

    if (choice == 4) {
        printf("  Update cancelled.\n");
        return;
    }

    if (choice == 1) {
        if (!read_nonempty_line("  New Name: ", updated.name, sizeof(updated.name))) return;
        list->items[idx] = updated;
        save_with_notice(list);
        printf("  Student name updated to \"%s\".\n", updated.name);
        return;
    }

    if (choice == 2) {
        float cgpa = 0.0f;
        if (!read_float_range("  New CGPA (0.0-10.0): ", 0.0f, 10.0f, &cgpa)) return;
        updated.marks = cgpa * 10.0f;
        list->items[idx] = updated;
        save_with_notice(list);
        printf("  Student CGPA updated to %.2f (Marks: %.2f, Grade: %s).\n",
               cgpa, updated.marks, compute_grade(updated.marks));
        return;
    }

    printf("  (Press Enter to keep the current value.)\n");

    char buf[MAX_NAME_LEN];

    if (!read_line("  New Name       : ", buf, sizeof(buf))) return;
    if (buf[0] != '\0') {
        strncpy(updated.name, buf, MAX_NAME_LEN - 1);
        updated.name[MAX_NAME_LEN - 1] = '\0';
    }

    while (1) {
        if (!read_line("  New Age (10-100): ", buf, sizeof(buf))) return;
        if (buf[0] == '\0') break;
        char *end = NULL;
        long val = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && val >= 10 && val <= 100) {
            updated.age = (int)val;
            break;
        }
        printf("  Invalid age. Enter an integer between 10 and 100.\n");
    }

    if (!read_line("  New Department : ", buf, sizeof(buf))) return;
    if (buf[0] != '\0') {
        strncpy(updated.department, buf, MAX_DEPT_LEN - 1);
        updated.department[MAX_DEPT_LEN - 1] = '\0';
    }

    while (1) {
        if (!read_line("  New Semester (1-12): ", buf, sizeof(buf))) return;
        if (buf[0] == '\0') break;
        char *end = NULL;
        long val = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && val >= 1 && val <= 12) {
            updated.semester = (int)val;
            break;
        }
        printf("  Invalid semester. Enter an integer between 1 and 12.\n");
    }

    while (1) {
        if (!read_line("  New Marks (0-100): ", buf, sizeof(buf))) return;
        if (buf[0] == '\0') break;
        char *end = NULL;
        double val = strtod(buf, &end);
        if (end != buf && *end == '\0' && val >= 0.0 && val <= 100.0) {
            updated.marks = (float)val;
            break;
        }
        printf("  Invalid marks. Enter a number between 0 and 100.\n");
    }

    if (!read_valid_email("  New Email      : ", buf, sizeof(buf), 1)) return;
    if (buf[0] != '\0') {
        strncpy(updated.email, buf, MAX_EMAIL_LEN - 1);
        updated.email[MAX_EMAIL_LEN - 1] = '\0';
    }

    if (!read_valid_phone("  New Phone      : ", buf, sizeof(buf), 1)) return;
    if (buf[0] != '\0') {
        strncpy(updated.phone, buf, MAX_PHONE_LEN - 1);
        updated.phone[MAX_PHONE_LEN - 1] = '\0';
    }

    list->items[idx] = updated;
    save_with_notice(list);
    printf("  Student record updated successfully.\n");
}

static void handle_delete(StudentList *list) {
    if (list->count == 0) {
        printf("\nNo student records to delete.\n");
        return;
    }

    printf("\n--- Delete Student ---\n");
    int roll = 0;
    if (!read_int_range("  Enter Roll No to delete: ", 1, 999999, &roll)) return;

    int idx = list_find_index(list, roll);
    if (idx == -1) {
        printf("  No student found with Roll No %d.\n", roll);
        return;
    }

    print_student_detail(&list->items[idx]);

    char confirm[16];
    if (!read_line("  Confirm deletion? (y/n): ", confirm, sizeof(confirm))) return;
    if (tolower((unsigned char)confirm[0]) == 'y' && confirm[1] == '\0') {
        list_delete_at(list, (size_t)idx);
        save_with_notice(list);
        printf("  Student Roll No %d deleted.\n", roll);
    } else {
        printf("  Deletion cancelled.\n");
    }
}

static void handle_sort(StudentList *list) {
    if (list->count < 2) {
        printf("\nNeed at least 2 records to sort.\n");
        return;
    }

    printf("\n--- Sort Students ---\n");
    printf("  1. By Roll No\n");
    printf("  2. By Name\n");
    printf("  3. By Marks\n");

    int field = 0;
    if (!read_int_range("  Sort field (1-3): ", 1, 3, &field)) return;

    printf("  1. Ascending\n");
    printf("  2. Descending\n");
    int order = 0;
    if (!read_int_range("  Order (1-2): ", 1, 2, &order)) return;

    list_sort(list, (SortField)field, order == 1);
    save_with_notice(list);
    print_student_table(list);
}

static void handle_export_csv(const StudentList *list) {
    char filename[128];
    if (!read_line("\n  CSV filename (Enter for " DEFAULT_CSV_FILE "): ", filename, sizeof(filename))) {
        return;
    }
    const char *target = (filename[0] != '\0') ? filename : DEFAULT_CSV_FILE;
    if (list_export_csv(list, target)) {
        printf("  Exported %lu record(s) to %s.\n", (unsigned long)list->count, target);
    } else {
        printf("  Error: Could not write CSV file %s.\n", target);
    }
}

int main(void) {
    StudentList list;
    list_init(&list);

    if (!list_load(&list, DEFAULT_DATA_FILE)) {
        printf("[Warning] Could not read %s (corrupt or incompatible format). Starting empty.\n",
               DEFAULT_DATA_FILE);
    } else if (list.count > 0) {
        printf("Loaded %lu student record(s) from %s.\n",
               (unsigned long)list.count, DEFAULT_DATA_FILE);
    }

    int running = 1;
    while (running) {
        print_menu();
        int choice = 0;
        if (!read_int_range("  Choose an option (1-9): ", 1, 9, &choice)) {
            printf("\nInput stream closed. Saving and exiting...\n");
            break;
        }

        switch (choice) {
            case 1: handle_add(&list);           break;
            case 2: print_student_table(&list);  break;
            case 3: handle_search(&list);        break;
            case 4: handle_update(&list);        break;
            case 5: handle_delete(&list);        break;
            case 6: handle_sort(&list);          break;
            case 7: print_statistics(&list);     break;
            case 8: handle_export_csv(&list);    break;
            case 9:
                if (list_save(&list, DEFAULT_DATA_FILE)) {
                    printf("Saved %lu record(s) to %s. Goodbye!\n",
                           (unsigned long)list.count, DEFAULT_DATA_FILE);
                } else {
                    printf("[Warning] Failed to save records to %s.\n", DEFAULT_DATA_FILE);
                }
                running = 0;
                break;
            default:
                break;
        }
    }

    if (running) {
        list_save(&list, DEFAULT_DATA_FILE);
    }
    list_free(&list);
    return 0;
}
