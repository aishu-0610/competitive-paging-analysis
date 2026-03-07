#include <stdio.h>
#include <limits.h>   // for INT_MAX

// Function to check if page is already present in frames
int search(int key, int frame[], int capacity) {
    for (int i = 0; i < capacity; i++)
        if (frame[i] == key)
            return 1;
    return 0;
}

// Function to find the page in frame[] that will NOT be used for the longest time in future
// Returns index of the victim page
int findFarthest(int ref[], int n, int current_index, int frame[], int capacity) {
    int farthest = -1;          // index in ref[] that is farthest
    int victim_index = -1;      // index in frame[] to replace

    for (int i = 0; i < capacity; i++) {
        int j;
        // Look for this page's next occurrence in future
        for (j = current_index; j < n; j++) {
            if (frame[i] == ref[j]) {
                if (j > farthest) {
                    farthest = j;
                    victim_index = i;
                }
                break;
            }
        }
        // If page is never used again → it's the best to replace (priority)
        if (j == n) {
            return i;   // immediately return — never used again is optimal victim
        }
    }

    // If all pages appear again, return the one with maximum distance
    if (victim_index == -1)
        victim_index = 0;   // fallback (shouldn't normally happen)

    return victim_index;
}

// Optimal Page Replacement main function
void optimalPageReplacement(int ref[], int n, int capacity) {
    int frame[capacity];
    for (int i = 0; i < capacity; i++)
        frame[i] = -1;   // -1 means empty

    int page_faults = 0;
    int hits = 0;

    printf("\nRef string: ");
    for (int i = 0; i < n; i++)
        printf("%d ", ref[i]);
    printf("\n\n");

    printf("Step | Page | Frames                  | Fault/Hit\n");
    printf("-----|------|-------------------------|----------\n");

    for (int i = 0; i < n; i++) {
        printf("%4d | %4d | ", i+1, ref[i]);

        // Page hit
        if (search(ref[i], frame, capacity)) {
            hits++;
            printf("[hit]  ");
        }
        // Page fault
        else {
            page_faults++;

            // Find empty frame first
            int empty_found = 0;
            for (int j = 0; j < capacity; j++) {
                if (frame[j] == -1) {
                    frame[j] = ref[i];
                    empty_found = 1;
                    break;
                }
            }

            // No empty frame → replace using optimal rule
            if (!empty_found) {
                int victim = findFarthest(ref, n, i+1, frame, capacity);
                frame[victim] = ref[i];
            }

            printf("[FAULT]");
        }

        // Print current frame contents
        printf("   ");
        for (int j = 0; j < capacity; j++) {
            if (frame[j] == -1)
                printf("- ");
            else
                printf("%d ", frame[j]);
        }
        printf("\n");
    }

    printf("\nTotal page faults  = %d\n", page_faults);
    printf("Total hits         = %d\n", hits);
    printf("Hit ratio          = %.2f%%\n", (float)hits / n * 100);
}

int main() {
    // Example reference string (very common in textbooks)
    int ref[] = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    int n = sizeof(ref) / sizeof(ref[0]);

    int capacity = 3;   // number of frames

    printf("=== Optimal (Belady's) Page Replacement ===\n");
    printf("Number of frames = %d\n\n", capacity);

    optimalPageReplacement(ref, n, capacity);

    return 0;
}