#include "student.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_sort_ascending = 1;

static int ensure_capacity(StudentList *list, size_t needed) {
    if (needed <= list->capacity) {
        return 1;
    }
    size_t new_cap = (list->capacity == 0) ? 16 : list->capacity;
    while (new_cap < needed) {
        if (new_cap > ((size_t)-1) / 2) {
            return 0;
        }
        new_cap *= 2;
    }
    Student *grown = (Student *)realloc(list->items, new_cap * sizeof(Student));
    if (grown == NULL) {
        return 0;
    }
    list->items = grown;
    list->capacity = new_cap;
    return 1;
}

static int compare_strings_ci(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static int compare_roll(const void *pa, const void *pb) {
    const Student *a = (const Student *)pa;
    const Student *b = (const Student *)pb;
    int diff = (a->roll_no > b->roll_no) - (a->roll_no < b->roll_no);
    return g_sort_ascending ? diff : -diff;
}

static int compare_name(const void *pa, const void *pb) {
    const Student *a = (const Student *)pa;
    const Student *b = (const Student *)pb;
    int diff = compare_strings_ci(a->name, b->name);
    if (diff == 0) {
        diff = (a->roll_no > b->roll_no) - (a->roll_no < b->roll_no);
    }
    return g_sort_ascending ? diff : -diff;
}

static int compare_marks(const void *pa, const void *pb) {
    const Student *a = (const Student *)pa;
    const Student *b = (const Student *)pb;
    int diff = (a->marks > b->marks) - (a->marks < b->marks);
    if (diff == 0) {
        diff = (a->roll_no > b->roll_no) - (a->roll_no < b->roll_no);
    }
    return g_sort_ascending ? diff : -diff;
}

static void write_csv_field(FILE *fp, const char *text) {
    int needs_quotes = 0;
    for (const char *p = text; *p != '\0'; p++) {
        if (*p == ',' || *p == '"' || *p == '\n' || *p == '\r') {
            needs_quotes = 1;
            break;
        }
    }
    if (!needs_quotes) {
        fputs(text, fp);
        return;
    }
    fputc('"', fp);
    for (const char *p = text; *p != '\0'; p++) {
        if (*p == '"') {
            fputc('"', fp);
        }
        fputc(*p, fp);
    }
    fputc('"', fp);
}

static void flush_stdin_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard remaining characters */
    }
}

static void trim_whitespace(char *str) {
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[--len] = '\0';
    }
    size_t start = 0;
    while (str[start] != '\0' && isspace((unsigned char)str[start])) {
        start++;
    }
    if (start > 0) {
        memmove(str, str + start, len - start + 1);
    }
}

/* Lifecycle */

void list_init(StudentList *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void list_free(StudentList *list) {
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

static int write_escaped_field(FILE *fp, const char *text) {
    for (const char *p = text; *p != '\0'; p++) {
        switch (*p) {
            case '\\':
                if (fputs("\\\\", fp) == EOF) return 0;
                break;
            case '|':
                if (fputs("\\|", fp) == EOF) return 0;
                break;
            case '\n':
                if (fputs("\\n", fp) == EOF) return 0;
                break;
            case '\r':
                if (fputs("\\r", fp) == EOF) return 0;
                break;
            default:
                if (fputc((unsigned char)*p, fp) == EOF) return 0;
                break;
        }
    }
    return 1;
}

static int parse_int_strict(const char *text, int min_val, int max_val, int *out_val) {
    if (text[0] == '\0') {
        return 0;
    }
    char *end = NULL;
    long val = strtol(text, &end, 10);
    if (end == text || *end != '\0' || val < min_val || val > max_val) {
        return 0;
    }
    *out_val = (int)val;
    return 1;
}

static int parse_float_strict(const char *text, float min_val, float max_val, float *out_val) {
    if (text[0] == '\0') {
        return 0;
    }
    char *end = NULL;
    double val = strtod(text, &end);
    if (end == text || *end != '\0' || val < (double)min_val || val > (double)max_val) {
        return 0;
    }
    *out_val = (float)val;
    return 1;
}

static int split_escaped_fields(const char *line, char fields[8][MAX_NAME_LEN + MAX_EMAIL_LEN]) {
    int field_idx = 0;
    size_t pos = 0;
    size_t max_len = (MAX_NAME_LEN + MAX_EMAIL_LEN) - 1;

    for (const char *p = line; ; p++) {
        if (*p == '\0' || *p == '|') {
            fields[field_idx][pos] = '\0';
            if (*p == '\0') {
                return field_idx == 7;
            }
            if (field_idx >= 7) {
                return 0;
            }
            field_idx++;
            pos = 0;
            continue;
        }

        char ch = *p;
        if (ch == '\\') {
            p++;
            if (*p == '\0') {
                return 0;
            }
            switch (*p) {
                case '\\': ch = '\\'; break;
                case '|':  ch = '|';  break;
                case 'n':  ch = '\n'; break;
                case 'r':  ch = '\r'; break;
                default:   ch = *p;   break;
            }
        }

        if (pos >= max_len) {
            return 0;
        }
        fields[field_idx][pos++] = ch;
    }
}

static void copy_bounded(char *dest, size_t dest_size, const char *src) {
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
}

static int parse_student_line(const char *line, Student *out) {
    char fields[8][MAX_NAME_LEN + MAX_EMAIL_LEN];
    if (!split_escaped_fields(line, fields)) {
        return 0;
    }

    memset(out, 0, sizeof(*out));
    if (!parse_int_strict(fields[0], 1, 999999, &out->roll_no)) {
        return 0;
    }
    if (fields[1][0] == '\0' || strlen(fields[1]) >= MAX_NAME_LEN) {
        return 0;
    }
    if (!parse_int_strict(fields[2], 10, 100, &out->age)) {
        return 0;
    }
    if (fields[3][0] == '\0' || strlen(fields[3]) >= MAX_DEPT_LEN) {
        return 0;
    }
    if (!parse_int_strict(fields[4], 1, 12, &out->semester)) {
        return 0;
    }
    if (!parse_float_strict(fields[5], 0.0f, 100.0f, &out->marks)) {
        return 0;
    }
    if (strlen(fields[6]) >= MAX_EMAIL_LEN || strlen(fields[7]) >= MAX_PHONE_LEN) {
        return 0;
    }

    copy_bounded(out->name, sizeof(out->name), fields[1]);
    copy_bounded(out->department, sizeof(out->department), fields[3]);
    copy_bounded(out->email, sizeof(out->email), fields[6]);
    copy_bounded(out->phone, sizeof(out->phone), fields[7]);
    return 1;
}

/* Persistence */

int list_load(StudentList *list, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        /* File does not exist yet: start with an empty list. */
        return 1;
    }

    StudentList loaded;
    list_init(&loaded);

    char line[1024];
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[--len] = '\0';
        } else if (!feof(fp)) {
            list_free(&loaded);
            fclose(fp);
            return 0;
        }
        if (len > 0 && line[len - 1] == '\r') {
            line[--len] = '\0';
        }

        trim_whitespace(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        Student s;
        if (!parse_student_line(line, &s)) {
            list_free(&loaded);
            fclose(fp);
            return 0;
        }
        if (list_add(&loaded, &s) != 1) {
            list_free(&loaded);
            fclose(fp);
            return 0;
        }
    }

    if (ferror(fp)) {
        list_free(&loaded);
        fclose(fp);
        return 0;
    }
    fclose(fp);

    list_free(list);
    *list = loaded;
    return 1;
}

int list_save(const StudentList *list, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return 0;
    }

    if (fputs("# roll_no|name|age|department|semester|marks|email|phone\n", fp) == EOF) {
        fclose(fp);
        return 0;
    }

    for (size_t i = 0; i < list->count; i++) {
        const Student *s = &list->items[i];
        if (fprintf(fp, "%d|", s->roll_no) < 0 ||
            !write_escaped_field(fp, s->name) ||
            fprintf(fp, "|%d|", s->age) < 0 ||
            !write_escaped_field(fp, s->department) ||
            fprintf(fp, "|%d|%.2f|", s->semester, s->marks) < 0 ||
            !write_escaped_field(fp, s->email) ||
            fputc('|', fp) == EOF ||
            !write_escaped_field(fp, s->phone) ||
            fputc('\n', fp) == EOF) {
            fclose(fp);
            return 0;
        }
    }

    if (ferror(fp) || fclose(fp) != 0) {
        return 0;
    }
    return 1;
}

int list_export_csv(const StudentList *list, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return 0;
    }

    fprintf(fp, "Roll No,Name,Age,Department,Semester,Marks,Grade,Email,Phone\n");
    for (size_t i = 0; i < list->count; i++) {
        const Student *s = &list->items[i];
        fprintf(fp, "%d,", s->roll_no);
        write_csv_field(fp, s->name);
        fprintf(fp, ",%d,", s->age);
        write_csv_field(fp, s->department);
        fprintf(fp, ",%d,%.2f,%s,", s->semester, s->marks, compute_grade(s->marks));
        write_csv_field(fp, s->email);
        fputc(',', fp);
        write_csv_field(fp, s->phone);
        fputc('\n', fp);
    }

    if (fclose(fp) != 0) {
        return 0;
    }
    return 1;
}

/* Core operations */

int list_find_index(const StudentList *list, int roll_no) {
    for (size_t i = 0; i < list->count; i++) {
        if (list->items[i].roll_no == roll_no) {
            return (int)i;
        }
    }
    return -1;
}

int list_add(StudentList *list, const Student *student) {
    if (list_find_index(list, student->roll_no) != -1) {
        return -1; /* Duplicate roll number */
    }
    if (!ensure_capacity(list, list->count + 1)) {
        return 0; /* Out of memory */
    }
    list->items[list->count++] = *student;
    return 1;
}

int list_delete_at(StudentList *list, size_t index) {
    if (index >= list->count) {
        return 0;
    }
    for (size_t i = index; i + 1 < list->count; i++) {
        list->items[i] = list->items[i + 1];
    }
    list->count--;
    return 1;
}

void list_sort(StudentList *list, SortField field, int ascending) {
    if (list->count < 2) {
        return;
    }
    g_sort_ascending = ascending;
    switch (field) {
        case SORT_BY_NAME:
            qsort(list->items, list->count, sizeof(Student), compare_name);
            break;
        case SORT_BY_MARKS:
            qsort(list->items, list->count, sizeof(Student), compare_marks);
            break;
        case SORT_BY_ROLL:
        default:
            qsort(list->items, list->count, sizeof(Student), compare_roll);
            break;
    }
}

const char *compute_grade(float marks) {
    if (marks >= 90.0f) return "A+";
    if (marks >= 80.0f) return "A";
    if (marks >= 70.0f) return "B";
    if (marks >= 60.0f) return "C";
    if (marks >= 50.0f) return "D";
    return "F";
}

/* Display & reporting */

void print_student_table(const StudentList *list) {
    if (list->count == 0) {
        printf("\nNo student records found.\n");
        return;
    }

    printf("\n+---------+----------------------+-----+------------+-----+--------+------+-------+\n");
    printf("| Roll No | Name                 | Age | Department | Sem | Marks  | CGPA | Grade |\n");
    printf("+---------+----------------------+-----+------------+-----+--------+------+-------+\n");
    for (size_t i = 0; i < list->count; i++) {
        const Student *s = &list->items[i];
        printf("| %-7d | %-20.20s | %-3d | %-10.10s | %-3d | %6.2f | %4.2f | %-5s |\n",
               s->roll_no, s->name, s->age, s->department,
               s->semester, s->marks, s->marks / 10.0f, compute_grade(s->marks));
    }
    printf("+---------+----------------------+-----+------------+-----+--------+------+-------+\n");
    printf("Total records: %lu\n", (unsigned long)list->count);
}

void print_student_detail(const Student *s) {
    printf("\n----------------------------------------\n");
    printf("  Roll No    : %d\n", s->roll_no);
    printf("  Name       : %s\n", s->name);
    printf("  Age        : %d\n", s->age);
    printf("  Department : %s\n", s->department);
    printf("  Semester   : %d\n", s->semester);
    printf("  Marks      : %.2f / 100.00\n", s->marks);
    printf("  CGPA       : %.2f / 10.00\n", s->marks / 10.0f);
    printf("  Grade      : %s\n", compute_grade(s->marks));
    printf("  Email      : %s\n", s->email);
    printf("  Phone      : %s\n", s->phone);
    printf("----------------------------------------\n");
}

void print_statistics(const StudentList *list) {
    if (list->count == 0) {
        printf("\nNo student records available for statistics.\n");
        return;
    }

    float sum = 0.0f;
    size_t min_idx = 0;
    size_t max_idx = 0;
    size_t passed = 0;
    size_t grade_counts[6] = {0}; /* A+, A, B, C, D, F */

    for (size_t i = 0; i < list->count; i++) {
        float m = list->items[i].marks;
        sum += m;
        if (m < list->items[min_idx].marks) min_idx = i;
        if (m > list->items[max_idx].marks) max_idx = i;
        if (m >= 50.0f) passed++;

        if (m >= 90.0f)      grade_counts[0]++;
        else if (m >= 80.0f) grade_counts[1]++;
        else if (m >= 70.0f) grade_counts[2]++;
        else if (m >= 60.0f) grade_counts[3]++;
        else if (m >= 50.0f) grade_counts[4]++;
        else                 grade_counts[5]++;
    }

    printf("\n========== Summary Statistics ==========\n");
    printf("  Total Students : %lu\n", (unsigned long)list->count);
    printf("  Average Marks  : %.2f\n", sum / (float)list->count);
    printf("  Highest Marks  : %.2f (%s, Roll %d)\n",
           list->items[max_idx].marks,
           list->items[max_idx].name,
           list->items[max_idx].roll_no);
    printf("  Lowest Marks   : %.2f (%s, Roll %d)\n",
           list->items[min_idx].marks,
           list->items[min_idx].name,
           list->items[min_idx].roll_no);
    printf("  Pass Rate      : %.1f%% (%lu passed, %lu failed)\n",
           (100.0f * (float)passed) / (float)list->count,
           (unsigned long)passed,
           (unsigned long)(list->count - passed));
    printf("\n  Grade Distribution:\n");
    printf("    A+ (90-100) : %lu\n", (unsigned long)grade_counts[0]);
    printf("    A  (80-89)  : %lu\n", (unsigned long)grade_counts[1]);
    printf("    B  (70-79)  : %lu\n", (unsigned long)grade_counts[2]);
    printf("    C  (60-69)  : %lu\n", (unsigned long)grade_counts[3]);
    printf("    D  (50-59)  : %lu\n", (unsigned long)grade_counts[4]);
    printf("    F  (0-49)   : %lu\n", (unsigned long)grade_counts[5]);
    printf("========================================\n");
}

/* Input helpers */

int read_line(const char *prompt, char *buffer, size_t size) {
    if (prompt != NULL) {
        fputs(prompt, stdout);
        fflush(stdout);
    }
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else if (!feof(stdin)) {
        flush_stdin_line();
    }
    trim_whitespace(buffer);
    return 1;
}

int read_int_range(const char *prompt, int min_val, int max_val, int *out_val) {
    char buf[64];
    while (1) {
        if (!read_line(prompt, buf, sizeof(buf))) {
            return 0;
        }
        if (buf[0] == '\0') {
            printf("  Please enter a number between %d and %d.\n", min_val, max_val);
            continue;
        }
        char *end = NULL;
        long val = strtol(buf, &end, 10);
        if (end == buf || *end != '\0' || val < min_val || val > max_val) {
            printf("  Invalid input. Enter an integer between %d and %d.\n", min_val, max_val);
            continue;
        }
        *out_val = (int)val;
        return 1;
    }
}

int read_float_range(const char *prompt, float min_val, float max_val, float *out_val) {
    char buf[64];
    while (1) {
        if (!read_line(prompt, buf, sizeof(buf))) {
            return 0;
        }
        if (buf[0] == '\0') {
            printf("  Please enter a value between %.2f and %.2f.\n", min_val, max_val);
            continue;
        }
        char *end = NULL;
        double val = strtod(buf, &end);
        if (end == buf || *end != '\0' || val < (double)min_val || val > (double)max_val) {
            printf("  Invalid input. Enter a number between %.2f and %.2f.\n", min_val, max_val);
            continue;
        }
        *out_val = (float)val;
        return 1;
    }
}

int str_contains_ci(const char *haystack, const char *needle) {
    size_t nlen = strlen(needle);
    if (nlen == 0) {
        return 1;
    }
    for (const char *h = haystack; *h != '\0'; h++) {
        size_t i = 0;
        while (i < nlen && h[i] != '\0' &&
               tolower((unsigned char)h[i]) == tolower((unsigned char)needle[i])) {
            i++;
        }
        if (i == nlen) {
            return 1;
        }
    }
    return 0;
}

int is_valid_email(const char *email) {
    const char *at = strchr(email, '@');
    if (at == NULL || at == email) {
        return 0;
    }
    if (strchr(at + 1, '@') != NULL) {
        return 0;
    }
    const char *dot = strchr(at + 1, '.');
    if (dot == NULL || dot == at + 1 || dot[1] == '\0') {
        return 0;
    }
    for (const char *p = email; *p != '\0'; p++) {
        if (isspace((unsigned char)*p)) {
            return 0;
        }
    }
    return 1;
}

int is_valid_phone(const char *phone) {
    int digits = 0;
    for (const char *p = phone; *p != '\0'; p++) {
        if (isdigit((unsigned char)*p)) {
            digits++;
        } else if (*p != '+' && *p != '-' && *p != ' ' && *p != '(' && *p != ')') {
            return 0;
        }
    }
    return digits >= 7 && digits <= 15;
}
