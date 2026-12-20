/* Must come before any #include: exposes usleep() under strict -std=c99 on Linux/macOS,
   and silences "unsafe function" errors on MSVC. */
#if !defined(_WIN32)
#define _DEFAULT_SOURCE
#endif
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#define CLEAR "cls"
#else
#define CLEAR "clear"
#include <unistd.h>
#endif

/* ================= CONSTANTS ================= */
#define MAX_USERS 200
#define FILE_NAME "users.dat"
#define MATCH_THRESHOLD 40

/* ================= ANSI COLOR CODES ================= */
#define RESET       "\033[0m"
#define BOLD        "\033[1m"
#define FG_RED      "\033[38;5;196m"
#define FG_PINK     "\033[38;5;205m"
#define FG_GOLD     "\033[38;5;220m"
#define FG_CYAN     "\033[38;5;51m"
#define FG_WHITE    "\033[38;5;255m"
#define FG_GRAY     "\033[38;5;245m"

/* ================= STRUCTURE ================= */
typedef struct {
    int  id;
    char name[50];
    char username[30];
    char password[30];
    int  age;
    char gender[10];
    char dept[30];
    int  year;
    char bio[200];
    unsigned int interests;
    char prefGender[10];
    int  prefMinAge;
    int  prefMaxAge;
    int  isActive;
} User;

const char *INTERESTS[] = {
    "Sports", "Music", "Coding", "Movies", "Reading",
    "Gaming", "Travel", "Art", "Food", "Fitness",
    "Photography", "Dance", "Debate", "Volunteering", "Startups"
};
#define NUM_INTERESTS 15

/* ================= GLOBALS ================= */
User users[MAX_USERS];
int  userCount = 0;
int  loggedInIndex = -1;
int  colorEnabled = 1;
int  dataWasReset = 0;   /* set if users.dat was unreadable */

/* ================= COLOR HELPERS ================= */
const char* col(const char *code) { return colorEnabled ? code : ""; }

void enableAnsiColors(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   /* fixes garbled hearts / block letters on Windows */
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) { colorEnabled = 0; return; }
    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode)) { colorEnabled = 0; return; }
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    if (!SetConsoleMode(hOut, dwMode)) { colorEnabled = 0; return; }
    colorEnabled = 1;
#else
    colorEnabled = 1;
#endif
}

void sleepMs(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

/* ================= UTILITIES ================= */
void clearScreen(void) { system(CLEAR); }

void pauseScreen(void) {
    printf("\n%sPress Enter to continue...%s", col(FG_GRAY), col(RESET));
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void printLine(void) {
    printf("%s==============================================================%s\n", col(FG_CYAN), col(RESET));
}

void trimNewline(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r')) s[--len] = '\0';
}

void readLine(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) {   /* EOF / closed input: exit instead of looping forever */
        buf[0] = '\0';
        printf("\n");
        exit(0);
    }
    if (strchr(buf, '\n') == NULL) {         /* line was longer than the buffer: discard the rest */
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    trimNewline(buf);
}

void normalizeGender(char *g) {   /* "mALE" -> "Male" */
    for (int i = 0; g[i]; i++)
        g[i] = (char)(i == 0 ? toupper((unsigned char)g[i]) : tolower((unsigned char)g[i]));
}

int readInt(const char *prompt, int minVal, int maxVal) {
    char buf[64];
    int val;
    while (1) {
        printf("%s", prompt);
        readLine(buf, sizeof(buf));
        if (sscanf(buf, "%d", &val) == 1 && val >= minVal && val <= maxVal)
            return val;
        printf("%s  Invalid input. Enter %d-%d.%s\n", col(FG_RED), minVal, maxVal, col(RESET));
    }
}

int strcasecmp_port(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

int strcasestr_port(const char *haystack, const char *needle) {
    if (!*needle) return 1;
    for (; *haystack; haystack++) {
        const char *h = haystack, *n = needle;
        while (*h && *n && tolower((unsigned char)*h) == tolower((unsigned char)*n)) { h++; n++; }
        if (!*n) return 1;
    }
    return 0;
}

int isValidGender(const char *g) {
    return (strcasecmp_port(g, "Male") == 0 ||
            strcasecmp_port(g, "Female") == 0 ||
            strcasecmp_port(g, "Other") == 0);
}

/* +++================= LOGO & ANIMATION =================+++ */
void printLogo(void) {
    /* --- Heartbeat animation: 3 beats --- */
    for (int b = 0; b < 3; b++) {
        /* small */
        clearScreen();
        printf("\n\n\n\n\n\n\n\n\n\n\n");
        printf("                    %s  %s  %s\n", col(FG_PINK), "♥ ♥", col(RESET));
        fflush(stdout);
        sleepMs(200);

        /* large pulse */
        clearScreen();
        printf("\n\n\n\n\n\n\n\n\n");
        printf("                 %s %s %s\n", col(FG_RED), "♥  ♥  ♥", col(RESET));
        printf("                 %s  %s  %s\n", col(FG_RED), "♥♥♥♥♥", col(RESET));
        printf("                 %s   %s   %s\n", col(FG_RED), "♥♥♥", col(RESET));
        printf("                 %s    %s    %s\n", col(FG_RED), "♥", col(RESET));
        fflush(stdout);
        sleepMs(220);

        /* small */
        clearScreen();
        printf("\n\n\n\n\n\n\n\n\n");
        printf("                    %s  %s  %s\n", col(FG_PINK), "♥ ♥", col(RESET));
        fflush(stdout);
        sleepMs(150);
    }

    /* --- Final banner: PROPERLY ALIGNED BLOCK LETTERS --- */
    clearScreen();
     printf("%s ████  ███  █   █ ████  █   █  ████ %s\n", col(FG_CYAN), col(RESET));
    printf("%s█     █   █ ██ ██ █   █ █   █ █     %s\n", col(FG_CYAN), col(RESET));
    printf("%s█     █████ █ █ █ ████  █   █  ███  %s\n", col(FG_CYAN), col(RESET));
    printf("%s█     █   █ █   █ █     █   █     █ %s\n", col(FG_CYAN), col(RESET));
    printf("%s ████ █   █ █   █ █      ███  ████  %s\n", col(FG_CYAN), col(RESET));
    printf("\n");
    printf("%s ████ █   █ ████  █████ ████ %s\n", col(FG_RED), col(RESET));
    printf("%s█     █   █ █   █   █   █   █%s\n", col(FG_RED), col(RESET));
    printf("%s█     █   █ ████    █   █   █%s\n", col(FG_RED), col(RESET));
    printf("%s█     █   █ █       █   █   █%s\n", col(FG_RED), col(RESET));
    printf("%s ████  ███  █      █████ ████ %s\n", col(FG_RED), col(RESET));
    printf("\n");
    printf("%s       ═══ Where Campus Hearts Connect ═══%s\n", col(FG_GOLD), col(RESET));
    printf("%s              ─── Est. 2026 ───%s\n", col(FG_GRAY), col(RESET));
    printf("\n");
    printLine();
    printf("\n");
    fflush(stdout);
}

void printSmallBanner(void) {
    printf("\n");
    printf("%s  ♥  C A M P U S   C U P I D  ♥%s\n", col(FG_PINK), col(RESET));
    printf("%s==============================================================%s\n", col(FG_CYAN), col(RESET));
    printf("%s           Where Campus Hearts Connect%s\n", col(FG_GOLD), col(RESET));
    printf("%s==============================================================%s\n\n", col(FG_CYAN), col(RESET));
}

void printHeader(const char *title) {
    clearScreen();
    printSmallBanner();
    printf("%s  [ %s ]%s\n", col(FG_GOLD BOLD), title, col(RESET));
    printf("%s--------------------------------------------------------------%s\n\n", col(FG_CYAN), col(RESET));
}

/* ================= FILE I/O ================= */
void loadUsers(void) {
    FILE *fp = fopen(FILE_NAME, "rb");
    userCount = 0;
    if (!fp) return;
    int bad = 0;
    while (fread(&users[userCount], sizeof(User), 1, fp) == 1) {
        User *u = &users[userCount];
        /* sanity check: a file written by a different version/struct layout gives garbage */
        if ((u->isActive != 0 && u->isActive != 1) || u->age < 16 || u->age > 100 ||
            u->year < 1 || u->year > 5 || u->name[sizeof(u->name) - 1] != '\0' ||
            u->username[sizeof(u->username) - 1] != '\0') { bad = 1; break; }
        userCount++;
        if (userCount >= MAX_USERS) break;
    }
    if (!bad && !feof(fp) && userCount < MAX_USERS) bad = 1;
    fclose(fp);
    if (bad) {                       /* keep the old file as a backup and start clean */
        remove("users.dat.bak");
        rename(FILE_NAME, "users.dat.bak");
        userCount = 0;
        dataWasReset = 1;
    }
}

void saveUsers(void) {
    FILE *fp = fopen(FILE_NAME, "wb");
    if (!fp) { printf("%sError: Cannot save data!%s\n", col(FG_RED), col(RESET)); return; }
    fwrite(users, sizeof(User), userCount, fp);
    fclose(fp);
}

/* ================= INTERESTS ================= */
void displayInterestMenu(void) {
    printf("\n%sChoose your interests%s (numbers separated by spaces, 0 to finish):\n", col(FG_GOLD), col(RESET));
    for (int i = 0; i < NUM_INTERESTS; i++)
        printf("  %s%2d.%s %s\n", col(FG_CYAN), i + 1, col(RESET), INTERESTS[i]);
}

unsigned int selectInterests(void) {
    unsigned int mask = 0;
    displayInterestMenu();
    printf("\n%sYour choices: %s", col(FG_GOLD), col(RESET));
    char line[256];
    readLine(line, sizeof(line));
    char *token = strtok(line, " ,");
    while (token) {
        int idx = atoi(token);
        if (idx == 0) break;
        if (idx >= 1 && idx <= NUM_INTERESTS) mask |= (1u << (idx - 1));
        token = strtok(NULL, " ,");
    }
    if (mask == 0) printf("%s  No valid interests selected.%s\n", col(FG_RED), col(RESET));
    return mask;
}

void printInterests(unsigned int mask) {
    int first = 1;
    for (int i = 0; i < NUM_INTERESTS; i++) {
        if (mask & (1u << i)) {
            if (!first) printf(", ");
            printf("%s%s%s", col(FG_CYAN), INTERESTS[i], col(RESET));
            first = 0;
        }
    }
    if (first) printf("%s(none)%s", col(FG_GRAY), col(RESET));
}

int countCommonInterests(unsigned int a, unsigned int b) {
    unsigned int common = a & b;
    int c = 0;
    while (common) { c += common & 1; common >>= 1; }
    return c;
}

/* ================= COMPATIBILITY ================= */
int ageCompatible(const User *a, const User *b) {
    if (b->age < a->prefMinAge || b->age > a->prefMaxAge) return 0;
    if (a->age < b->prefMinAge || a->age > b->prefMaxAge) return 0;
    return 1;
}

int genderCompatible(const User *a, const User *b) {
    return (strcasecmp_port(a->prefGender, b->gender) == 0 &&
            strcasecmp_port(b->prefGender, a->gender) == 0);
}

int computeScore(const User *a, const User *b) {
    int common = countCommonInterests(a->interests, b->interests);
    int interestScore = (common * 60) / NUM_INTERESTS;
    int ageScore = ageCompatible(a, b) ? 20 : 0;
    int genderScore = genderCompatible(a, b) ? 20 : 0;
    return interestScore + ageScore + genderScore;
}

/* ================= DISPLAY ================= */
void viewProfile(const User *u, int showPassword) {
    printLine();
    printf("  %sID        :%s %d\n", col(FG_GOLD), col(RESET), u->id);
    printf("  %sName      :%s %s\n", col(FG_GOLD), col(RESET), u->name);
    printf("  %sUsername  :%s %s\n", col(FG_GOLD), col(RESET), u->username);
    if (showPassword) printf("  %sPassword  :%s %s\n", col(FG_GOLD), col(RESET), u->password);
    printf("  %sAge       :%s %d\n", col(FG_GOLD), col(RESET), u->age);
    printf("  %sGender    :%s %s\n", col(FG_GOLD), col(RESET), u->gender);
    printf("  %sDept      :%s %s\n", col(FG_GOLD), col(RESET), u->dept);
    printf("  %sYear      :%s %d\n", col(FG_GOLD), col(RESET), u->year);
    printf("  %sBio       :%s %s\n", col(FG_GOLD), col(RESET), u->bio);
    printf("  %sInterests :%s ", col(FG_GOLD), col(RESET));
    printInterests(u->interests);
    printf("\n  %sLooking for:%s %s, Age %d-%d\n",
           col(FG_GOLD), col(RESET), u->prefGender, u->prefMinAge, u->prefMaxAge);
    printLine();
}

/* ================= AUTH ================= */
int findUserByUsername(const char *uname) {
    for (int i = 0; i < userCount; i++)
        if (strcasecmp_port(users[i].username, uname) == 0 && users[i].isActive)
            return i;
    return -1;
}

int nextId(void) {
    int maxId = 0;
    for (int i = 0; i < userCount; i++)
        if (users[i].id > maxId) maxId = users[i].id;
    return maxId + 1;
}

int registerUser(void) {
    printHeader("REGISTER NEW ACCOUNT");
    if (userCount >= MAX_USERS) {
        printf("%s  Sorry, user limit reached.%s\n", col(FG_RED), col(RESET));
        pauseScreen();
        return -1;
    }

    User u;
    memset(&u, 0, sizeof(u));
    u.id = nextId();
    u.isActive = 1;
    char buf[200];

    printf("  %sFull Name:%s ", col(FG_GOLD), col(RESET));
    readLine(u.name, sizeof(u.name));
    if (strlen(u.name) == 0) {
        printf("%s  Name cannot be empty.%s\n", col(FG_RED), col(RESET));
        pauseScreen();
        return -1;
    }

    while (1) {
        printf("  %sUsername (no spaces, min 3):%s ", col(FG_GOLD), col(RESET));
        readLine(u.username, sizeof(u.username));
        if (strlen(u.username) < 3) { printf("%s  Too short.%s\n", col(FG_RED), col(RESET)); continue; }
        if (strchr(u.username, ' ') != NULL) { printf("%s  No spaces allowed.%s\n", col(FG_RED), col(RESET)); continue; }
        if (findUserByUsername(u.username) != -1) { printf("%s  Already taken.%s\n", col(FG_RED), col(RESET)); continue; }
        break;
    }

    while (1) {
        printf("  %sPassword (min 4):%s ", col(FG_GOLD), col(RESET));
        readLine(u.password, sizeof(u.password));
        if (strlen(u.password) >= 4) break;
        printf("%s  Too short.%s\n", col(FG_RED), col(RESET));
    }

    u.age = readInt("  Age: ", 16, 100);

    while (1) {
        printf("  %sGender (Male/Female/Other):%s ", col(FG_GOLD), col(RESET));
        readLine(buf, sizeof(buf));
        if (isValidGender(buf)) { strcpy(u.gender, buf); normalizeGender(u.gender); break; }
        printf("%s  Invalid gender.%s\n", col(FG_RED), col(RESET));
    }

    printf("  %sDepartment:%s ", col(FG_GOLD), col(RESET));
    readLine(u.dept, sizeof(u.dept));

    u.year = readInt("  Year of study (1-5): ", 1, 5);

    printf("  %sShort bio (max 200):%s ", col(FG_GOLD), col(RESET));
    readLine(u.bio, sizeof(u.bio));

    printf("\n%s  --- Select your INTERESTS ---%s\n", col(FG_CYAN BOLD), col(RESET));
    u.interests = selectInterests();

    printf("\n%s  --- Who are you looking for? ---%s\n", col(FG_CYAN BOLD), col(RESET));
    while (1) {
        printf("  %sPreferred gender (Male/Female/Other):%s ", col(FG_GOLD), col(RESET));
        readLine(buf, sizeof(buf));
        if (isValidGender(buf)) { strcpy(u.prefGender, buf); normalizeGender(u.prefGender); break; }
        printf("%s  Invalid gender.%s\n", col(FG_RED), col(RESET));
    }
    u.prefMinAge = readInt("  Preferred min age: ", 16, 100);
    u.prefMaxAge = readInt("  Preferred max age: ", u.prefMinAge, 100);

    users[userCount++] = u;
    saveUsers();
    printf("\n%s  Registration successful! Your ID is %d.%s\n", col(FG_GOLD), u.id, col(RESET));
    pauseScreen();
    return userCount - 1;
}

int loginUser(void) {
    printHeader("LOGIN");
    char uname[30], pass[30];
    printf("  %sUsername:%s ", col(FG_GOLD), col(RESET));
    readLine(uname, sizeof(uname));
    printf("  %sPassword:%s ", col(FG_GOLD), col(RESET));
    readLine(pass, sizeof(pass));

    int idx = findUserByUsername(uname);
    if (idx == -1 || strcmp(users[idx].password, pass) != 0) {
        printf("\n%s  Invalid username or password.%s\n", col(FG_RED), col(RESET));
        pauseScreen();
        return -1;
    }
    printf("\n%s  Welcome back, %s!%s\n", col(FG_GOLD), users[idx].name, col(RESET));
    pauseScreen();
    return idx;
}

/* ================= EDIT PROFILE ================= */
void editProfile(int idx) {
    User *u = &users[idx];
    while (1) {
        printHeader("EDIT PROFILE");
        printf("  %s1.%s Change Name\n", col(FG_CYAN), col(RESET));
        printf("  %s2.%s Change Password\n", col(FG_CYAN), col(RESET));
        printf("  %s3.%s Change Age\n", col(FG_CYAN), col(RESET));
        printf("  %s4.%s Change Department\n", col(FG_CYAN), col(RESET));
        printf("  %s5.%s Change Year\n", col(FG_CYAN), col(RESET));
        printf("  %s6.%s Change Bio\n", col(FG_CYAN), col(RESET));
        printf("  %s7.%s Change Interests\n", col(FG_CYAN), col(RESET));
        printf("  %s8.%s Change Preferences\n", col(FG_CYAN), col(RESET));
        printf("  %s0.%s Back\n\n", col(FG_RED), col(RESET));
        int choice = readInt("  Choice: ", 0, 8);

        switch (choice) {
            case 1: printf("  New name: "); readLine(u->name, sizeof(u->name)); break;
            case 2: {
                char np[30];
                printf("  New password (min 4): ");
                readLine(np, sizeof(np));
                if (strlen(np) >= 4) strcpy(u->password, np);
                else printf("%s  Too short; not changed.%s\n", col(FG_RED), col(RESET));
                break;
            }
            case 3: u->age = readInt("  New age: ", 16, 100); break;
            case 4: printf("  New department: "); readLine(u->dept, sizeof(u->dept)); break;
            case 5: u->year = readInt("  New year (1-5): ", 1, 5); break;
            case 6: printf("  New bio: "); readLine(u->bio, sizeof(u->bio)); break;
            case 7: u->interests = selectInterests(); break;
            case 8: {
                char b2[64];
                while (1) {
                    printf("  Preferred gender: ");
                    readLine(b2, sizeof(b2));
                    if (isValidGender(b2)) { strcpy(u->prefGender, b2); normalizeGender(u->prefGender); break; }
                    printf("%s  Invalid gender (Male/Female/Other).%s\n", col(FG_RED), col(RESET));
                }
                u->prefMinAge = readInt("  Min age: ", 16, 100);
                u->prefMaxAge = readInt("  Max age: ", u->prefMinAge, 100);
                break;
            }
            case 0: saveUsers(); return;
        }
        saveUsers();
        printf("%s  Updated.%s\n", col(FG_GOLD), col(RESET));
        pauseScreen();
    }
}

/* ================= FIND MATCHES ================= */
void findMatches(int idx) {
    printHeader("YOUR MATCHES");
    User *me = &users[idx];
    int found = 0;
    printf("  Based on your interests and preferences:\n\n");
    for (int i = 0; i < userCount; i++) {
        if (i == idx || !users[i].isActive) continue;
        int score = computeScore(me, &users[i]);
        if (score >= MATCH_THRESHOLD) {
            printf("  %s♥%s %s%s%s (%s, %d, %s) -- %sCompatibility: %d%%%s\n",
                   col(FG_PINK), col(RESET),
                   col(BOLD FG_WHITE), users[i].name, col(RESET),
                   users[i].gender, users[i].age, users[i].dept,
                   col(FG_GOLD), score, col(RESET));
            printf("     Common interests: %d\n",
                   countCommonInterests(me->interests, users[i].interests));
            printf("     %sBio:%s %s\n\n", col(FG_GRAY), col(RESET), users[i].bio);
            found++;
        }
    }
    if (!found) {
        printf("%s  No matches above %d%% compatibility.%s\n", col(FG_RED), MATCH_THRESHOLD, col(RESET));
    } else {
        printf("%s  Total matches found: %d%s\n", col(FG_GOLD), found, col(RESET));
    }
    pauseScreen();
}

/* ================= TOP RANKED ================= */
typedef struct { int idx; int score; } RankItem;

int cmpRank(const void *a, const void *b) {
    return ((RankItem*)b)->score - ((RankItem*)a)->score;
}

void showTopMatches(int idx) {
    printHeader("TOP RANKED MATCHES");
    User *me = &users[idx];
    RankItem rank[MAX_USERS];
    int n = 0;
    for (int i = 0; i < userCount; i++) {
        if (i == idx || !users[i].isActive) continue;
        rank[n].idx = i;
        rank[n].score = computeScore(me, &users[i]);
        n++;
    }
    if (n == 0) {
        printf("%s  No other users registered yet.%s\n", col(FG_RED), col(RESET));
        pauseScreen();
        return;
    }
    qsort(rank, n, sizeof(RankItem), cmpRank);
    int limit = n < 5 ? n : 5;
    for (int k = 0; k < limit; k++) {
        User *u = &users[rank[k].idx];
        printf("  %s#%d%s  %s%s%s  (%s, %d, %s)\n",
               col(FG_GOLD BOLD), k + 1, col(RESET),
               col(BOLD FG_WHITE), u->name, col(RESET),
               u->gender, u->age, u->dept);
        printf("      Score: %s%d%%%s  |  Common interests: %d\n",
               col(FG_GOLD), rank[k].score, col(RESET),
               countCommonInterests(me->interests, u->interests));
        printf("      %sBio:%s %s\n\n", col(FG_GRAY), col(RESET), u->bio);
    }
    pauseScreen();
}

/* ================= SEARCH ================= */
void searchUsers(int idx) {
    printHeader("SEARCH USERS");
    char keyword[50];
    printf("  Enter name or department keyword: ");
    readLine(keyword, sizeof(keyword));
    int found = 0;
    for (int i = 0; i < userCount; i++) {
        if (i == idx || !users[i].isActive) continue;
        if (strcasestr_port(users[i].name, keyword) || strcasestr_port(users[i].dept, keyword)) {
            printf("\n  %s[%d]%s %s%s%s (%s, %d, %s)\n",
                   col(FG_CYAN), users[i].id, col(RESET),
                   col(BOLD FG_WHITE), users[i].name, col(RESET),
                   users[i].gender, users[i].age, users[i].dept);
            printf("      Interests: ");
            printInterests(users[i].interests);
            printf("\n");
            found++;
        }
    }
    if (!found) printf("\n%s  No users matched '%s'.%s\n", col(FG_RED), keyword, col(RESET));
    pauseScreen();
}

/* ================= DELETE ACCOUNT ================= */
void deleteAccount(int idx) {
    printHeader("DELETE ACCOUNT");
    printf("  %sAre you sure? (yes/no):%s ", col(FG_RED BOLD), col(RESET));
    char ans[10];
    readLine(ans, sizeof(ans));
    if (strcasecmp_port(ans, "yes") != 0) {
        printf("%s  Cancelled.%s\n", col(FG_GRAY), col(RESET));
        pauseScreen();
        return;
    }
    for (int i = idx; i < userCount - 1; i++) users[i] = users[i + 1];
    userCount--;
    saveUsers();
    printf("%s  Account deleted.%s\n", col(FG_RED), col(RESET));
    pauseScreen();
    loggedInIndex = -1;
}

/* ================= DASHBOARD ================= */
void dashboard(int idx) {
    while (1) {
        printHeader("DASHBOARD");
        printf("  Logged in as: %s%s%s\n\n", col(FG_GOLD BOLD), users[idx].name, col(RESET));
        printf("  %s1.%s View My Profile\n", col(FG_CYAN), col(RESET));
        printf("  %s2.%s Edit My Profile\n", col(FG_CYAN), col(RESET));
        printf("  %s3.%s Find Matches\n", col(FG_CYAN), col(RESET));
        printf("  %s4.%s Top Ranked Matches\n", col(FG_CYAN), col(RESET));
        printf("  %s5.%s Search Users\n", col(FG_CYAN), col(RESET));
        printf("  %s6.%s Browse All Users\n", col(FG_CYAN), col(RESET));
        printf("  %s7.%s Delete My Account\n", col(FG_RED), col(RESET));
        printf("  %s0.%s Logout\n\n", col(FG_RED), col(RESET));
        int choice = readInt("  Choice: ", 0, 7);
        switch (choice) {
            case 1: printHeader("MY PROFILE"); viewProfile(&users[idx], 0); pauseScreen(); break;
            case 2: editProfile(idx); break;
            case 3: findMatches(idx); break;
            case 4: showTopMatches(idx); break;
            case 5: searchUsers(idx); break;
            case 6: {
                printHeader("ALL USERS");
                for (int i = 0; i < userCount; i++) {
                    if (!users[i].isActive) continue;
                    printf("  %s[%d]%s %s%s%s | %s | %d | %s | Year %d\n",
                           col(FG_CYAN), users[i].id, col(RESET),
                           col(BOLD FG_WHITE), users[i].name, col(RESET),
                           users[i].gender, users[i].age, users[i].dept, users[i].year);
                }
                pauseScreen();
                break;
            }
            case 7: deleteAccount(idx); if (loggedInIndex == -1) return; break;
            case 0: printf("%s  Logging out...%s\n", col(FG_GRAY), col(RESET)); pauseScreen(); return;
        }
    }
}

/* ================= MAIN ================= */
int main(void) {
    enableAnsiColors();
    loadUsers();
    printLogo();
    if (dataWasReset)
        printf("  %sWarning: users.dat was unreadable (old format?). Saved as users.dat.bak.%s\n", col(FG_RED), col(RESET));
    printf("  %sPress Enter to enter the application...%s", col(FG_GRAY), col(RESET));
    fflush(stdout);
    getchar();

    while (1) {
        printHeader("MAIN MENU");
        printf("  %s1.%s Register\n", col(FG_CYAN), col(RESET));
        printf("  %s2.%s Login\n", col(FG_CYAN), col(RESET));
        printf("  %s3.%s Exit\n\n", col(FG_RED), col(RESET));
        int choice = readInt("  Choice: ", 1, 3);
        switch (choice) {
            case 1: {
                int idx = registerUser();
                if (idx >= 0) { loggedInIndex = idx; dashboard(idx); loggedInIndex = -1; }
                break;
            }
            case 2: {
                int idx = loginUser();
                if (idx >= 0) { loggedInIndex = idx; dashboard(idx); loggedInIndex = -1; }
                break;
            }
            case 3:
                printf("\n%s  Goodbye! Happy matching!%s\n\n", col(FG_GOLD BOLD), col(RESET));
                return 0;
        }
    }
    return 0;
}