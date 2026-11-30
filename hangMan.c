
#include <stdio.h>
#include <malloc.h>
#include <stdbool.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <windows.h>

bool checkForIncompletion(int size, char guessedWord[]);
int checkForLetterInWord(const char word[], char userWord[], char letterOrWord[], int size);
void gameInstruction(void);
void arrDisplay(char word[], int size);
void printHangMan(int lives, int maxLives);
int theGame(char word[], int difficultylvl, int wordLength);
void saveScore(int score, int difficultylvl);
FILE *openScoreFile(const char *mode);
long long loadTotalPoints(void);
void clearInputLine(void);

/*
 * Set up the random words and load the saved total points.
 * Show the menu and display instructions if requested.
 * Exit if the player chooses to leave.
 * Ask for a difficulty between 1 and 3, then pick a random word.
 * Play the round, add its score to the total, and save the result.
 * Ask whether to play again and repeat if the answer is yes.
 */
int main() {
    srand(time(NULL));
    char choice;
    int difficultylvl;
    int score = 0;
    long long totalPoints = loadTotalPoints();

    char *wordBank[3][15] = {
        {"flower", "ball", "person", "what", "place", "become", "large", "another", "group", "people", "school", "public", "possible", "develop", "little"},
        {"horizontal", "medieval", "revision", "derivative", "composition", "probation", "framework", "restoration", "discipline", "programmer", "recognition", "mountain", "battery", "splash", "backpack"},
        {"circumterrestrial", "polyglottist", "preadornment", "pedagogical", "paraphernalia", "micromorphology", "serpentises", "progymnasmata", "theorematically", "cannibalize", "silhouette", "characterized", "disenfranchised", "diachronous", "isophenomenal"}
    };

    while (true) {
        do {
            printf("\n"
                   "  +------------------------------------+\n"
                   "  |              HANGMAN               |\n"
                   "  |         Devs: Nick, Yannik         |\n"
                   "  +------------------------------------+\n"
                   "\n"
                   "    Total points: %lld\n"
                   "\n"
                   "    [S]  Start game\n"
                   "    [I]  How to play\n"
                   "    [E]  Exit\n"
                   "\n"
                   "  --------------------------------------\n"
                   "    Your choice: ", totalPoints);
            fflush(stdout);
            if (scanf(" %c", &choice) != 1) return 0;
            clearInputLine();
            choice = tolower((unsigned char)choice);
            if (choice == 'i')
                gameInstruction();
        } while (choice != 's' && choice != 'e');

        switch (choice) {
            case 's':
                do {
                    printf("Choose difficulty [1-3]: ");
                    fflush(stdout);
                    char difficultyInput[64];
                    if (fgets(difficultyInput, sizeof difficultyInput, stdin) == NULL)
                        return 0;
                    if (strchr(difficultyInput, '\n') == NULL)
                        clearInputLine();
                    if (sscanf(difficultyInput, "%d", &difficultylvl) != 1) {
                        difficultylvl = 0;
                    }
                } while (difficultylvl > 3 || difficultylvl < 1);
                break;
            case 'e':
                return 0;
        }

        int r = rand() % 15;
        char *word = wordBank[difficultylvl - 1][r];
        int wordLength = strlen(word);
        score = theGame(word, difficultylvl, wordLength);
        if (score < 0) return 0;
        totalPoints += score;
        printf("Round score: %d\nTotal points: %lld\n", score, totalPoints);
        saveScore(score, difficultylvl);

        char playAgain;
        do {
            printf("\nPlay again? [y/n]: ");
            fflush(stdout);
            if (scanf(" %c", &playAgain) != 1) return 0;
            playAgain = tolower((unsigned char)playAgain);
            clearInputLine();
        } while (playAgain != 'y' && playAgain != 'n');

        if (playAgain == 'n') break;
    }
    return 0;
}

// Discard the rest of the current input line without a getchar loop.
/*
 * Remove any remaining characters from the current input line.
 */
void clearInputLine(void) {
    scanf("%*[^\n]");
    getchar();
}

// Displays any array
/*
 * Print each character in the given array.
 */
void arrDisplay(char word[], int size) {
    for (int i = 0; i < size; i++) {
        printf("%c", word[i]);
    }
}

/*
 * If the guess is one letter, check every position and reveal all matches.
 * Return zero if a letter matches, or one if it does not.
 * If the guess is a whole word, compare it with the secret word.
 * Return three for a correct whole word, or one for an incorrect word.
 */
int checkForLetterInWord(const char word[], char guessedWord[], char letterOrWord[], int size) {
    if (letterOrWord[1] == '\0') {
        int ifChange = 1;
        for (int i = 0; i < size; i++) {
            if (word[i] == letterOrWord[0]) {
                guessedWord[i] = letterOrWord[0];
                ifChange = 0;
            }
        }
        return ifChange;
    } else {
        if (strcmp(word, letterOrWord) == 0) {
            return 3;
        }
        return 1;
    }
}

/*
 * Look for underscores in the hidden word.
 * Return true if any letters are still hidden; otherwise, return false.
 */
bool checkForIncompletion(int size, char guessedWord[]) {
    for (int i = 0; i < size; i++) {
        if (guessedWord[i] == '_') {
            return true;
        }
    }
    return false;
}

/*
 * Calculate how many lives have been lost and choose the drawing stage.
 * Display the gallows and the body parts for that stage.
 */
void printHangMan(int lives, int maxLives) {
    int mistakes = maxLives - lives;
    int stage = (mistakes * 6 + maxLives / 2) / maxLives;
    printf("\n");
    printf(" +---+\n");
    printf(" |   |\n");

    // Head
    if (stage >= 1)
        printf(" O   |\n");
    else
        printf("     |\n");

    // Body and arms
    if (stage >= 2) {
        if (stage >= 4)
            printf("/|\\  |\n");
        else if (stage >= 3)
            printf("/|   |\n");
        else
            printf(" |   |\n");
    } else
        printf("     |\n");

    // Legs
    if (stage >= 6)
        printf("/ \\  |\n");
    else if (stage >= 5)
        printf("/    |\n");
    else
        printf("     |\n");

    printf("     |\n");
    printf("=======\n");
}

/*
 * Set the starting lives based on difficulty and hide the word with underscores.
 * While letters remain hidden and the player has lives, display the game and read a guess.
 * End the round if input cannot be read.
 * Deduct a life for an oversized guess, convert other guesses to lowercase, and skip empty guesses.
 * Check the guess, reveal matching letters, and deduct a life for an incorrect guess.
 * Finish the round immediately if the whole word is guessed correctly.
 * Display the final hangman and reveal the word.
 * Award zero points for a loss, or remaining lives multiplied by difficulty for a win.
 */
int theGame(char word[], int difficultylvl, int wordLength) {
    int maxLives = 11 - (2 * difficultylvl);
    int hangedman = maxLives;
    char *userinput = _alloca((size_t)wordLength + 2); // Space for newline and null terminator
    char *guessedWord = _alloca((size_t)wordLength);
    for (int i = 0; i < wordLength; i++) {
        guessedWord[i] = '_';
    }

    while (checkForIncompletion(wordLength, guessedWord) && hangedman > 0) {
        printHangMan(hangedman, maxLives);
        arrDisplay(guessedWord, wordLength);
        printf("\nYou got %d lives left. \nEnter your letter or word: ", hangedman);
        fflush(stdout);
        if (fgets(userinput, wordLength + 2, stdin) == NULL) {
            printf("\nGame ended before completion.\n");
            return -1;
        }
        // Discard guesses that exceed the word length.
        if (strlen(userinput) > (size_t)wordLength && strchr(userinput, '\n') == NULL) {
            clearInputLine();
            hangedman--;
            continue;
        }
        userinput[strcspn(userinput, "\n")] = '\0';
        for (int i = 0; userinput[i] != '\0'; i++) {
            userinput[i] = tolower((unsigned char)userinput[i]);
        }
        if (userinput[0] == '\0')
            continue;

        int life = checkForLetterInWord(word, guessedWord, userinput, wordLength);
        if (life == 3) {
            break;
        }
        hangedman -= life;
    }

    if (hangedman <= 0) {
        printHangMan(hangedman, maxLives);
        printf("\nSorry, You lost. The word was: ");
        arrDisplay(word, wordLength);
        printf("\n");
        return 0;
    } else {
        printHangMan(hangedman, maxLives);
        printf("You won! The word was: ");
        arrDisplay(word, wordLength);
        printf("\n");
        return hangedman * difficultylvl;
    }
}

/*
 * Explain the goal, difficulty levels, lives, guessing rules, scoring, and saved points.
 */
void gameInstruction(void) {
    printf("\n=== HOW TO PLAY ===\n"
           "Guess the hidden word before you run out of lives.\n\n"
           "1. Choose a difficulty:\n"
           "   1 - Easy:   9 lives\n"
           "   2 - Medium: 7 lives\n"
           "   3 - Hard:   5 lives\n\n"
           "2. Enter one letter or guess the whole word.\n"
           "3. Correct letters appear in the hidden word.\n"
           "4. Each incorrect guess costs one life.\n"
           "5. Uppercase and lowercase letters are accepted.\n\n"
           "Reveal every letter or guess the word to win!\n"
           "Your score is remaining lives x difficulty.\n"
           "Points from completed rounds add to your total.\n"
           "Your total is restored when you reopen the game.\n"
           "Results are saved in scores.txt.\n"
           "===================\n\n");
}

// Always use the score file beside the executable, regardless of how it is launched.
/*
 * Find the folder containing the program and build the path to scores.txt.
 * Return an error if the path cannot be used.
 * Otherwise, open the file in the requested mode and return it.
 */
FILE *openScoreFile(const char *mode) {
    char path[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        errno = EINVAL;
        return NULL;
    }
    char *filename = strrchr(path, '\\');
    if (filename == NULL || (size_t)(filename + 1 - path) + sizeof "scores.txt" > sizeof path) {
        errno = EINVAL;
        return NULL;
    }
    strcpy(filename + 1, "scores.txt");
    return fopen(path, mode);
}

// Add up saved round scores so existing game history also counts.
/*
 * Open the score file for reading, or start at zero if it does not exist.
 * Read each saved result and add valid scores to the total.
 * Report any reading errors, close the file, and return the total.
 */
long long loadTotalPoints(void) {
    FILE *file = openScoreFile("r");
    if (file == NULL) {
        if (errno != ENOENT)
            printf("Could not load saved points from scores.txt.\n");
        return 0;
    }

    long long total = 0;
    char line[256];
    while (fgets(line, sizeof line, file) != NULL) {
        int difficulty, points;
        if (sscanf(line, "Difficulty: %d | Score: %d |", &difficulty, &points) == 2
            && difficulty >= 1 && difficulty <= 3
            && points >= 0 && points <= (11 - 2 * difficulty) * difficulty) {
            total += points;
        }
    }
    if (ferror(file))
        printf("Error reading saved points from scores.txt.\n");
    fclose(file);
    return total;
}

// Append each completed round; the sum of these scores is the player's total.
/*
 * Open the score file for appending and display an error if opening fails.
 * Write the difficulty, score, and whether the player won or lost.
 * Close the file and display whether saving succeeded.
 */
void saveScore(int score, int difficultylvl) {
    FILE *file = openScoreFile("a");
    if (file == NULL) {
        printf("Error opening scores.txt.\n");
        return;
    }
    int written = fprintf(file, "Difficulty: %d | Score: %d | Result: %s\n",
                        difficultylvl, score, score > 0 ? "Won" : "Lost");
    int closed = fclose(file);
    if (written < 0 || closed != 0) {
        printf("Error saving score.\n");
    } else {
        printf("Score saved successfully!\n");
    }
}


