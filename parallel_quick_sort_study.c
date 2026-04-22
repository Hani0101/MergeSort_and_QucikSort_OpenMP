#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#define N1 100000
#define N2 500000
#define N3 1000000
#define THRESHOLD 8000 // the threshold is used to control task creation, because if we create tasks for small subarrays the await time will become so long which will lead to worse performance

void fill_random_array(int array[], int n) {
    for (int i = 0; i < n; i++) {
        array[i] = (rand() % 1001); //generating values between 0, 1000
    }
}

// Swaps two elements in the array
void swap(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

int partition(int arr[], int low, int high) {
    int pivot = arr[high];
    int i = low - 1;

    for (int j = low; j < high; j++) {
        if (arr[j] <= pivot) {
            i++;
            swap(&arr[i], &arr[j]);
        }
    }

    swap(&arr[i + 1], &arr[high]);
    return i + 1;
}

// Serial quick sort
void quickSort(int arr[], int low, int high) {
    if (low < high) {
        int pivotIndex = partition(arr, low, high);

        quickSort(arr, low, pivotIndex - 1);

        quickSort(arr, pivotIndex + 1, high);
    }
}

// Parallel quick sort
void quickSortParallel(int arr[], int low, int high, int threshold) {
    if (low < high) {
        // Partition the array and get the pivot index
        int pivotIndex = partition(arr, low, high);

        if ((high - low) < threshold) { //use serial when problem becomes small (cutoff Threshold)
            quickSort(arr, low, pivotIndex - 1);
            quickSort(arr, pivotIndex + 1, high);
        } else {

            #pragma omp task firstprivate(arr, low, pivotIndex) // we use firstprivate to take the value initialized outside the directives
            quickSortParallel(arr, low, pivotIndex - 1, threshold);

            #pragma omp task firstprivate(arr, high, pivotIndex)
            quickSortParallel(arr, pivotIndex + 1, high, threshold);

            #pragma omp taskwait
        }
    }
}

int verify(int reference[], int result[], int n) {
    for (int i = 0; i < n; i++) {
        if (reference[i] != result[i]) {
            printf("  MISMATCH at index %d: reference=%d, result=%d\n", i, reference[i], result[i]);
            return 0;
        }
    }
    return 1;
}


double testCases(char testCase[], int isParallel, int n, int threadsNum, int withThreshold, double serialTime, int original[], int reference[]) {
    printf("For array size: %d\n", n);

    int *arr = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++)
        arr[i] = original[i]; // copy og array to arr

    double start_time = omp_get_wtime();
    if (isParallel == 1) {
        printf("Number of threads being used: %d\n", threadsNum);
        omp_set_num_threads(threadsNum);

        #pragma omp parallel
        #pragma omp single
        if (withThreshold == 1) {
            quickSortParallel(arr, 0, n - 1, THRESHOLD);
        } else {
            quickSortParallel(arr, 0, n - 1, 0);
        }
    } else {
        quickSort(arr, 0, n - 1);
    }
    double end_time = omp_get_wtime();

    double programTime = end_time - start_time;
    printf("Time taken to complete %s Quick Sort in seconds: %f\n", testCase, programTime);

    //verifying results
    if (isParallel) {
        double speedup    = serialTime / programTime;
        double efficiency = (speedup / threadsNum) * 100.0;
        printf("Speedup:    %.4f \n", speedup);
        printf("Efficiency: %.2f %%\n", efficiency);
        if (verify(reference, arr, n))
            printf("Verification outcome is successful.\n");
        else
            printf("Verification outcome has failed!\n");
    }

    free(arr);
    return programTime;
}

int main() {
    double serialTimes[3]; // used to store amount of time it takes the serial algorithms to complete, will be used for speedup calculation
    int threadsToBeTested[] = {2, 4, 8};
    int sizes[] = {N1, N2, N3};

    // trying a different approach for verfying results
    // we create the original arrays for all the test cases first
    // then we add them to reference array and from this array we test our results later on
    int *original[3];
    original[0] = malloc(N1 * sizeof(int));
    original[1] = malloc(N2 * sizeof(int));
    original[2] = malloc(N3 * sizeof(int));
    fill_random_array(original[0], N1);
    fill_random_array(original[1], N2);
    fill_random_array(original[2], N3);

    int *reference[3];
    reference[0] = malloc(N1 * sizeof(int));
    reference[1] = malloc(N2 * sizeof(int));
    reference[2] = malloc(N3 * sizeof(int));
    for (int i = 0; i < N1; i++) reference[0][i] = original[0][i];
    for (int i = 0; i < N2; i++) reference[1][i] = original[1][i];
    for (int i = 0; i < N3; i++) reference[2][i] = original[2][i];

    printf("Sorting reference arrays to verify results later on...\n\n");
    quickSort(reference[0], 0, N1 - 1);
    quickSort(reference[1], 0, N2 - 1);
    quickSort(reference[2], 0, N3 - 1);

    // Serial test
    printf("Serial Test cases: \n");
    for (int s = 0; s < 3; s++)
        serialTimes[s] = testCases("Serial", 0, sizes[s], 0, 0, 0, original[s], NULL);

    printf("---------------------------------------\n\n");
    for (int i = 0; i < 3; i++) {
        printf("Parallel Test cases With Threshold (%d threads): \n", threadsToBeTested[i]);
        for (int s = 0; s < 3; s++)
            testCases("Parallel", 1, sizes[s], threadsToBeTested[i], 1, serialTimes[s], original[s], reference[s]);
    }

    printf("----------------------------------\n\n");
    for (int i = 0; i < 3; i++) {
        printf("Parallel Test cases Without Threshold (%d threads): \n", threadsToBeTested[i]);
        for (int s = 0; s < 3; s++)
            testCases("Parallel", 1, sizes[s], threadsToBeTested[i], 0, serialTimes[s], original[s], reference[s]);
    }

    // Free all allocated arrays
    for (int s = 0; s < 3; s++) {
        free(original[s]);
        free(reference[s]);
    }

    return 0;
}