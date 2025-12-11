#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define ROWS 5
#define COLS 4
#define MAX_BOOKINGS 20

typedef struct {
    char name[50];
    char contact[15];
    int seatRow;
    int seatCol;
} Booking;

Booking bookings[MAX_BOOKINGS];
int seats[ROWS][COLS] = {0};
int bookingCount = 0;

typedef enum { MODE_BOOK, MODE_CANCEL, MODE_VIEW } AppMode;
AppMode currentMode = MODE_BOOK;

void loadBookings() {
    FILE *file = fopen("bookings.txt", "r");
    if (!file) return;
    bookingCount = 0;
    while (fscanf(file, "%[^|]|%[^|]|%d|%d\n",
                  bookings[bookingCount].name,
                  bookings[bookingCount].contact,
                  &bookings[bookingCount].seatRow,
                  &bookings[bookingCount].seatCol) != EOF) {
        seats[bookings[bookingCount].seatRow][bookings[bookingCount].seatCol] = 1;
        bookingCount++;
    }
    fclose(file);
}

void saveBookings() {
    FILE *file = fopen("bookings.txt", "w");
    if (!file) return;
    for (int i = 0; i < bookingCount; i++) {
        fprintf(file, "%s|%s|%d|%d\n", bookings[i].name, bookings[i].contact,
                bookings[i].seatRow, bookings[i].seatCol);
    }
    fclose(file);
}

int main() {
    InitWindow(650, 450, "Bus Seat Reservation System");
    SetTargetFPS(60);
    loadBookings();

    char inputName[50] = "";
    char inputContact[15] = "";
    char seatInput[4] = "";
    int inputStage = 0;
    bool actionDone = false;
    char message[64] = "";
    char bookingInfo[64] = "";

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("BUS RESERVATION", 220, 10, 25, DARKBLUE);

        if (currentMode == MODE_BOOK) DrawText("[BOOK MODE]", 250, 40, 20, DARKGREEN);
        else if (currentMode == MODE_CANCEL) DrawText("[CANCEL MODE]", 250, 40, 20, MAROON);
        else if (currentMode == MODE_VIEW) DrawText("[VIEW MY BOOKING]", 220, 40, 20, DARKPURPLE);

        DrawText("TAB: Switch Mode | V: View Booking | R: Reset | ESC: Exit", 90, 70, 15, DARKGRAY);

        // Draw seats
        for (int i = 0; i < ROWS; i++) {
            for (int j = 0; j < COLS; j++) {
                int x = 80 + j * 60;
                int y = 110 + i * 40;
                Rectangle seat = {x, y, 50, 30};
                Color color = seats[i][j] ? RED : GREEN;
                DrawRectangleRec(seat, color);
                char label[4];
                sprintf(label, "%c%d", 'A' + i, j + 1);
                DrawText(label, x + 10, y + 5, 20, BLACK);
            }
        }

        // Input fields
        if (!actionDone) {
            if (currentMode == MODE_BOOK) {
                DrawText("Name:", 50, 320, 20, BLACK);
                DrawText(inputName, 150, 320, 20, BLUE);

                DrawText("Contact:", 50, 350, 20, BLACK);
                DrawText(inputContact, 150, 350, 20, BLUE);

                DrawText("Seat (A1-E4):", 50, 380, 20, BLACK);
                DrawText(seatInput, 200, 380, 20, BLUE);
            } else if (currentMode == MODE_CANCEL || currentMode == MODE_VIEW) {
                DrawText("Name:", 50, 350, 20, BLACK);
                DrawText(inputName, 150, 350, 20, BLUE);
            }
        } else {
            DrawText(message, 180, 350, 20, DARKGREEN);
            if (currentMode == MODE_VIEW && strlen(bookingInfo) > 0) {
                DrawText(bookingInfo, 180, 380, 20, DARKBLUE);
            } else {
                DrawText("Press [R] to reset", 220, 380, 18, DARKGRAY);
            }
        }

        EndDrawing();

        // Input logic
        int key = GetCharPressed();
        if (key >= 32 && key <= 126 && !actionDone) {
            if (currentMode == MODE_BOOK) {
                if (inputStage == 0 && strlen(inputName) < 49) strncat(inputName, (char[]){key, 0}, 1);
                else if (inputStage == 1 && strlen(inputContact) < 14) strncat(inputContact, (char[]){key, 0}, 1);
                else if (inputStage == 2 && strlen(seatInput) < 3) strncat(seatInput, (char[]){key, 0}, 1);
            } else if ((currentMode == MODE_CANCEL || currentMode == MODE_VIEW) && strlen(inputName) < 49) {
                strncat(inputName, (char[]){key, 0}, 1);
            }
        }

        if (IsKeyPressed(KEY_BACKSPACE) && !actionDone) {
            if (currentMode == MODE_BOOK) {
                if (inputStage == 0 && strlen(inputName) > 0) inputName[strlen(inputName) - 1] = '\0';
                else if (inputStage == 1 && strlen(inputContact) > 0) inputContact[strlen(inputContact) - 1] = '\0';
                else if (inputStage == 2 && strlen(seatInput) > 0) seatInput[strlen(seatInput) - 1] = '\0';
            } else if (strlen(inputName) > 0) {
                inputName[strlen(inputName) - 1] = '\0';
            }
        }

        if (IsKeyPressed(KEY_ENTER)) {
            if (!actionDone) {
                if (currentMode == MODE_BOOK) {
                    inputStage++;
                    if (inputStage > 2) {
                        int r = seatInput[0] - 'A';
                        int c = atoi(&seatInput[1]) - 1;
                        if (r >= 0 && r < ROWS && c >= 0 && c < COLS && !seats[r][c]) {
                            seats[r][c] = 1;
                            strcpy(bookings[bookingCount].name, inputName);
                            strcpy(bookings[bookingCount].contact, inputContact);
                            bookings[bookingCount].seatRow = r;
                            bookings[bookingCount].seatCol = c;
                            bookingCount++;
                            saveBookings();
                            sprintf(message, "Seat %c%d booked!", 'A' + r, c + 1);
                        } else {
                            sprintf(message, "Invalid or already booked seat!");
                        }
                        actionDone = true;
                    }
                } else if (currentMode == MODE_CANCEL) {
                    int found = -1;
                    for (int i = 0; i < bookingCount; i++) {
                        if (strcmp(bookings[i].name, inputName) == 0) {
                            found = i;
                            break;
                        }
                    }
                    if (found != -1) {
                        int r = bookings[found].seatRow;
                        int c = bookings[found].seatCol;
                        seats[r][c] = 0;
                        for (int i = found; i < bookingCount - 1; i++)
                            bookings[i] = bookings[i + 1];
                        bookingCount--;
                        saveBookings();
                        sprintf(message, "Booking cancelled for seat %c%d", 'A' + r, c + 1);
                    } else {
                        sprintf(message, "No booking found for that name.");
                    }
                    actionDone = true;
                } else if (currentMode == MODE_VIEW) {
                    int found = -1;
                    for (int i = 0; i < bookingCount; i++) {
                        if (strcmp(bookings[i].name, inputName) == 0) {
                            found = i;
                            break;
                        }
                    }
                    if (found != -1) {
                        sprintf(message, "Booking found!");
                        sprintf(bookingInfo, "Seat: %c%d | Contact: %s",
                                'A' + bookings[found].seatRow,
                                bookings[found].seatCol + 1,
                                bookings[found].contact);
                    } else {
                        sprintf(message, "No booking found for that name.");
                        bookingInfo[0] = '\0';
                    }
                    actionDone = true;
                }
            }
        }

        if (IsKeyPressed(KEY_R)) {
            inputStage = 0;
            inputName[0] = inputContact[0] = seatInput[0] = '\0';
            message[0] = bookingInfo[0] = '\0';
            actionDone = false;
        }

        if (IsKeyPressed(KEY_TAB)) {
            currentMode = (currentMode + 1) % 2;  // only book/cancel here
            inputStage = 0;
            inputName[0] = inputContact[0] = seatInput[0] = '\0';
            message[0] = bookingInfo[0] = '\0';
            actionDone = false;
        }

        if (IsKeyPressed(KEY_V)) {
            currentMode = MODE_VIEW;
            inputStage = 0;
            inputName[0] = '\0';
            message[0] = bookingInfo[0] = '\0';
            actionDone = false;
        }
    }

    CloseWindow();
    return 0;
}
