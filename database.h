#pragma once
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QVariant>
#include <QString>
#include <QDebug>

// =============================================================
//  DATABASE CLASS  -  IST LMS  -  2nd Semester Project
//  Database Concepts Covered:
//  1. CREATE TABLE       - define table structure + data types
//  2. PRIMARY KEY        - unique row identifier
//  3. FOREIGN KEY        - relationships between tables
//  4. INSERT             - add new records
//  5. SELECT             - read/query records
//  6. DELETE             - remove records
//  7. JOIN               - combine data from multiple tables
//  8. WHERE              - filter records by condition
//  9. Prepared Statements- safe parameterized queries
//  10. Transactions      - atomic operations (all or nothing)
// =============================================================

class Database {
public:

    // =========================================================
    //  INIT — call ONCE in main() before showing the window.
    //  Creates "lms.db" file and all 5 tables if they
    //  don't already exist.
    //
    //  CONCEPT 1 — CREATE TABLE
    //  CONCEPT 2 — PRIMARY KEY
    //  CONCEPT 3 — FOREIGN KEY
    // =========================================================
    static bool init() {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
        db.setDatabaseName("lms.db");  // file sits next to your .exe

        if (!db.open()) {
            qDebug() << "[DB ERROR]" << db.lastError().text();
            return false;
        }

        QSqlQuery q;
        q.exec("PRAGMA foreign_keys = ON"); // enforce FK rules in SQLite

        // ------------------------------------------------------
        // TABLE 1: students
        // Data types: INTEGER, TEXT
        // Constraints: NOT NULL, UNIQUE
        // ------------------------------------------------------
        q.exec(
            "CREATE TABLE IF NOT EXISTS students ("
            "  id        INTEGER PRIMARY KEY, "   // PK: unique auto ID
            "  name      TEXT    NOT NULL,    "
            "  reg_no    TEXT    NOT NULL UNIQUE," // no two students same reg
            "  program   TEXT    NOT NULL,    "
            "  semester  INTEGER NOT NULL,    "
            "  password  TEXT    NOT NULL     "
            ")"
        );

        // ------------------------------------------------------
        // TABLE 2: teachers
        // ------------------------------------------------------
        q.exec(
            "CREATE TABLE IF NOT EXISTS teachers ("
            "  id        INTEGER PRIMARY KEY, "
            "  name      TEXT    NOT NULL,    "
            "  dept      TEXT    NOT NULL,    "
            "  password  TEXT    NOT NULL     "
            ")"
        );

        // ------------------------------------------------------
        // TABLE 3: courses
        // FOREIGN KEY teacher_id → teachers(id)
        // A course must belong to a valid teacher
        // ------------------------------------------------------
        q.exec(
            "CREATE TABLE IF NOT EXISTS courses ("
            "  id          INTEGER PRIMARY KEY,                "
            "  code        TEXT    NOT NULL UNIQUE,            "
            "  title       TEXT    NOT NULL,                   "
            "  teacher_id  INTEGER NOT NULL,                   "
            "  FOREIGN KEY (teacher_id) REFERENCES teachers(id)"
            ")"
        );

        // ------------------------------------------------------
        // TABLE 4: marks
        // AUTOINCREMENT: DB assigns the ID automatically
        // Two FOREIGN KEYs: links to both students and courses
        // DEFAULT: if value not given, use 0
        // ------------------------------------------------------
        q.exec(
            "CREATE TABLE IF NOT EXISTS marks ("
            "  id          INTEGER PRIMARY KEY AUTOINCREMENT,  "
            "  student_id  INTEGER NOT NULL,                   "
            "  course_id   INTEGER NOT NULL,                   "
            "  mid         REAL    NOT NULL DEFAULT 0,         "
            "  final       REAL    NOT NULL DEFAULT 0,         "
            "  assignment  REAL    NOT NULL DEFAULT 0,         "
            "  FOREIGN KEY (student_id) REFERENCES students(id),"
            "  FOREIGN KEY (course_id)  REFERENCES courses(id) "
            ")"
        );

        // ------------------------------------------------------
        // TABLE 5: attendance
        // present: 1 = present, 0 = absent  (SQLite has no BOOL)
        // ------------------------------------------------------
        q.exec(
            "CREATE TABLE IF NOT EXISTS attendance ("
            "  id          INTEGER PRIMARY KEY AUTOINCREMENT,  "
            "  student_id  INTEGER NOT NULL,                   "
            "  course_id   INTEGER NOT NULL,                   "
            "  date        TEXT    NOT NULL,                   "
            "  present     INTEGER NOT NULL DEFAULT 0,         "
            "  FOREIGN KEY (student_id) REFERENCES students(id),"
            "  FOREIGN KEY (course_id)  REFERENCES courses(id) "
            ")"
        );

        qDebug() << "[DB] Ready. File: lms.db";
        return true;
    }


    // =========================================================
    //  CONCEPT 4 — INSERT  (add new records)
    //  CONCEPT 9 — PREPARED STATEMENTS
    //    :placeholder syntax is safe — prevents SQL injection
    //    bindValue() fills in the real value before running
    // =========================================================

    static bool insertStudent(int id, QString name, QString regNo,
                              QString program, int semester, QString password) {
        QSqlQuery q;
        q.prepare(                           // prepare with placeholders
            "INSERT OR REPLACE INTO students "
            "(id, name, reg_no, program, semester, password) "
            "VALUES (:id, :name, :reg, :prog, :sem, :pass)"
        );
        q.bindValue(":id",   id);            // bind actual values
        q.bindValue(":name", name);
        q.bindValue(":reg",  regNo);
        q.bindValue(":prog", program);
        q.bindValue(":sem",  semester);
        q.bindValue(":pass", password);
        if (!q.exec()) {
            qDebug() << "[DB] insertStudent:" << q.lastError().text();
            return false;
        }
        return true;
    }

    static bool insertTeacher(int id, QString name, QString dept, QString password) {
        QSqlQuery q;
        q.prepare(
            "INSERT OR REPLACE INTO teachers (id, name, dept, password) "
            "VALUES (:id, :name, :dept, :pass)"
        );
        q.bindValue(":id",   id);
        q.bindValue(":name", name);
        q.bindValue(":dept", dept);
        q.bindValue(":pass", password);
        if (!q.exec()) {
            qDebug() << "[DB] insertTeacher:" << q.lastError().text();
            return false;
        }
        return true;
    }

    static bool insertCourse(int id, QString code, QString title, int teacherID) {
        QSqlQuery q;
        q.prepare(
            "INSERT OR REPLACE INTO courses (id, code, title, teacher_id) "
            "VALUES (:id, :code, :title, :tid)"
        );
        q.bindValue(":id",    id);
        q.bindValue(":code",  code);
        q.bindValue(":title", title);
        q.bindValue(":tid",   teacherID);
        if (!q.exec()) {
            qDebug() << "[DB] insertCourse:" << q.lastError().text();
            return false;
        }
        return true;
    }

    // =========================================================
    //  CONCEPT 10 — TRANSACTION
    //  insertMark wraps the INSERT in BEGIN / COMMIT.
    //  If anything goes wrong, ROLLBACK undoes everything.
    //  No partial / corrupted data ever gets saved.
    // =========================================================
    static bool insertMark(int studentID, int courseID,
                           float mid, float fin, float asgn) {
        QSqlDatabase db = QSqlDatabase::database();
        db.transaction();                    // BEGIN TRANSACTION

        QSqlQuery q;
        q.prepare(
            "INSERT INTO marks (student_id, course_id, mid, final, assignment) "
            "VALUES (:sid, :cid, :mid, :fin, :asgn)"
        );
        q.bindValue(":sid",  studentID);
        q.bindValue(":cid",  courseID);
        q.bindValue(":mid",  mid);
        q.bindValue(":fin",  fin);
        q.bindValue(":asgn", asgn);

        if (!q.exec()) {
            qDebug() << "[DB] insertMark failed:" << q.lastError().text();
            db.rollback();                   // ROLLBACK — cancel everything
            return false;
        }
        db.commit();                         // COMMIT — save permanently
        return true;
    }

    static bool insertAttendance(int studentID, int courseID,
                                 QString date, bool present) {
        QSqlQuery q;
        q.prepare(
            "INSERT INTO attendance (student_id, course_id, date, present) "
            "VALUES (:sid, :cid, :date, :pres)"
        );
        q.bindValue(":sid",  studentID);
        q.bindValue(":cid",  courseID);
        q.bindValue(":date", date);
        q.bindValue(":pres", present ? 1 : 0);
        if (!q.exec()) {
            qDebug() << "[DB] insertAttendance:" << q.lastError().text();
            return false;
        }
        return true;
    }


    // =========================================================
    //  CONCEPT 5 — SELECT   (read all records)
    //  CONCEPT 8 — WHERE    (filter specific records)
    //  CONCEPT 7 — JOIN     (merge data from multiple tables)
    // =========================================================

    // Simple SELECT — all students
    static QSqlQuery selectAllStudents() {
        QSqlQuery q;
        q.exec(
            "SELECT id, name, reg_no, program, semester, password "
            "FROM students "
            "ORDER BY id ASC"
        );
        return q;
    }

    // Simple SELECT — all teachers
    static QSqlQuery selectAllTeachers() {
        QSqlQuery q;
        q.exec(
            "SELECT id, name, dept, password "
            "FROM teachers "
            "ORDER BY id ASC"
        );
        return q;
    }

    // Simple SELECT — all courses
    static QSqlQuery selectAllCourses() {
        QSqlQuery q;
        q.exec(
            "SELECT id, code, title, teacher_id "
            "FROM courses "
            "ORDER BY id ASC"
        );
        return q;
    }

    // JOIN — marks with student name and course title
    // Columns returned: student_name, course_title, mid, final, assignment, total
    static QSqlQuery selectAllMarks() {
        QSqlQuery q;
        q.exec(
            "SELECT s.name                               AS student_name, "
            "       c.title                              AS course_title,  "
            "       m.mid,                                                  "
            "       m.final,                                                "
            "       m.assignment,                                           "
            "       (m.mid + m.final + m.assignment)     AS total          "
            "FROM   marks    m                                              "
            "JOIN   students s  ON  m.student_id = s.id  "   // JOIN 1
            "JOIN   courses  c  ON  m.course_id  = c.id  "   // JOIN 2
            "ORDER  BY s.name ASC"
        );
        return q;
    }

    // JOIN + WHERE — marks for ONE student only
    static QSqlQuery selectMarksForStudent(int studentID) {
        QSqlQuery q;
        q.prepare(
            "SELECT c.title                           AS course_title, "
            "       m.mid,                                               "
            "       m.final,                                             "
            "       m.assignment,                                        "
            "       (m.mid + m.final + m.assignment)  AS total         "
            "FROM   marks   m                                            "
            "JOIN   courses c  ON  m.course_id = c.id                  "
            "WHERE  m.student_id = :sid "               // WHERE filter
            "ORDER  BY c.title ASC"
        );
        q.bindValue(":sid", studentID);
        q.exec();
        return q;
    }

    // JOIN — attendance with student name
    static QSqlQuery selectAllAttendance() {
        QSqlQuery q;
        q.exec(
            "SELECT s.name, a.course_id, a.date, a.present "
            "FROM   attendance a "
            "JOIN   students   s  ON  a.student_id = s.id "
            "ORDER  BY a.date DESC"
        );
        return q;
    }

    // WHERE — attendance for ONE student
    static QSqlQuery selectAttendanceForStudent(int studentID) {
        QSqlQuery q;
        q.prepare(
            "SELECT course_id, date, present "
            "FROM   attendance "
            "WHERE  student_id = :sid "
            "ORDER  BY date DESC"
        );
        q.bindValue(":sid", studentID);
        q.exec();
        return q;
    }


    // =========================================================
    //  CONCEPT 6 — DELETE  (remove records)
    //  CONCEPT 10 — TRANSACTION used in deleteAll()
    // =========================================================

    static bool deleteStudent(int id) {
        QSqlQuery q;
        q.prepare("DELETE FROM students WHERE id = :id");
        q.bindValue(":id", id);
        return q.exec();
    }

    static bool deleteTeacher(int id) {
        QSqlQuery q;
        q.prepare("DELETE FROM teachers WHERE id = :id");
        q.bindValue(":id", id);
        return q.exec();
    }

    static bool deleteCourse(int id) {
        QSqlQuery q;
        q.prepare("DELETE FROM courses WHERE id = :id");
        q.bindValue(":id", id);
        return q.exec();
    }

    // Delete EVERYTHING — wrapped in one transaction
    static bool deleteAll() {
        QSqlDatabase db = QSqlDatabase::database();
        db.transaction();                   // BEGIN TRANSACTION

        QSqlQuery q;
        // Must delete child tables (marks, attendance) BEFORE parent tables
        // because of FOREIGN KEY constraints
        bool ok =
            q.exec("DELETE FROM attendance") &&
            q.exec("DELETE FROM marks")      &&
            q.exec("DELETE FROM courses")    &&
            q.exec("DELETE FROM teachers")   &&
            q.exec("DELETE FROM students");

        if (!ok) {
            qDebug() << "[DB] deleteAll failed:" << q.lastError().text();
            db.rollback();                  // ROLLBACK on any failure
            return false;
        }
        db.commit();                        // COMMIT all deletes together
        qDebug() << "[DB] All records deleted.";
        return true;
    }


    // =========================================================
    //  HELPERS — read highest existing IDs so LMS knows
    //  where to resume auto-incrementing after app restarts
    // =========================================================
    static int maxStudentID() {
        QSqlQuery q("SELECT MAX(id) FROM students");
        if (q.next() && !q.value(0).isNull()) return q.value(0).toInt();
        return 100;   // next student will be 101
    }
    static int maxTeacherID() {
        QSqlQuery q("SELECT MAX(id) FROM teachers");
        if (q.next() && !q.value(0).isNull()) return q.value(0).toInt();
        return 200;   // next teacher will be 201
    }
    static int maxCourseID() {
        QSqlQuery q("SELECT MAX(id) FROM courses");
        if (q.next() && !q.value(0).isNull()) return q.value(0).toInt();
        return 300;   // next course will be 301
    }
};
