#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#define N1 100000
#define N2 500000
#define N3 1000000
#define THRESHOLD 8000 // the threshhold is used to control task creation, because if we create tasks for small subbarrays the await time will become so long which will lead to worse performance

void fill_random_array(int array[], int n) {
    for (int i = 0; i < n; i++) {
        array[i] = (rand() % 1001); //generating values between 0, 1000
    }
}

void merge(int arr[], int left, int mid, int right) {
    int i, j, k;
    int n1 = mid - left + 1;

    int n2 = right - mid;

    // Create temporary arrays
    int *leftArr  = malloc(n1 * sizeof(int));
    int *rightArr = malloc(n2 * sizeof(int));
    // Copy data to temporary arrays
    for (i = 0; i < n1; i++)
        leftArr[i] = arr[left + i];
    for (j = 0; j < n2; j++)
        rightArr[j] = arr[mid + 1 + j];

    // Merge the temporary arrays back into arr[left..right]
    i = 0;
    j = 0;
    k = left;
    while (i < n1 && j < n2) {
        if (leftArr[i] <= rightArr[j]) {
            arr[k] = leftArr[i];
            i++;
        }
        else {
            arr[k] = rightArr[j];
            j++;
        }
        k++;
    }

    // Copy the remaining elements of leftArr[], if any
    while (i < n1) {
        arr[k] = leftArr[i];
        i++;
        k++;
    }

    // Copy the remaining elements of rightArr[], if any
    while (j < n2) {
        arr[k] = rightArr[j];
        j++;
        k++;
    }
    free(leftArr);
    free(rightArr);
}

// Serial merge sort
void mergeSort(int arr[], int left, int right) {
    if (left < right) {

        // Calculate the midpoint
        int mid = left + (right - left) / 2;

        // Sort first and second halves
        mergeSort(arr, left, mid);
        mergeSort(arr, mid + 1, right);

        // Merge the sorted halves
        merge(arr, left, mid, right);
    }
}

// parallel merge sort
void mergeSortParallel(int arr[], int left, int right, int threshold)
{
    if (left < right) {
        int mid = left + (right - left) / 2;

        if ((right - left) < threshold) {
            mergeSort(arr, left, mid);
            mergeSort(arr, mid + 1, right);
        } else {
#pragma omp task firstprivate(arr, left, mid) // we use firstprivate to take the value initialized outside the directives
            mergeSortParallel(arr, left, mid, threshold);

#pragma omp task firstprivate(arr, mid, right)
            mergeSortParallel(arr, mid + 1, right, threshold);

#pragma omp taskwait
        }

        merge(arr, left, mid, right);
    }
}

int verify(int serial[], int parallel[], int n) {
    for (int i = 0; i < n; i++) {
        if (serial[i] != parallel[i]) {
            printf("  MISMATCH at index %d: serial=%d, parallel=%d\n",i, serial[i], parallel[i]);
            return 0;
        }
    }
    return 1;
}

double testCases(char testCase[], int isParallel, int n, int threadsNum, int withThreshhold, double serialTime)
{
    printf("For array size: %d\n", n);
    int *arr = malloc(n * sizeof(int));
    fill_random_array(arr, n);

    int *reference = NULL;
    if (isParallel == 1) {
        reference = malloc(n * sizeof(int));
        for (int i = 0; i < n; i++)
            reference[i] = arr[i]; // this reference array is used to verify if our results are correct
        mergeSort(reference, 0, n - 1);
    }

    double start_time = omp_get_wtime();
    if (isParallel == 1)
    {
        printf("Number of threads being used: %d\n", threadsNum);
        omp_set_num_threads(threadsNum);

    #pragma omp parallel
    #pragma omp single
        if (withThreshhold == 1)
        {
            mergeSortParallel(arr, 0, n - 1, THRESHOLD);
        }
        else
        {
            mergeSortParallel(arr, 0, n - 1, 0);
        }
    }
    else
    {
        mergeSort(arr, 0, n - 1);
    }
    double end_time = omp_get_wtime();

    double programTime = end_time - start_time;
    printf("Time taken to complete %s Merge Sort in seconds: %f\n", testCase, programTime);

    // verifying if both the serial and the parallel has similar results
    if (isParallel) {
        double speedup    = serialTime / programTime;
        double efficiency = (speedup / threadsNum) * 100.0;
        printf("Speedup:    %.4f \n", speedup);
        printf("Efficiency: %.2f %%\n", efficiency);
        if (verify(reference, arr, n))
            printf("Verification outcome is succesful.\n");
        else
            printf("Verification outcome has failed!\n");
        free(reference);
    }
    free(arr);
    return programTime;
}

int main() {
    double serialTimes[3]; //used to store amount of time it takes the serial algorithmis to complete, will be used for speedup calculation
    int threadsToBeTested[] = {2, 4, 8};

    printf("Serial Test cases: \n");
    serialTimes[0] = testCases("Serial", 0, N1, 0, 0, 0);
    serialTimes[1] = testCases("Serial", 0, N2, 0, 0, 0);
    serialTimes[2] = testCases("Serial", 0, N3, 0, 0, 0);
    printf("---------------------------------------\n");
    for (int i = 0; i < 3; i++)
    {
        printf("Parallel Test cases With Threshold: \n");
        testCases("Parallel", 1, N1, threadsToBeTested[i], 1, serialTimes[0]);
        testCases("Parallel", 1, N2, threadsToBeTested[i], 1, serialTimes[1]);
        testCases("Parallel", 1, N3, threadsToBeTested[i], 1, serialTimes[2]);

    }
    printf("----------------------------------\n");
    for (int i = 0; i < 3; i++)
    {
        printf("Parallel Test cases Without Threshold: \n");
        testCases("Parallel", 1, N1, threadsToBeTested[i], 0, serialTimes[0]);
        testCases("Parallel", 1, N2, threadsToBeTested[i], 0, serialTimes[1]);
        testCases("Parallel", 1, N3, threadsToBeTested[i], 0, serialTimes[2]);

    }
    // for (int i = 0; i < N; i++)
    //     printf("%d ", arr[i]);
    return 0;
}