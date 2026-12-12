/*
 * ============================================================
 *  FLASH CARD REVISION TOOL            (Project C-007)
 *  PPS HACKATHON - A.Y. 2026-27        Batch B-27, Education
 * ============================================================
 *  Features
 *   1. Question & answer cards are stored in a text file.
 *   2. Student revises cards one by one and marks each as
 *      KNOWN or NOT KNOWN.
 *   3. A summary is shown at the end of every session.
 *   4. LEVEL UP: Leitner box system (spaced repetition).
 *        - Known     -> card moves up one box
 *        - Not known -> card goes back to Box 1
 *        - Box 1 cards appear every session, Box 2 every 2nd,
 *          Box 3 every 4th, Box 4 every 8th, Box 5 every 16th.
 *      So cards you don't know appear more often.
 *
 *  Compile :  gcc flashcard_tool.c -o flashcard_tool
 *  Run     :  ./flashcard_tool      (Windows: flashcard_tool.exe)
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_CARDS 500
#define MAX_LEN   256
#define MAX_BOX   5
#define FILE_NAME "flashcards.txt"

typedef struct {
    char question[MAX_LEN];
    char answer[MAX_LEN];
    int  box;               /* 1 .. MAX_BOX */
} Card;

Card cards[MAX_CARDS];
int  cardCount = 0;
int  sessionNo = 1;         /* used to decide which boxes are due */

/* ---------------------- helper functions ---------------------- */

void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
}

/* Reads a line of text safely (replaces '|' since it is our file separator) */
void read_line(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    trim_newline(buf);
    for (int i = 0; buf[i]; i++)
        if (buf[i] == '|') buf[i] = '/';
}

int read_int(const char *prompt) {
    char line[64];
    printf("%s", prompt);
    if (fgets(line, sizeof line, stdin) == NULL) return -1;
    return atoi(line);
}

void line_sep(char c, int n) {
    for (int i = 0; i < n; i++) putchar(c);
    putchar('\n');
}

void pause_enter(void) {
    char tmp[16];
    printf("\nPress Enter to continue...");
    fgets(tmp, sizeof tmp, stdin);
}

/* ---------------------- file handling ---------------------- */
/* File format:
 *   line 1 :  SESSION|<number>
 *   others :  box|question|answer
 */

void save_cards(void) {
    FILE *fp = fopen(FILE_NAME, "w");
    if (!fp) {
        printf("  [!] Could not write to %s\n", FILE_NAME);
        return;
    }
    fprintf(fp, "SESSION|%d\n", sessionNo);
    for (int i = 0; i < cardCount; i++)
        fprintf(fp, "%d|%s|%s\n", cards[i].box, cards[i].question, cards[i].answer);
    fclose(fp);
}

void create_sample_cards(void) {
    const char *q[] = {
        "Which header file is needed for printf()?",
        "What is the size of an int in most modern systems (in bytes)?",
        "Which operator is used to get the address of a variable?",
        "What does the 'break' statement do inside a loop?",
        "Which function is used to allocate memory dynamically?",
        "What is the index of the first element in a C array?",
        "Which keyword is used to define a user-defined data type with members?",
        "Which function reads a full line safely from a file or stdin?"
    };
    const char *a[] = {
        "stdio.h",
        "4 bytes",
        "& (address-of operator)",
        "It exits the loop immediately",
        "malloc() (or calloc())",
        "0",
        "struct",
        "fgets()"
    };
    int n = sizeof q / sizeof q[0];
    for (int i = 0; i < n; i++) {
        strcpy(cards[i].question, q[i]);
        strcpy(cards[i].answer, a[i]);
        cards[i].box = 1;
    }
    cardCount = n;
    sessionNo = 1;
    save_cards();
    printf("  [i] No card file found. Created %s with %d sample cards.\n", FILE_NAME, n);
}

void load_cards(void) {
    FILE *fp = fopen(FILE_NAME, "r");
    if (!fp) {
        create_sample_cards();
        return;
    }
    char line[MAX_LEN * 2 + 32];
    cardCount = 0;
    while (fgets(line, sizeof line, fp)) {
        trim_newline(line);
        if (line[0] == '\0') continue;

        if (strncmp(line, "SESSION|", 8) == 0) {
            sessionNo = atoi(line + 8);
            if (sessionNo < 1) sessionNo = 1;
            continue;
        }
        if (cardCount >= MAX_CARDS) break;

        char *p1 = strchr(line, '|');
        if (!p1) continue;
        *p1 = '\0';
        char *p2 = strchr(p1 + 1, '|');
        if (!p2) continue;
        *p2 = '\0';

        int box = atoi(line);
        if (box < 1) box = 1;
        if (box > MAX_BOX) box = MAX_BOX;

        cards[cardCount].box = box;
        strncpy(cards[cardCount].question, p1 + 1, MAX_LEN - 1);
        cards[cardCount].question[MAX_LEN - 1] = '\0';
        strncpy(cards[cardCount].answer, p2 + 1, MAX_LEN - 1);
        cards[cardCount].answer[MAX_LEN - 1] = '\0';
        cardCount++;
    }
    fclose(fp);
}

/* ---------------------- card management ---------------------- */

void add_card(void) {
    if (cardCount >= MAX_CARDS) {
        printf("  [!] Card limit reached (%d).\n", MAX_CARDS);
        return;
    }
    Card c;
    line_sep('-', 50);
    printf("  ADD NEW CARD\n");
    line_sep('-', 50);
    read_line("  Question : ", c.question, MAX_LEN);
    read_line("  Answer   : ", c.answer, MAX_LEN);
    if (c.question[0] == '\0' || c.answer[0] == '\0') {
        printf("  [!] Question and answer cannot be empty. Card not added.\n");
        return;
    }
    c.box = 1;
    cards[cardCount++] = c;
    save_cards();
    printf("  [OK] Card added to Box 1. Total cards: %d\n", cardCount);
}

void view_cards(void) {
    line_sep('=', 70);
    printf("  ALL CARDS (%d)\n", cardCount);
    line_sep('=', 70);
    if (cardCount == 0) {
        printf("  No cards yet.\n");
        return;
    }
    for (int i = 0; i < cardCount; i++) {
        printf("  #%-3d [Box %d]\n", i + 1, cards[i].box);
        printf("     Q: %s\n", cards[i].question);
        printf("     A: %s\n", cards[i].answer);
        line_sep('-', 70);
    }
}

void delete_card(void) {
    if (cardCount == 0) {
        printf("  No cards to delete.\n");
        return;
    }
    view_cards();
    int n = read_int("  Enter card number to delete (0 to cancel): ");
    if (n < 1 || n > cardCount) {
        printf("  Cancelled.\n");
        return;
    }
    for (int i = n - 1; i < cardCount - 1; i++)
        cards[i] = cards[i + 1];
    cardCount--;
    save_cards();
    printf("  [OK] Card deleted. Remaining: %d\n", cardCount);
}

void show_box_stats(void) {
    int count[MAX_BOX + 1] = {0};
    for (int i = 0; i < cardCount; i++) count[cards[i].box]++;

    line_sep('=', 50);
    printf("  PROGRESS (Leitner Boxes)   Session #%d\n", sessionNo);
    line_sep('=', 50);
    for (int b = 1; b <= MAX_BOX; b++) {
        printf("  Box %d (every %2d session%s): %2d  ",
               b, 1 << (b - 1), (b == 1 ? " " : "s"), count[b]);
        for (int k = 0; k < count[b]; k++) putchar('#');
        putchar('\n');
    }
    line_sep('-', 50);
    printf("  Total cards: %d\n", cardCount);
    if (cardCount > 0)
        printf("  Mastered (Box %d): %d (%.0f%%)\n", MAX_BOX, count[MAX_BOX],
               100.0 * count[MAX_BOX] / cardCount);
}

void reset_progress(void) {
    char ans[16];
    read_line("  Move ALL cards back to Box 1? (y/n): ", ans, sizeof ans);
    if (tolower((unsigned char)ans[0]) == 'y') {
        for (int i = 0; i < cardCount; i++) cards[i].box = 1;
        sessionNo = 1;
        save_cards();
        printf("  [OK] Progress reset.\n");
    } else {
        printf("  Cancelled.\n");
    }
}

/* ---------------------- revision session ---------------------- */

/* A card is "due" when the session number is a multiple of its box interval */
int is_due(const Card *c) {
    int interval = 1 << (c->box - 1);      /* 1,2,4,8,16 */
    return (sessionNo % interval) == 0;
}

void shuffle(int *arr, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int t = arr[i]; arr[i] = arr[j]; arr[j] = t;
    }
}

void revise(void) {
    if (cardCount == 0) {
        printf("  No cards available. Add some first.\n");
        return;
    }

    int due[MAX_CARDS], dueCount = 0;
    for (int i = 0; i < cardCount; i++)
        if (is_due(&cards[i])) due[dueCount++] = i;

    line_sep('=', 60);
    printf("  REVISION SESSION #%d\n", sessionNo);
    line_sep('=', 60);

    if (dueCount == 0) {
        printf("  No cards are due this session (all are in higher boxes).\n");
        printf("  Come back next session!\n");
        sessionNo++;
        save_cards();
        return;
    }

    printf("  %d card(s) due today.  Type 'q' at any answer prompt to stop.\n", dueCount);
    shuffle(due, dueCount);

    int unknownList[MAX_CARDS];
    int known = 0, unknown = 0, reviewed = 0;

    for (int d = 0; d < dueCount; d++) {
        Card *c = &cards[due[d]];
        char buf[64];

        printf("\n");
        line_sep('-', 60);
        printf("  Card %d of %d                         [Box %d]\n", d + 1, dueCount, c->box);
        line_sep('-', 60);
        printf("  Q: %s\n", c->question);
        printf("\n  (Think of your answer, then press Enter to reveal...) ");
        fgets(buf, sizeof buf, stdin);

        printf("  A: %s\n\n", c->answer);

        int choice = 0;
        while (choice == 0) {
            printf("  Did you know it?  [y] Known   [n] Not known   [q] Quit : ");
            if (fgets(buf, sizeof buf, stdin) == NULL) { choice = 'q'; break; }
            char ch = (char)tolower((unsigned char)buf[0]);
            if (ch == 'y' || ch == 'n' || ch == 'q') choice = ch;
            else printf("  Please enter y, n or q.\n");
        }
        if (choice == 'q') break;

        reviewed++;
        if (choice == 'y') {
            if (c->box < MAX_BOX) c->box++;
            known++;
            printf("  -> Great! Moved up to Box %d.\n", c->box);
        } else {
            c->box = 1;
            unknownList[unknown++] = due[d];
            printf("  -> No worries. Back to Box 1, you'll see it more often.\n");
        }
    }

    /* ---------------- summary ---------------- */
    printf("\n");
    line_sep('=', 60);
    printf("  SESSION SUMMARY\n");
    line_sep('=', 60);
    printf("  Cards due        : %d\n", dueCount);
    printf("  Cards reviewed   : %d\n", reviewed);
    printf("  Known            : %d\n", known);
    printf("  Not known        : %d\n", unknown);
    if (reviewed > 0)
        printf("  Accuracy         : %.1f%%\n", 100.0 * known / reviewed);

    if (unknown > 0) {
        printf("\n  Cards to revise again:\n");
        for (int i = 0; i < unknown; i++) {
            printf("   %d. Q: %s\n", i + 1, cards[unknownList[i]].question);
            printf("      A: %s\n", cards[unknownList[i]].answer);
        }
    }
    if (reviewed > 0 && unknown == 0)
        printf("\n  Excellent! You knew every card you reviewed.\n");

    sessionNo++;
    save_cards();
    printf("\n  [OK] Progress saved.\n");
}

/* ---------------------- main menu ---------------------- */

void print_menu(void) {
    printf("\n");
    line_sep('=', 50);
    printf("        FLASH CARD REVISION TOOL\n");
    printf("      PPS Hackathon | Project C-007\n");
    line_sep('=', 50);
    printf("   1. Start revision session\n");
    printf("   2. Add a new card\n");
    printf("   3. View all cards\n");
    printf("   4. Delete a card\n");
    printf("   5. View progress (box levels)\n");
    printf("   6. Reset progress\n");
    printf("   0. Exit\n");
    line_sep('-', 50);
}

int main(void) {
    srand((unsigned)time(NULL));
    load_cards();

    int choice;
    do {
        print_menu();
        choice = read_int("  Enter your choice: ");
        printf("\n");
        switch (choice) {
            case 1: revise();        break;
            case 2: add_card();      break;
            case 3: view_cards();    break;
            case 4: delete_card();   break;
            case 5: show_box_stats();break;
            case 6: reset_progress();break;
            case 0: printf("  Progress saved. Happy studying!\n"); break;
            default: printf("  [!] Invalid choice. Try again.\n");
        }
        if (choice != 0 && choice != -1) pause_enter();
    } while (choice != 0 && choice != -1);

    save_cards();
    return 0;
}
