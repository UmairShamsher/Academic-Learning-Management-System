#include "lms.h"

// ===========================================================
// These 4 lines MUST be in a .cpp, never in a .h
// Because every .cpp that includes lms.h would create its
// own copy, causing LNK2005 "already defined" errors.
// ===========================================================

// Static member definitions
int Student::total = 0;
int Teacher::total = 0;

// Friend function definitions
void showCard(Student& s) { (void)s; }
void showBadge(Teacher& t) { (void)t; }
void printSheet(MarksRecord& m) { (void)m; }