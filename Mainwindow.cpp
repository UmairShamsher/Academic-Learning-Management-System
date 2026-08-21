#include "mainwindow.h"
#include "database.h"          
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QHeaderView>
#include <QGroupBox>
#include <QFormLayout>
#include <QCheckBox>
#include <QFont>
#include <QtSql/QSqlQuery>      

//  STYLES

QString MainWindow::cardStyle() {
    return "QFrame { background:#FFFFFF; border:1px solid #E0E0E0;"
        " border-radius:10px; padding:8px; }";
}
QString MainWindow::primaryBtnStyle() {
    return "QPushButton { background:#534AB7; color:white; border:none;"
        " border-radius:6px; padding:7px 18px; font-weight:600; }"
        "QPushButton:hover { background:#6B62D0; }"
        "QPushButton:pressed { background:#3C3489; }";
}
QString MainWindow::dangerBtnStyle() {
    return "QPushButton { background:#E24B4A; color:white; border:none;"
        " border-radius:6px; padding:7px 18px; font-weight:600; }"
        "QPushButton:hover { background:#F06060; }";
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("IST LMS - Institute of Space Technology");
    setMinimumSize(1050, 680);
    buildUI();
    loadFromDatabase();   
}

void MainWindow::loadFromDatabase() {

    // ── Load Students ─────────────────────────────────────────
    // SELECT id, name, reg_no, program, semester, password FROM students
    QSqlQuery sq = Database::selectAllStudents();
    while (sq.next()) {
        int    id = sq.value(0).toInt();
        string name = sq.value(1).toString().toStdString();
        string reg = sq.value(2).toString().toStdString();
        string prog = sq.value(3).toString().toStdString();
        int    sem = sq.value(4).toInt();
        string pass = sq.value(5).toString().toStdString();
        if (lms.sc < 50)
            lms.students[lms.sc++] = Student(id, name, pass, reg, prog, sem);
    }
    lms.nextS = Database::maxStudentID() + 1;

    // ── Load Teachers ─────────────────────────────────────────
    QSqlQuery tq = Database::selectAllTeachers();
    while (tq.next()) {
        int    id = tq.value(0).toInt();
        string name = tq.value(1).toString().toStdString();
        string dept = tq.value(2).toString().toStdString();
        string pass = tq.value(3).toString().toStdString();
        if (lms.tc < 20)
            lms.teachers[lms.tc++] = Teacher(id, name, pass, dept);
    }
    lms.nextT = Database::maxTeacherID() + 1;

    // ── Load Courses ──────────────────────────────────────────
    QSqlQuery cq = Database::selectAllCourses();
    while (cq.next()) {
        int    id = cq.value(0).toInt();
        string code = cq.value(1).toString().toStdString();
        string titl = cq.value(2).toString().toStdString();
        int    tid = cq.value(3).toInt();
        if (lms.cc < 20)
            lms.courses[lms.cc++] = Course(id, code, titl, tid);
    }
    lms.nextC = Database::maxCourseID() + 1;

    // ── Load Marks (JOIN result: name, title, mid, fin, asgn, total) ──
    QSqlQuery mq = Database::selectAllMarks();
    while (mq.next() && lms.mc < 200) {
        string sname = mq.value(0).toString().toStdString();
        string ctitl = mq.value(1).toString().toStdString();
        float  mid = mq.value(2).toFloat();
        float  fin = mq.value(3).toFloat();
        float  asgn = mq.value(4).toFloat();
        // find student ID by name match (simple approach)
        int sid = 0, cid = 0;
        for (int i = 0; i < lms.sc; i++)
            if (lms.students[i].getName() == sname) { sid = lms.students[i].getID(); break; }
        for (int i = 0; i < lms.cc; i++)
            if (lms.courses[i].getTitle() == ctitl) { cid = lms.courses[i].getCourseID(); break; }
        if (sid && cid)
            lms.marks[lms.mc++] = MarksRecord(sid, cid, sname, ctitl, mid, fin, asgn);
    }

    // ── Load Attendance (JOIN result: name, course_id, date, present) ──
    QSqlQuery aq = Database::selectAllAttendance();
    while (aq.next() && lms.ac < 300) {
        string sname = aq.value(0).toString().toStdString();
        int    cid = aq.value(1).toInt();
        string date = aq.value(2).toString().toStdString();
        bool   pres = aq.value(3).toInt() == 1;
        int    sid = 0;
        for (int i = 0; i < lms.sc; i++)
            if (lms.students[i].getName() == sname) { sid = lms.students[i].getID(); break; }
        if (sid)
            lms.attend[lms.ac++] = Attendance(sid, cid, sname, date, pres);
    }

    refreshStudentTable();
    refreshTeacherTable();
    refreshCourseTable();
    refreshStats();
    qDebug() << "[DB] Loaded: students=" << lms.sc
        << "teachers=" << lms.tc
        << "courses=" << lms.cc;
}


void MainWindow::buildUI() {
    stack = new QStackedWidget(this);
    stack->addWidget(buildLoginPage());
    stack->addWidget(buildAdminPage());
    stack->addWidget(buildTeacherPage());
    stack->addWidget(buildStudentPage());
    stack->setCurrentIndex(P_LOGIN);
    setCentralWidget(stack);

    qApp->setStyleSheet(
        "QMainWindow, QWidget { font-family:'Segoe UI',Arial,sans-serif; font-size:13px; background:#F5F5F7; }"
        "QTableWidget { background:white; border:1px solid #E0E0E0; border-radius:6px; gridline-color:#F0F0F0; }"
        "QTableWidget::item { padding:6px 10px; }"
        "QTableWidget::item:selected { background:#EEEDFE; color:#3C3489; }"
        "QHeaderView::section { background:#F8F8FA; color:#555; font-weight:600; border:none; border-bottom:1px solid #E0E0E0; padding:6px 10px; }"
        "QLineEdit,QSpinBox,QComboBox { background:white; border:1px solid #D0D0D8; border-radius:5px; padding:6px 10px; }"
        "QLineEdit:focus,QSpinBox:focus { border:1px solid #534AB7; }"
        "QListWidget { background:transparent; border:none; }"
        "QListWidget::item { padding:10px 14px; border-radius:6px; color:#333; }"
        "QListWidget::item:selected { background:#EEEDFE; color:#3C3489; font-weight:600; }"
        "QListWidget::item:hover { background:#F3F2FD; }"
        "QGroupBox { font-weight:600; color:#444; border:1px solid #E0E0E0; border-radius:8px; margin-top:10px; padding-top:10px; }"
        "QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 4px; }"
    );
}

// ============================================================
//  LOGIN PAGE
// ============================================================
QWidget* MainWindow::buildLoginPage() {
    QWidget* page = new QWidget;
    page->setStyleSheet("background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #3C3489,stop:1 #534AB7);");
    QVBoxLayout* outer = new QVBoxLayout(page);
    outer->setAlignment(Qt::AlignCenter);

    QFrame* card = new QFrame;
    card->setFixedWidth(400);
    card->setStyleSheet("QFrame{background:white;border-radius:16px;padding:10px;}");
    QVBoxLayout* vl = new QVBoxLayout(card);
    vl->setSpacing(14);

    QLabel* logo = new QLabel("IST LMS");
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("font-size:26px;font-weight:700;color:#3C3489;border:none;padding:10px 0 0 0;");
    QLabel* sub = new QLabel("Institute of Space Technology, Islamabad");
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("font-size:12px;color:#888;border:none;");

    QPushButton* adminBtn = new QPushButton("Admin Panel");
    adminBtn->setStyleSheet(primaryBtnStyle()); adminBtn->setFixedHeight(42);
    QPushButton* teachBtn = new QPushButton("Teacher Login");
    teachBtn->setStyleSheet("QPushButton{background:#EAF3DE;color:#3B6D11;border:none;border-radius:6px;padding:7px 18px;font-weight:600;}QPushButton:hover{background:#C0DD97;}");
    teachBtn->setFixedHeight(42);
    QPushButton* studBtn = new QPushButton("Student Login");
    studBtn->setStyleSheet("QPushButton{background:#E6F1FB;color:#185FA5;border:none;border-radius:6px;padding:7px 18px;font-weight:600;}QPushButton:hover{background:#B5D4F4;}");
    studBtn->setFixedHeight(42);

    QLabel* hint = new QLabel("Admin password: admin123");
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("font-size:11px;color:#AAA;border:none;");

    vl->addWidget(logo); vl->addWidget(sub); vl->addSpacing(10);
    vl->addWidget(adminBtn); vl->addWidget(teachBtn); vl->addWidget(studBtn);
    vl->addSpacing(4); vl->addWidget(hint);
    outer->addWidget(card);

    connect(adminBtn, &QPushButton::clicked, this, &MainWindow::onAdminLogin);
    connect(teachBtn, &QPushButton::clicked, this, &MainWindow::onTeacherLogin);
    connect(studBtn, &QPushButton::clicked, this, &MainWindow::onStudentLogin);
    return page;
}

// ============================================================
//  ADMIN PAGE
// ============================================================
QWidget* MainWindow::buildAdminPage() {
    QWidget* page = new QWidget;
    QHBoxLayout* hl = new QHBoxLayout(page);
    hl->setContentsMargins(0, 0, 0, 0); hl->setSpacing(0);

    QFrame* sidebar = new QFrame;
    sidebar->setFixedWidth(200);
    sidebar->setStyleSheet("QFrame{background:#2E2A6E;border:none;border-radius:0;}");
    QVBoxLayout* sl = new QVBoxLayout(sidebar);
    sl->setContentsMargins(10, 20, 10, 20);

    QLabel* sLogo = new QLabel("IST LMS");
    sLogo->setStyleSheet("color:white;font-size:18px;font-weight:700;padding:10px 4px;");
    QLabel* sRole = new QLabel("Admin Panel");
    sRole->setStyleSheet("color:#AFA9EC;font-size:11px;padding:0 4px 14px 4px;");

    QListWidget* nav = new QListWidget;
    nav->setStyleSheet(
        "QListWidget{background:transparent;border:none;}"
        "QListWidget::item{color:#CCC;padding:10px 12px;border-radius:6px;}"
        "QListWidget::item:selected{background:#534AB7;color:white;}"
        "QListWidget::item:hover{background:#3C3489;color:white;}");
    nav->addItem("  Dashboard");
    nav->addItem("  Students");
    nav->addItem("  Teachers");
    nav->addItem("  Courses");
    nav->setCurrentRow(0);

    QPushButton* clearBtn = new QPushButton("Clear All Data");
    clearBtn->setStyleSheet("QPushButton{background:#333;color:#FF6B6B;border:none;border-radius:6px;padding:8px;font-weight:600;}QPushButton:hover{background:#111;}");
    QPushButton* logoutBtn = new QPushButton("Logout");
    logoutBtn->setStyleSheet(dangerBtnStyle());

    sl->addWidget(sLogo); sl->addWidget(sRole); sl->addWidget(nav);
    sl->addStretch(); sl->addWidget(clearBtn); sl->addSpacing(6); sl->addWidget(logoutBtn);

    // Content stack
    QStackedWidget* content = new QStackedWidget;
    content->setStyleSheet("background:#F5F5F7;");

    // == Dashboard ==
    QWidget* dashPage = new QWidget;
    QVBoxLayout* dv = new QVBoxLayout(dashPage);
    dv->setContentsMargins(24, 24, 24, 24); dv->setSpacing(16);
    QLabel* dashTitle = new QLabel("Dashboard");
    dashTitle->setStyleSheet("font-size:22px;font-weight:700;color:#2E2A6E;");

    QHBoxLayout* statsRow = new QHBoxLayout; statsRow->setSpacing(14);
    auto makeStatCard = [](QString label, QString val, QString color) -> QFrame* {
        QFrame* f = new QFrame;
        f->setStyleSheet(QString("QFrame{background:white;border-left:4px solid %1;border-radius:8px;padding:4px;}").arg(color));
        QVBoxLayout* v = new QVBoxLayout(f);
        QLabel* lbl = new QLabel(label); lbl->setStyleSheet("font-size:11px;color:#888;font-weight:600;border:none;");
        QLabel* num = new QLabel(val);   num->setStyleSheet(QString("font-size:28px;font-weight:700;color:%1;border:none;").arg(color));
        num->setObjectName("val"); v->addWidget(lbl); v->addWidget(num); return f;
        };
    QFrame* sc1 = makeStatCard("Total Students", "0", "#534AB7");
    QFrame* sc2 = makeStatCard("Total Teachers", "0", "#1D9E75");
    QFrame* sc3 = makeStatCard("Total Courses", "0", "#185FA5");
    statStudents = sc1->findChild<QLabel*>("val");
    statTeachers = sc2->findChild<QLabel*>("val");
    statCourses = sc3->findChild<QLabel*>("val");
    statsRow->addWidget(sc1); statsRow->addWidget(sc2); statsRow->addWidget(sc3);

    QLabel* recTitle = new QLabel("Recent Students");
    recTitle->setStyleSheet("font-size:15px;font-weight:600;color:#333;");
    studentTable = new QTableWidget(0, 5);
    studentTable->setHorizontalHeaderLabels({ "ID","Name","Reg No","Program","Semester" });
    studentTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    studentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    studentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    studentTable->setAlternatingRowColors(true);

    QHBoxLayout* btnRow = new QHBoxLayout;
    QPushButton* addSBtn = new QPushButton("+ Add Student"); addSBtn->setStyleSheet(primaryBtnStyle());
    btnRow->addWidget(addSBtn); btnRow->addStretch();
    dv->addWidget(dashTitle); dv->addLayout(statsRow); dv->addWidget(recTitle);
    dv->addLayout(btnRow); dv->addWidget(studentTable);

    // == Students ==
    QWidget* studPage = new QWidget;
    QVBoxLayout* sv = new QVBoxLayout(studPage);
    sv->setContentsMargins(24, 24, 24, 24); sv->setSpacing(12);
    QLabel* sTitle = new QLabel("Students"); sTitle->setStyleSheet("font-size:22px;font-weight:700;color:#2E2A6E;");
    QHBoxLayout* sBtns = new QHBoxLayout;
    QPushButton* addS2 = new QPushButton("+ Add Student"); addS2->setStyleSheet(primaryBtnStyle());
    sBtns->addWidget(addS2); sBtns->addStretch();
    QTableWidget* studTable2 = new QTableWidget(0, 5);
    studTable2->setHorizontalHeaderLabels({ "ID","Name","Reg No","Program","Semester" });
    studTable2->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    studTable2->setEditTriggers(QAbstractItemView::NoEditTriggers);
    studTable2->setAlternatingRowColors(true);
    sv->addWidget(sTitle); sv->addLayout(sBtns); sv->addWidget(studTable2);

    // == Teachers ==
    QWidget* teachPage = new QWidget;
    QVBoxLayout* tv = new QVBoxLayout(teachPage);
    tv->setContentsMargins(24, 24, 24, 24); tv->setSpacing(12);
    QLabel* tTitle = new QLabel("Teachers"); tTitle->setStyleSheet("font-size:22px;font-weight:700;color:#2E2A6E;");
    QHBoxLayout* tBtns = new QHBoxLayout;
    QPushButton* addT = new QPushButton("+ Add Teacher"); addT->setStyleSheet(primaryBtnStyle());
    tBtns->addWidget(addT); tBtns->addStretch();
    teacherTable = new QTableWidget(0, 3);
    teacherTable->setHorizontalHeaderLabels({ "ID","Name","Department" });
    teacherTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    teacherTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    teacherTable->setAlternatingRowColors(true);
    tv->addWidget(tTitle); tv->addLayout(tBtns); tv->addWidget(teacherTable);

    // == Courses ==
    QWidget* coursePage = new QWidget;
    QVBoxLayout* cv = new QVBoxLayout(coursePage);
    cv->setContentsMargins(24, 24, 24, 24); cv->setSpacing(12);
    QLabel* cTitle = new QLabel("Courses"); cTitle->setStyleSheet("font-size:22px;font-weight:700;color:#2E2A6E;");
    QHBoxLayout* cBtns = new QHBoxLayout;
    QPushButton* addC = new QPushButton("+ Add Course"); addC->setStyleSheet(primaryBtnStyle());
    cBtns->addWidget(addC); cBtns->addStretch();
    courseTable = new QTableWidget(0, 4);
    courseTable->setHorizontalHeaderLabels({ "ID","Code","Title","Teacher ID" });
    courseTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    courseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    courseTable->setAlternatingRowColors(true);
    cv->addWidget(cTitle); cv->addLayout(cBtns); cv->addWidget(courseTable);

    content->addWidget(dashPage);   // 0
    content->addWidget(studPage);   // 1
    content->addWidget(teachPage);  // 2
    content->addWidget(coursePage); // 3

    connect(nav, &QListWidget::currentRowChanged, content, &QStackedWidget::setCurrentIndex);
    connect(addSBtn, &QPushButton::clicked, this, &MainWindow::onAddStudent);
    connect(addS2, &QPushButton::clicked, this, &MainWindow::onAddStudent);
    connect(addT, &QPushButton::clicked, this, &MainWindow::onAddTeacher);
    connect(addC, &QPushButton::clicked, this, &MainWindow::onAddCourse);
    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::onClearAll);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogout);

    hl->addWidget(sidebar); hl->addWidget(content);
    return page;
}

// ============================================================
//  TEACHER PAGE
// ============================================================
QWidget* MainWindow::buildTeacherPage() {
    QWidget* page = new QWidget;
    QHBoxLayout* hl = new QHBoxLayout(page);
    hl->setContentsMargins(0, 0, 0, 0); hl->setSpacing(0);

    QFrame* sidebar = new QFrame;
    sidebar->setFixedWidth(200);
    sidebar->setStyleSheet("QFrame{background:#0F6E56;border:none;}");
    QVBoxLayout* sl = new QVBoxLayout(sidebar);
    sl->setContentsMargins(10, 20, 10, 20);
    QLabel* sLogo = new QLabel("IST LMS");
    sLogo->setStyleSheet("color:white;font-size:18px;font-weight:700;padding:10px 4px;");
    welcomeLbl = new QLabel("Teacher");
    welcomeLbl->setStyleSheet("color:#9FE1CB;font-size:11px;padding:0 4px 14px 4px;");
    QListWidget* nav = new QListWidget;
    nav->setStyleSheet(
        "QListWidget{background:transparent;border:none;}"
        "QListWidget::item{color:#CCC;padding:10px 12px;border-radius:6px;}"
        "QListWidget::item:selected{background:#1D9E75;color:white;}"
        "QListWidget::item:hover{background:#085041;color:white;}");
    nav->addItem("  Mark Attendance");
    nav->addItem("  Add Marks");
    nav->addItem("  View Marks");
    nav->addItem("  View Attendance");
    nav->setCurrentRow(0);
    QPushButton* logoutBtn = new QPushButton("Logout");
    logoutBtn->setStyleSheet(dangerBtnStyle());
    sl->addWidget(sLogo); sl->addWidget(welcomeLbl);
    sl->addWidget(nav); sl->addStretch(); sl->addWidget(logoutBtn);

    QStackedWidget* content = new QStackedWidget;
    content->setStyleSheet("background:#F5F5F7;");

    // Mark Attendance
    QWidget* attPage = new QWidget;
    QVBoxLayout* av = new QVBoxLayout(attPage);
    av->setContentsMargins(24, 24, 24, 24); av->setSpacing(16);
    QLabel* attTitle = new QLabel("Mark Attendance");
    attTitle->setStyleSheet("font-size:22px;font-weight:700;color:#0F6E56;");
    QGroupBox* attForm = new QGroupBox("Attendance Entry");
    QFormLayout* afl = new QFormLayout(attForm);
    QSpinBox* attCID = new QSpinBox; attCID->setRange(301, 999); attCID->setValue(301);
    QSpinBox* attSID = new QSpinBox; attSID->setRange(101, 999); attSID->setValue(101);
    QLineEdit* attDate = new QLineEdit; attDate->setPlaceholderText("e.g. 2025-05-01");
    QCheckBox* attPres = new QCheckBox("Present"); attPres->setChecked(true);
    QPushButton* attSave = new QPushButton("Save Attendance"); attSave->setStyleSheet(primaryBtnStyle());
    afl->addRow("Course ID:", attCID); afl->addRow("Student ID:", attSID);
    afl->addRow("Date:", attDate); afl->addRow("", attPres); afl->addRow("", attSave);
    av->addWidget(attTitle); av->addWidget(attForm); av->addStretch();

    // Add Marks
    QWidget* mkPage = new QWidget;
    QVBoxLayout* mv = new QVBoxLayout(mkPage);
    mv->setContentsMargins(24, 24, 24, 24); mv->setSpacing(16);
    QLabel* mkTitle = new QLabel("Add Marks");
    mkTitle->setStyleSheet("font-size:22px;font-weight:700;color:#0F6E56;");
    QGroupBox* mkForm = new QGroupBox("Marks Entry");
    QFormLayout* mfl = new QFormLayout(mkForm);
    QSpinBox* mkCID = new QSpinBox; mkCID->setRange(301, 999); mkCID->setValue(301);
    QSpinBox* mkSID = new QSpinBox; mkSID->setRange(101, 999); mkSID->setValue(101);
    QSpinBox* mkMid = new QSpinBox; mkMid->setRange(0, 30);
    QSpinBox* mkFin = new QSpinBox; mkFin->setRange(0, 50);
    QSpinBox* mkAsn = new QSpinBox; mkAsn->setRange(0, 20);
    QPushButton* mkSave = new QPushButton("Save Marks"); mkSave->setStyleSheet(primaryBtnStyle());
    mfl->addRow("Course ID:", mkCID); mfl->addRow("Student ID:", mkSID);
    mfl->addRow("Mid (0-30):", mkMid); mfl->addRow("Final (0-50):", mkFin);
    mfl->addRow("Assignment (0-20):", mkAsn); mfl->addRow("", mkSave);
    mv->addWidget(mkTitle); mv->addWidget(mkForm); mv->addStretch();

    // View Marks
    QWidget* vmPage = new QWidget;
    QVBoxLayout* vmv = new QVBoxLayout(vmPage);
    vmv->setContentsMargins(24, 24, 24, 24); vmv->setSpacing(12);
    QLabel* vmTitle = new QLabel("All Marks"); vmTitle->setStyleSheet("font-size:22px;font-weight:700;color:#0F6E56;");
    marksTable = new QTableWidget(0, 6);
    marksTable->setHorizontalHeaderLabels({ "Student","Course","Mid","Final","Assignment","Grade" });
    marksTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    marksTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    marksTable->setAlternatingRowColors(true);
    vmv->addWidget(vmTitle); vmv->addWidget(marksTable);

    // View Attendance
    QWidget* vaPage = new QWidget;
    QVBoxLayout* vav = new QVBoxLayout(vaPage);
    vav->setContentsMargins(24, 24, 24, 24); vav->setSpacing(12);
    QLabel* vaTitle = new QLabel("All Attendance"); vaTitle->setStyleSheet("font-size:22px;font-weight:700;color:#0F6E56;");
    attendTable = new QTableWidget(0, 4);
    attendTable->setHorizontalHeaderLabels({ "Student","Course ID","Date","Status" });
    attendTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    attendTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    attendTable->setAlternatingRowColors(true);
    vav->addWidget(vaTitle); vav->addWidget(attendTable);

    content->addWidget(attPage); content->addWidget(mkPage);
    content->addWidget(vmPage);  content->addWidget(vaPage);

    connect(nav, &QListWidget::currentRowChanged, content, &QStackedWidget::setCurrentIndex);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogout);

    // ── Attendance save ── INSERT + DB save
    connect(attSave, &QPushButton::clicked, this, [=]() {
        if (loggedTeacherIdx == -1) return;
        QString date = attDate->text().trimmed();
        if (date.isEmpty()) { QMessageBox::warning(this, "Error", "Enter a date."); return; }
        int res = lms.markAttendance(loggedTeacherIdx, attCID->value(),
            attSID->value(), date.toStdString(),
            attPres->isChecked());
        if (res == 0) {
            // ── DATABASE INSERT (Concept 4) ──
            Database::insertAttendance(attSID->value(), attCID->value(),
                date, attPres->isChecked());
            QMessageBox::information(this, "Done", "Attendance saved to database!");
            refreshAttendTable();
        }
        else if (res == -1) QMessageBox::warning(this, "Error", "Course not found.");
        else if (res == -2) QMessageBox::warning(this, "Error", "Not your course.");
        else if (res == -3) QMessageBox::warning(this, "Error", "Student not found.");
        });

    // ── Marks save ── INSERT + DB save
    connect(mkSave, &QPushButton::clicked, this, [=]() {
        if (loggedTeacherIdx == -1) return;
        int res = lms.addMarks(loggedTeacherIdx, mkCID->value(), mkSID->value(),
            (float)mkMid->value(), (float)mkFin->value(),
            (float)mkAsn->value());
        if (res == 0) {
            // ── DATABASE INSERT with TRANSACTION (Concept 10) ──
            Database::insertMark(mkSID->value(), mkCID->value(),
                (float)mkMid->value(), (float)mkFin->value(),
                (float)mkAsn->value());
            QMessageBox::information(this, "Done", "Marks saved to database!");
            refreshMarksTable();
            content->setCurrentIndex(2);
        }
        else if (res == -1) QMessageBox::warning(this, "Error", "Course not found.");
        else if (res == -2) QMessageBox::warning(this, "Error", "Not your course.");
        else if (res == -3) QMessageBox::warning(this, "Error", "Student not found.");
        });

    connect(nav, &QListWidget::currentRowChanged, this, [=](int row) {
        if (row == 2) refreshMarksTable();
        if (row == 3) refreshAttendTable();
        });

    hl->addWidget(sidebar); hl->addWidget(content);
    return page;
}

// ============================================================
//  STUDENT PAGE
// ============================================================
QWidget* MainWindow::buildStudentPage() {
    QWidget* page = new QWidget;
    QHBoxLayout* hl = new QHBoxLayout(page);
    hl->setContentsMargins(0, 0, 0, 0); hl->setSpacing(0);

    QFrame* sidebar = new QFrame;
    sidebar->setFixedWidth(200);
    sidebar->setStyleSheet("QFrame{background:#185FA5;border:none;}");
    QVBoxLayout* sl = new QVBoxLayout(sidebar);
    sl->setContentsMargins(10, 20, 10, 20);
    QLabel* sLogo = new QLabel("IST LMS");
    sLogo->setStyleSheet("color:white;font-size:18px;font-weight:700;padding:10px 4px;");
    studentWelcome = new QLabel("Student Portal");
    studentWelcome->setStyleSheet("color:#B5D4F4;font-size:11px;padding:0 4px 14px 4px;");
    QListWidget* nav = new QListWidget;
    nav->setStyleSheet(
        "QListWidget{background:transparent;border:none;}"
        "QListWidget::item{color:#CCC;padding:10px 12px;border-radius:6px;}"
        "QListWidget::item:selected{background:#378ADD;color:white;}"
        "QListWidget::item:hover{background:#0C447C;color:white;}");
    nav->addItem("  My Marks");
    nav->addItem("  My Attendance");
    nav->setCurrentRow(0);
    QPushButton* logoutBtn = new QPushButton("Logout");
    logoutBtn->setStyleSheet(dangerBtnStyle());
    sl->addWidget(sLogo); sl->addWidget(studentWelcome);
    sl->addWidget(nav); sl->addStretch(); sl->addWidget(logoutBtn);

    QStackedWidget* content = new QStackedWidget;
    content->setStyleSheet("background:#F5F5F7;");

    QWidget* mmPage = new QWidget;
    QVBoxLayout* mmv = new QVBoxLayout(mmPage);
    mmv->setContentsMargins(24, 24, 24, 24); mmv->setSpacing(12);
    QLabel* mmTitle = new QLabel("My Marks"); mmTitle->setStyleSheet("font-size:22px;font-weight:700;color:#185FA5;");
    myMarksTable = new QTableWidget(0, 6);
    myMarksTable->setHorizontalHeaderLabels({ "Course","Mid /30","Final /50","Asgn /20","Total /100","Grade" });
    myMarksTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    myMarksTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    myMarksTable->setAlternatingRowColors(true);
    mmv->addWidget(mmTitle); mmv->addWidget(myMarksTable);

    QWidget* maPage = new QWidget;
    QVBoxLayout* mav = new QVBoxLayout(maPage);
    mav->setContentsMargins(24, 24, 24, 24); mav->setSpacing(12);
    QLabel* maTitle = new QLabel("My Attendance"); maTitle->setStyleSheet("font-size:22px;font-weight:700;color:#185FA5;");
    QLabel* attSummary = new QLabel("");
    attSummary->setObjectName("attSummary");
    attSummary->setStyleSheet("font-size:13px;color:#333;padding:6px 0;");
    myAttendTable = new QTableWidget(0, 3);
    myAttendTable->setHorizontalHeaderLabels({ "Course ID","Date","Status" });
    myAttendTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    myAttendTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    myAttendTable->setAlternatingRowColors(true);
    mav->addWidget(maTitle); mav->addWidget(attSummary); mav->addWidget(myAttendTable);

    content->addWidget(mmPage); content->addWidget(maPage);
    connect(nav, &QListWidget::currentRowChanged, content, &QStackedWidget::setCurrentIndex);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogout);
    connect(nav, &QListWidget::currentRowChanged, this, [=](int row) {
        if (row == 0) refreshMyMarks();
        if (row == 1) refreshMyAttend();
        });

    hl->addWidget(sidebar); hl->addWidget(content);
    return page;
}

// ============================================================
//  REFRESH FUNCTIONS — fill tables from lms arrays
// ============================================================
void MainWindow::refreshStudentTable() {
    if (!studentTable) return;
    studentTable->setRowCount(0);
    for (int i = 0; i < lms.sc; i++) {
        int r = studentTable->rowCount(); studentTable->insertRow(r);
        studentTable->setItem(r, 0, new QTableWidgetItem(QString::number(lms.students[i].getID())));
        studentTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(lms.students[i].getName())));
        studentTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(lms.students[i].getRegNo())));
        studentTable->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(lms.students[i].getProgram())));
        studentTable->setItem(r, 4, new QTableWidgetItem(QString::number(lms.students[i].getSem())));
    }
    refreshStats();
}
void MainWindow::refreshTeacherTable() {
    if (!teacherTable) return;
    teacherTable->setRowCount(0);
    for (int i = 0; i < lms.tc; i++) {
        int r = teacherTable->rowCount(); teacherTable->insertRow(r);
        teacherTable->setItem(r, 0, new QTableWidgetItem(QString::number(lms.teachers[i].getID())));
        teacherTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(lms.teachers[i].getName())));
        teacherTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(lms.teachers[i].getDept())));
    }
    refreshStats();
}
void MainWindow::refreshCourseTable() {
    if (!courseTable) return;
    courseTable->setRowCount(0);
    for (int i = 0; i < lms.cc; i++) {
        int r = courseTable->rowCount(); courseTable->insertRow(r);
        courseTable->setItem(r, 0, new QTableWidgetItem(QString::number(lms.courses[i].getCourseID())));
        courseTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(lms.courses[i].getCode())));
        courseTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(lms.courses[i].getTitle())));
        courseTable->setItem(r, 3, new QTableWidgetItem(QString::number(lms.courses[i].getTeacherID())));
    }
    refreshStats();
}
void MainWindow::refreshMarksTable() {
    if (!marksTable) return;
    marksTable->setRowCount(0);
    for (int i = 0; i < lms.mc; i++) {
        int r = marksTable->rowCount(); marksTable->insertRow(r);
        marksTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(lms.marks[i].getStudentName())));
        marksTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(lms.marks[i].getCourseName())));
        marksTable->setItem(r, 2, new QTableWidgetItem(QString::number(lms.marks[i].getMid())));
        marksTable->setItem(r, 3, new QTableWidgetItem(QString::number(lms.marks[i].getFin())));
        marksTable->setItem(r, 4, new QTableWidgetItem(QString::number(lms.marks[i].getAsgn())));
        QTableWidgetItem* g = new QTableWidgetItem(QString::fromStdString(lms.marks[i].getGrade()));
        QString gr = g->text();
        if (gr == "A") g->setBackground(QColor("#EAF3DE"));
        else if (gr == "B") g->setBackground(QColor("#E6F1FB"));
        else if (gr == "C") g->setBackground(QColor("#FAEEDA"));
        else g->setBackground(QColor("#FCEBEB"));
        marksTable->setItem(r, 5, g);
    }
}
void MainWindow::refreshAttendTable() {
    if (!attendTable) return;
    attendTable->setRowCount(0);
    for (int i = 0; i < lms.ac; i++) {
        int r = attendTable->rowCount(); attendTable->insertRow(r);
        attendTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(lms.attend[i].getStudentName())));
        attendTable->setItem(r, 1, new QTableWidgetItem(QString::number(lms.attend[i].getCourseID())));
        attendTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(lms.attend[i].getDate())));
        QTableWidgetItem* st = new QTableWidgetItem(lms.attend[i].getPresent() ? "PRESENT" : "ABSENT");
        st->setBackground(lms.attend[i].getPresent() ? QColor("#EAF3DE") : QColor("#FCEBEB"));
        st->setForeground(lms.attend[i].getPresent() ? QColor("#3B6D11") : QColor("#A32D2D"));
        attendTable->setItem(r, 3, st);
    }
}
void MainWindow::refreshMyMarks() {
    if (!myMarksTable || loggedStudentIdx == -1) return;
    myMarksTable->setRowCount(0);
    int myID = lms.students[loggedStudentIdx].getID();
    for (int i = 0; i < lms.mc; i++) {
        if (lms.marks[i].getStudentID() != myID) continue;
        int r = myMarksTable->rowCount(); myMarksTable->insertRow(r);
        myMarksTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(lms.marks[i].getCourseName())));
        myMarksTable->setItem(r, 1, new QTableWidgetItem(QString::number(lms.marks[i].getMid())));
        myMarksTable->setItem(r, 2, new QTableWidgetItem(QString::number(lms.marks[i].getFin())));
        myMarksTable->setItem(r, 3, new QTableWidgetItem(QString::number(lms.marks[i].getAsgn())));
        myMarksTable->setItem(r, 4, new QTableWidgetItem(QString::number(lms.marks[i].getTotal())));
        QTableWidgetItem* g = new QTableWidgetItem(QString::fromStdString(lms.marks[i].getGrade()));
        if (g->text() == "A") g->setBackground(QColor("#EAF3DE"));
        else if (g->text() == "F") g->setBackground(QColor("#FCEBEB"));
        myMarksTable->setItem(r, 5, g);
    }
}
void MainWindow::refreshMyAttend() {
    if (!myAttendTable || loggedStudentIdx == -1) return;
    myAttendTable->setRowCount(0);
    int myID = lms.students[loggedStudentIdx].getID();
    int pre = 0, abs = 0;
    for (int i = 0; i < lms.ac; i++) {
        if (lms.attend[i].getStudentID() != myID) continue;
        int r = myAttendTable->rowCount(); myAttendTable->insertRow(r);
        myAttendTable->setItem(r, 0, new QTableWidgetItem(QString::number(lms.attend[i].getCourseID())));
        myAttendTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(lms.attend[i].getDate())));
        QTableWidgetItem* st = new QTableWidgetItem(lms.attend[i].getPresent() ? "PRESENT" : "ABSENT");
        st->setBackground(lms.attend[i].getPresent() ? QColor("#EAF3DE") : QColor("#FCEBEB"));
        st->setForeground(lms.attend[i].getPresent() ? QColor("#3B6D11") : QColor("#A32D2D"));
        myAttendTable->setItem(r, 2, st);
        lms.attend[i].getPresent() ? pre++ : abs++;
    }
    float pct = (pre + abs) > 0 ? (float)pre / (pre + abs) * 100 : 0;
    QLabel* summary = stack->widget(P_STUDENT)->findChild<QLabel*>("attSummary");
    if (summary) {
        QString txt = QString("Present: %1  |  Absent: %2  |  Percentage: %3%").arg(pre).arg(abs).arg((int)pct);
        if (pct < 75) txt += "  Warning: Below 75%!";
        summary->setText(txt);
        summary->setStyleSheet(pct < 75
            ? "font-size:13px;color:#A32D2D;font-weight:600;padding:6px 0;"
            : "font-size:13px;color:#3B6D11;font-weight:600;padding:6px 0;");
    }
}
void MainWindow::refreshStats() {
    if (statStudents) statStudents->setText(QString::number(lms.sc));
    if (statTeachers) statTeachers->setText(QString::number(lms.tc));
    if (statCourses)  statCourses->setText(QString::number(lms.cc));
}


void MainWindow::onAddStudent() {
    QDialog dlg(this); dlg.setWindowTitle("Add New Student"); dlg.setFixedWidth(380);
    QFormLayout* fl = new QFormLayout(&dlg);
    fl->setContentsMargins(20, 20, 20, 20); fl->setSpacing(12);
    QLineEdit* name = new QLineEdit; name->setPlaceholderText("Full name");
    QLineEdit* reg = new QLineEdit; reg->setPlaceholderText("e.g. IST-2025-001");
    QLineEdit* prog = new QLineEdit; prog->setPlaceholderText("e.g. BSCS");
    QSpinBox* sem = new QSpinBox;  sem->setRange(1, 8);
    QLineEdit* pass = new QLineEdit; pass->setEchoMode(QLineEdit::Password);
    fl->addRow("Name:", name); fl->addRow("Reg No:", reg); fl->addRow("Program:", prog);
    fl->addRow("Semester:", sem); fl->addRow("Password:", pass);
    QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    fl->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, [&]() {
        if (name->text().trimmed().isEmpty() || reg->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dlg, "Error", "Name and Reg No required."); return;
        } dlg.accept();
        });
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        bool ok = lms.addStudent(name->text().trimmed().toStdString(),
            pass->text().toStdString(),
            reg->text().trimmed().toStdString(),
            prog->text().trimmed().toStdString(),
            sem->value());
        if (ok) {
            int newID = lms.nextS - 1;
            // ── DATABASE INSERT (Concept 4, 9) ──────────────
            Database::insertStudent(newID, name->text().trimmed(),
                reg->text().trimmed(),
                prog->text().trimmed(),
                sem->value(), pass->text());
            QMessageBox::information(this, "Added",
                QString("Student added! ID = %1").arg(newID));
            refreshStudentTable();
        }
        else {
            QMessageBox::warning(this, "Error", "Student limit (50) reached.");
        }
    }
}

void MainWindow::onAddTeacher() {
    QDialog dlg(this); dlg.setWindowTitle("Add New Teacher"); dlg.setFixedWidth(360);
    QFormLayout* fl = new QFormLayout(&dlg);
    fl->setContentsMargins(20, 20, 20, 20); fl->setSpacing(12);
    QLineEdit* name = new QLineEdit; name->setPlaceholderText("Full name");
    QLineEdit* dept = new QLineEdit; dept->setPlaceholderText("e.g. Computer Science");
    QLineEdit* pass = new QLineEdit; pass->setEchoMode(QLineEdit::Password);
    fl->addRow("Name:", name); fl->addRow("Department:", dept); fl->addRow("Password:", pass);
    QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    fl->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, [&]() {
        if (name->text().trimmed().isEmpty()) { QMessageBox::warning(&dlg, "Error", "Name required."); return; }
        dlg.accept();
        });
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        bool ok = lms.addTeacher(name->text().trimmed().toStdString(),
            pass->text().toStdString(),
            dept->text().trimmed().toStdString());
        if (ok) {
            int newID = lms.nextT - 1;
            // ── DATABASE INSERT ──────────────────────────────
            Database::insertTeacher(newID, name->text().trimmed(),
                dept->text().trimmed(), pass->text());
            QMessageBox::information(this, "Added",
                QString("Teacher added! ID = %1").arg(newID));
            refreshTeacherTable();
        }
        else {
            QMessageBox::warning(this, "Error", "Teacher limit (20) reached.");
        }
    }
}

void MainWindow::onAddCourse() {
    QDialog dlg(this); dlg.setWindowTitle("Add New Course"); dlg.setFixedWidth(360);
    QFormLayout* fl = new QFormLayout(&dlg);
    fl->setContentsMargins(20, 20, 20, 20); fl->setSpacing(12);
    QLineEdit* code = new QLineEdit; code->setPlaceholderText("e.g. CS-301");
    QLineEdit* title = new QLineEdit; title->setPlaceholderText("e.g. Data Structures");
    QSpinBox* tid = new QSpinBox;  tid->setRange(201, 999); tid->setValue(201);
    fl->addRow("Course Code:", code); fl->addRow("Title:", title); fl->addRow("Teacher ID:", tid);
    QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    fl->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, [&]() {
        if (code->text().trimmed().isEmpty()) { QMessageBox::warning(&dlg, "Error", "Course code required."); return; }
        dlg.accept();
        });
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        bool ok = lms.addCourse(code->text().trimmed().toStdString(),
            title->text().trimmed().toStdString(),
            tid->value());
        if (ok) {
            int newID = lms.nextC - 1;
            // ── DATABASE INSERT ──────────────────────────────
            Database::insertCourse(newID, code->text().trimmed(),
                title->text().trimmed(), tid->value());
            QMessageBox::information(this, "Added", "Course added!");
            refreshCourseTable();
        }
        else {
            QMessageBox::warning(this, "Error", "Course limit reached or Teacher ID not found.");
        }
    }
}


void MainWindow::onClearAll() {
    auto ans = QMessageBox::warning(this, "Clear All Data",
        "This will DELETE all students, teachers, courses,\n"
        "marks and attendance from the database.\n\nAre you sure?",
        QMessageBox::Yes | QMessageBox::No);
    if (ans == QMessageBox::Yes) {
        // ── DATABASE DELETE ALL with TRANSACTION 
        Database::deleteAll();
        lms = LMS();           // reset in-memory arrays too
        refreshStudentTable(); refreshTeacherTable();
        refreshCourseTable();  refreshStats();
        if (marksTable)  marksTable->setRowCount(0);
        if (attendTable) attendTable->setRowCount(0);
        QMessageBox::information(this, "Done", "All data cleared from database.");
    }
}

// ============================================================
//  LOGIN SLOTS
// ============================================================
void MainWindow::onAdminLogin() {
    QDialog dlg(this); dlg.setWindowTitle("Admin Login"); dlg.setFixedWidth(300);
    QFormLayout* fl = new QFormLayout(&dlg); fl->setContentsMargins(20, 20, 20, 20); fl->setSpacing(12);
    QLineEdit* pw = new QLineEdit; pw->setEchoMode(QLineEdit::Password); pw->setPlaceholderText("admin123");
    fl->addRow("Password:", pw);
    QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    fl->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        if (pw->text() == "admin123") {
            loggedRole = "Admin";
            refreshStudentTable(); refreshTeacherTable(); refreshCourseTable(); refreshStats();
            stack->setCurrentIndex(P_ADMIN);
        }
        else {
            QMessageBox::warning(this, "Wrong Password", "Incorrect admin password.");
        }
    }
}

void MainWindow::onTeacherLogin() {
    QDialog dlg(this); dlg.setWindowTitle("Teacher Login"); dlg.setFixedWidth(300);
    QFormLayout* fl = new QFormLayout(&dlg); fl->setContentsMargins(20, 20, 20, 20); fl->setSpacing(12);
    QSpinBox* idBox = new QSpinBox; idBox->setRange(201, 999); idBox->setValue(201);
    QLineEdit* pw = new QLineEdit; pw->setEchoMode(QLineEdit::Password);
    fl->addRow("Teacher ID:", idBox); fl->addRow("Password:", pw);
    QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    fl->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        int idx = lms.loginTeacher(idBox->value(), pw->text().toStdString());
        if (idx != -1) {
            loggedTeacherIdx = idx; loggedRole = "Teacher";
            if (welcomeLbl) welcomeLbl->setText(
                QString("Welcome, %1").arg(QString::fromStdString(lms.teachers[idx].getName())));
            stack->setCurrentIndex(P_TEACHER);
        }
        else {
            QMessageBox::warning(this, "Login Failed", "Wrong ID or password.");
        }
    }
}

void MainWindow::onStudentLogin() {
    QDialog dlg(this); dlg.setWindowTitle("Student Login"); dlg.setFixedWidth(300);
    QFormLayout* fl = new QFormLayout(&dlg); fl->setContentsMargins(20, 20, 20, 20); fl->setSpacing(12);
    QSpinBox* idBox = new QSpinBox; idBox->setRange(101, 999); idBox->setValue(101);
    QLineEdit* pw = new QLineEdit; pw->setEchoMode(QLineEdit::Password);
    fl->addRow("Student ID:", idBox); fl->addRow("Password:", pw);
    QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    fl->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        int idx = lms.loginStudent(idBox->value(), pw->text().toStdString());
        if (idx != -1) {
            loggedStudentIdx = idx; loggedRole = "Student";
            if (studentWelcome) studentWelcome->setText(
                QString("%1 (%2)")
                .arg(QString::fromStdString(lms.students[idx].getName()))
                .arg(QString::fromStdString(lms.students[idx].getRegNo())));
            refreshMyMarks(); refreshMyAttend();
            stack->setCurrentIndex(P_STUDENT);
        }
        else {
            QMessageBox::warning(this, "Login Failed", "Wrong ID or password.");
        }
    }
}

void MainWindow::onLogout() {
    loggedTeacherIdx = -1; loggedStudentIdx = -1; loggedRole = "";
    stack->setCurrentIndex(P_LOGIN);
}

void MainWindow::onNavChanged(int row) { (void)row; }
