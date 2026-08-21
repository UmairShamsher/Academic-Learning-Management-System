#pragma once
#include <string>
using namespace std;

// ===========================================================
//  OOP CLASSES 
//  Person, Student, Teacher, Course, MarksRecord,
//  Attendance, Search, LMS 
// ===========================================================

class Person {
protected:
    int    id;
    string name;
    string password;

public:
    Person() {
        id = 0;
        name = "none";
        password = "1234";
    }

    Person(int i, string n, string p) {
        id = i;
        name = n;
        password = p;
    }

    virtual ~Person() {}

    int getID() {
        return id;
    }

    string getName() {
        return name;
    }

    bool checkPass(string p) {
        return password == p;
    }

    virtual void   display() = 0;
    virtual string getRole() = 0;
};

class Student : public Person {
private:
    string regNo;
    string program;
    int    semester;
    static int total;

public:
    Student() : Person() {
        regNo = "N/A";
        program = "N/A";
        semester = 1;
        total++;
    }

    Student(int i, string n, string p, string r, string pr, int s)
        : Person(i, n, p) {
        regNo = r;
        program = pr;
        semester = s;
        total++;
    }

    ~Student() {
        total--;
    }

    string getRegNo() {
        return regNo;
    }

    string getProgram() {
        return program;
    }

    int getSem() {
        return semester;
    }

    friend void showCard(Student& s);

    void display() {
        // kept for any terminal debug use
    }

    string getRole() {
        return "Student";
    }

    static int getTotal() {
        return total;
    }
};

class Teacher : public Person {
private:
    string dept;
    static int total;

public:
    Teacher() : Person() {
        dept = "N/A";
        total++;
    }

    Teacher(int i, string n, string p, string d)
        : Person(i, n, p) {
        dept = d;
        total++;
    }

    ~Teacher() {
        total--;
    }

    string getDept() {
        return dept;
    }

    friend void showBadge(Teacher& t);

    void display() {}

    string getRole() {
        return "Teacher";
    }

    static int getTotal() {
        return total;
    }
};

class Course {
private:
    int    courseID;
    int    teacherID;
    string code;
    string title;

public:
    Course() {
        courseID = 0;
        teacherID = 0;
        code = "N/A";
        title = "N/A";
    }

    Course(int cid, string c, string t, int tid) {
        courseID = cid;
        code = c;
        title = t;
        teacherID = tid;
    }

    int getCourseID() {
        return courseID;
    }

    int getTeacherID() {
        return teacherID;
    }

    string getCode() {
        return code;
    }

    string getTitle() {
        return title;
    }
};

class MarksRecord {
private:
    int    studentID;
    int    courseID;
    string studentName;
    string courseName;
    float  mid;
    float  fin;
    float  asgn;
    float  total;

public:
    MarksRecord() {
        studentID = 0;
        courseID = 0;
        mid = 0;
        fin = 0;
        asgn = 0;
        total = 0;
    }

    MarksRecord(int sid, int cid, string sn, string cn,
        float m, float f, float a) {
        studentID = sid;
        courseID = cid;
        studentName = sn;
        courseName = cn;
        mid = m;
        fin = f;
        asgn = a;
        total = m + f + a;
    }

    int getStudentID() {
        return studentID;
    }

    int getCourseID() {
        return courseID;
    }

    string getStudentName() {
        return studentName;
    }

    string getCourseName() {
        return courseName;
    }

    float getMid() {
        return mid;
    }

    float getFin() {
        return fin;
    }

    float getAsgn() {
        return asgn;
    }

    float getTotal() {
        return total;
    }

    string getGrade() {
        if (total >= 85) return "A";
        if (total >= 70) return "B";
        if (total >= 55) return "C";
        if (total >= 45) return "D";
        return "F";
    }

    friend void printSheet(MarksRecord& m);
};

class Attendance {
private:
    int    studentID;
    int    courseID;
    string studentName;
    string date;
    bool   present;

public:
    Attendance() {
        studentID = 0;
        courseID = 0;
        present = false;
    }

    Attendance(int sid, int cid, string sn, string d, bool p) {
        studentID = sid;
        courseID = cid;
        studentName = sn;
        date = d;
        present = p;
    }

    int getStudentID() {
        return studentID;
    }

    int getCourseID() {
        return courseID;
    }

    string getStudentName() {
        return studentName;
    }

    string getDate() {
        return date;
    }

    bool getPresent() {
        return present;
    }
};

class Search {
public:
    static int byID(Student a[], int n, int id) {
        for (int i = 0; i < n; i++) {
            if (a[i].getID() == id) return i;
        }
        return -1;
    }

    static int byID(Teacher a[], int n, int id) {
        for (int i = 0; i < n; i++) {
            if (a[i].getID() == id) return i;
        }
        return -1;
    }

    static int byID(Course a[], int n, int id) {
        for (int i = 0; i < n; i++) {
            if (a[i].getCourseID() == id) return i;
        }
        return -1;
    }
};

// ===========================================================
//  LMS DATA STORE - your arrays live here, UI calls these
// ===========================================================
class LMS {
public:
    Student     students[50];
    Teacher     teachers[20];
    Course      courses[20];
    MarksRecord marks[200];
    Attendance  attend[300];

    int sc, tc, cc, mc, ac;
    int nextS, nextT, nextC;

    LMS() {
        sc = 0;
        tc = 0;
        cc = 0;
        mc = 0;
        ac = 0;
        nextS = 101;
        nextT = 201;
        nextC = 301;
    }

    // ---------- Admin operations ----------

    bool addStudent(string name, string pass, string reg, string prog, int sem) {
        if (sc >= 50) return false;
        students[sc] = Student(nextS, name, pass, reg, prog, sem);
        sc++;
        nextS++;
        return true;
    }

    bool addTeacher(string name, string pass, string dept) {
        if (tc >= 20) return false;
        teachers[tc] = Teacher(nextT, name, pass, dept);
        tc++;
        nextT++;
        return true;
    }

    bool addCourse(string code, string title, int tid) {
        if (cc >= 20) return false;
        if (Search::byID(teachers, tc, tid) == -1) return false;
        courses[cc] = Course(nextC, code, title, tid);
        cc++;
        nextC++;
        return true;
    }

    // ---------- Teacher operations ----------
    // Returns -1 = course not found, -2 = not your course, -3 = student not found, 0 = ok

    int markAttendance(int teacherIdx, int cid, int sid, string date, bool present) {
        int ci = Search::byID(courses, cc, cid);
        if (ci == -1) return -1;
        if (courses[ci].getTeacherID() != teachers[teacherIdx].getID()) return -2;

        int si = Search::byID(students, sc, sid);
        if (si == -1) return -3;

        attend[ac] = Attendance(
            students[si].getID(),
            courses[ci].getCourseID(),
            students[si].getName(),
            date,
            present
        );
        ac++;
        return 0;
    }

    int addMarks(int teacherIdx, int cid, int sid, float m, float f, float a) {
        int ci = Search::byID(courses, cc, cid);
        if (ci == -1) return -1;
        if (courses[ci].getTeacherID() != teachers[teacherIdx].getID()) return -2;

        int si = Search::byID(students, sc, sid);
        if (si == -1) return -3;

        marks[mc] = MarksRecord(
            students[si].getID(),
            courses[ci].getCourseID(),
            students[si].getName(),
            courses[ci].getTitle(),
            m, f, a
        );
        mc++;
        return 0;
    }

    // ---------- Login ----------

    int loginStudent(int id, string pass) { // returns index or -1
        int i = Search::byID(students, sc, id);
        if (i != -1 && students[i].checkPass(pass)) return i;
        return -1;
    }

    int loginTeacher(int id, string pass) {
        int i = Search::byID(teachers, tc, id);
        if (i != -1 && teachers[i].checkPass(pass)) return i;
        return -1;
    }
};