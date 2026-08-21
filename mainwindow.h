#pragma once
#include <QMainWindow>
#include <QStackedWidget>
#include <QTableWidget>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QFrame>
#include "lms.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onAddStudent();
    void onAddTeacher();
    void onAddCourse();
    void onAdminLogin();
    void onTeacherLogin();
    void onStudentLogin();
    void onLogout();
    void onClearAll();          // new: clear all data button
    void onNavChanged(int row);

private:
    // ---- Data ----
    LMS     lms;
    int     loggedTeacherIdx = -1;
    int     loggedStudentIdx = -1;
    QString loggedRole = "";

    // ---- Pages ----
    QStackedWidget* stack;
    enum Page { P_LOGIN = 0, P_ADMIN = 1, P_TEACHER = 2, P_STUDENT = 3 };

    // ---- Widgets ----
    QTableWidget* studentTable = nullptr;
    QTableWidget* teacherTable = nullptr;
    QTableWidget* courseTable = nullptr;
    QTableWidget* marksTable = nullptr;
    QTableWidget* attendTable = nullptr;
    QTableWidget* myMarksTable = nullptr;
    QTableWidget* myAttendTable = nullptr;
    QLabel* statStudents = nullptr;
    QLabel* statTeachers = nullptr;
    QLabel* statCourses = nullptr;
    QLabel* welcomeLbl = nullptr;
    QLabel* studentWelcome = nullptr;

    // ---- Builders ----
    void buildUI();
    QWidget* buildLoginPage();
    QWidget* buildAdminPage();
    QWidget* buildTeacherPage();
    QWidget* buildStudentPage();

    // ---- Database ----
    void loadFromDatabase();    // loads saved data on startup

    // ---- Refreshers ----
    void refreshStudentTable();
    void refreshTeacherTable();
    void refreshCourseTable();
    void refreshMarksTable();
    void refreshAttendTable();
    void refreshMyMarks();
    void refreshMyAttend();
    void refreshStats();

    // ---- Styles ----
    QString cardStyle();
    QString primaryBtnStyle();
    QString dangerBtnStyle();
};
