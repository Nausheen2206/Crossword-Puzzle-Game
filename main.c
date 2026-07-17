#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define GRID_SIZE 5
#define HASH_SIZE 101

struct WordNode {
    char word[20];
    char clue[100];
    int row, col;
    char direction; // 'A' = across, 'D' = down
    int clueNumber;
    int solved;
    struct WordNode *next;         // For linked list
    struct WordNode *hashNext;     // For hash table chaining
} WordNode;
typedef struct WordNode*NODEPTR;
char crossword[GRID_SIZE][GRID_SIZE];
NODEPTR wordList = NULL;
NODEPTR hashTable[HASH_SIZE];

int score = 0, attempts = 0;

// ===================== Grid =======================

void initializeGrid() {
    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++)
            crossword[i][j] = '.';
}

void placeWordInGrid(NODEPTR node, int reveal) {
    int len = strlen(node->word);
    for (int i = 0; i < len; i++) {
        int r = node->row + (node->direction == 'D' ? i : 0);
        int c = node->col + (node->direction == 'A' ? i : 0);
        crossword[r][c] = reveal ? node->word[i] : '_';
    }
}

void displayGrid() {
    printf("\nCrossword Grid:\n");
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            printf("%c ", crossword[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}

// ===================== Hashing =======================

int hash(int clueNumber) {
    return clueNumber % HASH_SIZE;
}

void insertIntoHashTable(NODEPTR node) {
    int index = hash(node->clueNumber);
    node->hashNext = hashTable[index];
    hashTable[index] = node;
}

NODEPTR getFromHashTable(int clueNumber) {
    int index = hash(clueNumber);
    NODEPTR current = hashTable[index];
    while (current != NULL) {
        if (current->clueNumber == clueNumber)
            return current;
        current = current->hashNext;
    }
    return NULL;
}

// ===================== Word Management =======================

void addWord(char *word, char *clue, int row, int col, char direction, int clueNumber) {
    NODEPTR newNode = (NODEPTR)malloc(sizeof(WordNode));
    strcpy(newNode->word, word);
    strcpy(newNode->clue, clue);
    newNode->row = row;
    newNode->col = col;
    newNode->direction = direction;
    newNode->clueNumber = clueNumber;
    newNode->solved = 0;
    newNode->next = wordList;
    wordList = newNode;

    insertIntoHashTable(newNode);
    placeWordInGrid(newNode, 0); // place with blanks
}

void loadPuzzleFromFile(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("Error: Cannot open file %s\n", filename);
        return;
    }

    char line[200];
    char word[20], clue[100], direction;
    int row, col, clueNumber;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%d %19s %d %d %c %[^\n]", &clueNumber, word, &row, &col, &direction, clue) == 6) {
            addWord(word, clue, row, col, direction, clueNumber);
        } else {
            printf("Skipping malformed line: %s", line);
        }
    }

    fclose(fp);
    printf("Puzzle loaded from %s\n", filename);
}


void savePuzzleToFile(const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("Error: Cannot write to file %s\n", filename);
        return;
    }

    NODEPTR current = wordList;
    while (current != NULL) {
        fprintf(fp, "%d %s %d %d %c %s\n",
                current->clueNumber,
                current->word,
                current->row,
                current->col,
                current->direction,
                current->clue);
        current = current->next;
    }

    fclose(fp);
    printf("Puzzle saved to %s\n", filename);
}

void showUnsolvedClues() {
    printf("\nUnsolved Clues:\n");
    NODEPTR curr = wordList;
    while (curr) {
        if (!curr->solved)
            printf("%d (%s): %s\n", curr->clueNumber, curr->direction == 'A' ? "Across" : "Down", curr->clue);
        curr = curr->next;
    }
}

// ===================== Score Saving =======================

void saveScoreToFile(const char *filename, const char *playerName, int score, int attempts, int timeTaken) {
    FILE *fp = fopen(filename, "a");
    if (!fp) {
        printf("Error writing to %s\n", filename);
        return;
    }
    fprintf(fp, "%s %d %d %d\n", playerName, score, attempts, timeTaken);
    fclose(fp);
}

// ===================== Gameplay =======================

void playGame() {
    int clueInput;
    char guess[20];

    while (1) {
        showUnsolvedClues();
        printf("\nEnter clue number (0 to quit, -1 for hint): ");
        scanf("%d", &clueInput);

        if (clueInput == 0) break;

        if (clueInput == -1) {
            printf("Enter clue number for hint: ");
            scanf("%d", &clueInput);
            NODEPTR hintWord = getFromHashTable(clueInput);
            if (hintWord) {00
                printf("Hint: First letter is '%c'\n", hintWord->word[0]);
            } else {
                printf("Invalid clue number.\n");
            }
            continue;
        }

        NODEPTR word = getFromHashTable(clueInput);
        if (!word) {
            printf("Invalid clue number.\n");
            continue;
        }

        if (word->solved) {
            printf("Clue already solved.\n");
            continue;
        }

        printf("Clue %d (%s): %s\n",
               word->clueNumber,
               word->direction == 'A' ? "Across" : "Down",
               word->clue);

        printf("Your answer: ");
        scanf("%s", guess);

        attempts++;

        if (strcasecmp(guess, word->word) == 0) {
            printf("Correct!\n");
            word->solved = 1;
            score++;
            placeWordInGrid(word, 1); // Reveal word
        } else {
            printf("Incorrect! Try again.\n");
        }

        displayGrid();
    }
}

// ===================== Main =======================

int main() {
    char playerName[50];
    time_t start, end;

    printf("==============================\n");
    printf(" Welcome to the Crossword Game\n");
    printf("==============================\n");
    printf("This is a 5x5 puzzle game with clues.\n");
    printf("Enter the clue number to answer.\n");
    printf("Enter -1 for a hint, or 0 to quit.\n\n");

    printf("Enter your name: ");
    scanf("%s", playerName);
    printf("\nHello %s, good luck! Let's begin.\n", playerName);

    initializeGrid();
    loadPuzzleFromFile("puzzle.txt");
    displayG+rid();

    start = time(NULL);
    playGame();
    end = time(NULL);

    int duration = (int)difftime(end, start);

    printf("\nGame Over!\n");
    printf("Total Score: %d\nTotal Attempts: %d\nTime Taken: %d seconds\n", score, attempts, duration);

    saveScoreToFile("scores.txt", playerName, score, attempts, duration);
    savePuzzleToFile("saved_puzzle.txt");

    printf("Thanks for playing, %s!\n", playerName);
    return 0;
}


