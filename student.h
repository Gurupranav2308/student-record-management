#ifndef STUDENT_H
#define STUDENT_H

#include <stddef.h>

#define MAX_NAME_LEN       64
#define MAX_DEPT_LEN       32
#define MAX_EMAIL_LEN      64
#define MAX_PHONE_LEN      20
#define DEFAULT_DATA_FILE  "students.dat"
#define DEFAULT_CSV_FILE   "students.csv"
#define FILE_MAGIC         "SRMS"
#define FILE_VERSION       1

typedef struct {
    int   roll_no;
    char  name[MAX_NAME_LEN];
    int   age;
    char  department[MAX_DEPT_LEN];
    int   semester;
    float marks; /* 0.0 to 100.0 */
    char  email[MAX_EMAIL_LEN];
    char  phone[MAX_PHONE_LEN];
} Student;

typedef struct {
    Student *items;
    size_t   count;
    size_t   capacity;
} StudentList;

typedef enum {
    SORT_BY_ROLL = 1,
    SORT_BY_NAME = 2,
    SORT_BY_MARKS = 3
} SortField;

/* Lifecycle */
void list_init(StudentList *list);
void list_free(StudentList *list);

/* Persistence */
int list_load(StudentList *list, const char *filename);
int list_save(const StudentList *list, const char *filename);
int list_export_csv(const StudentList *list, const char *filename);

/* Core operations */
int         list_find_index(const StudentList *list, int roll_no);
int         list_add(StudentList *list, const Student *student);
int         list_delete_at(StudentList *list, size_t index);
void        list_sort(StudentList *list, SortField field, int ascending);
const char *compute_grade(float marks);

/* Display & reporting */
void print_student_table(const StudentList *list);
void print_student_detail(const Student *s);
void print_statistics(const StudentList *list);

/* Input helpers */
int  read_line(const char *prompt, char *buffer, size_t size);
int  read_int_range(const char *prompt, int min_val, int max_val, int *out_val);
int  read_float_range(const char *prompt, float min_val, float max_val, float *out_val);
int  str_contains_ci(const char *haystack, const char *needle);
int  is_valid_email(const char *email);
int  is_valid_phone(const char *phone);

#endif /* STUDENT_H */
