/*
 * Created by Nicklaus Bertich on 10/6/26.
 */


/*
 *  Header Files
 */
#include <iostream>
#include <unistd.h>
#include <sys/shm.h>
#include <cstdio>
#include <sys/msg.h>
using namespace std;


/*
 *  Function Prototypes
 */
int* attachSharedMemory();


/*
 * Define a message buffer for user
 */
#define PERMS 0644
typedef struct msgbuffer {
    long mtype;
    int intData;
} msgbuffer;


/*
 * Global variables
 */
static char buffer[512];
int len;


int main(int argc, char* argv[]) {
    msgbuffer buf;
    buf.mtype = 1;
    int msqid = 0;
    key_t key;

    //Immediately return if not called with 3 arguments
    if (argc != 3) {
        cout << "User process must be called using 3 arguments" << endl;
        exit(1);
    }

    //Get a key for our message queue
    if ((key = ftok("msgq.txt", 1)) == -1) {
        cout << "Child:... Error in ftok" << endl;
        exit(1);
    }

    //Create our message queue
    if ((msqid = msgget(key, PERMS)) == -1) {
        cout << "Child:... Error in msgget" << endl;
        exit(1);
    }
    cout << "Child " << getpid() << " has access to the queue" << endl;

    //Parse the arguments passed to the user
    int seconds = stoi(argv[1]);
    int nanoseconds = stoi(argv[2]);


    /*
     *  Print starting parameters
     */
    len = snprintf(buffer, sizeof(buffer),
                   "User started...\tPID: %d\tPPID: %d\n"
                   "Called with Interval:\t%d seconds\t%d nanoseconds\n\n",
                   getpid(), getppid(), seconds, nanoseconds);
    write(STDOUT_FILENO, buffer, len);


    /*
     *  Attach to shared memory segment
     */
    int* clock = attachSharedMemory();
    int* sec = &clock[0];
    int* nano = &clock[1];


    /*
     *  Calculate and print user termination time
     */
    int terminationSecs = *sec + seconds;
    int terminationNano = *nano + nanoseconds;
    if (terminationNano >= 1e9) {
        terminationNano -= 1e9;
        terminationSecs++;
    }
    double terminationTime = terminationSecs + terminationNano / 1e9;

    len = snprintf(buffer, sizeof(buffer),
                   "User...\tPID: %d\tPPID: %d\n"
                   "SysClockSecs: %d\t SysClockNano: %03d,%03d,%03d\n"
                   "TermTimeSecs: %d\t TermTimeNano: %03d,%03d,%03d\n"
                   "--Just Starting\n\n",
                   getpid(), getppid(), *sec, *nano / 1000000, *nano / 1000 % 1000, *nano % 1000,
                   terminationSecs, terminationNano / 1000000, terminationNano / 1000 % 1000, terminationNano % 1000);
    write(STDOUT_FILENO, buffer, len);


    /*
     *  Loop to check if termination time has elapsed on system clock
     */
    int elapsedSeconds = 0;
    double previousTime = *sec + *nano / 1e9;
    double currentTime = *sec + *nano / 1e9;

     while (currentTime < terminationTime) {
         currentTime = *sec + *nano / 1e9;
        if (*sec + *nano / 1e9 - previousTime >= 1) {
            previousTime = *sec + *nano / 1e9;
            elapsedSeconds++;

            len = snprintf(buffer, sizeof(buffer),
                           "User...\tPID: %d\tPPID: %d\n"
                           "SysClockSecs: %d\t SysClockNano: %03d,%03d,%03d\n"
                           "TermTimeSecs: %d\t TermTimeNano: %03d,%03d,%03d\n"
                           "--%d second(s) have passed since starting\n\n",
                           getpid(), getppid(), *sec, *nano / 1000000, *nano / 1000 % 1000, *nano % 1000,
                           terminationSecs, terminationNano / 1000000, terminationNano / 1000 % 1000,
                           terminationNano % 1000, elapsedSeconds);
            write(STDOUT_FILENO, buffer, len);
        }
    }


    /*
     *  Print out the last message after the allotted time has elapsed
     */
    len = snprintf(buffer, sizeof(buffer),
                   "User...\tPID: %d\tPPID: %d\n"
                   "SysClockSecs: %d\t SysClockNano: %03d,%03d,%03d\n"
                   "TermTimeSecs: %d\t TermTimeNano: %03d,%03d,%03d\n"
                   "--Terminating\n\n",
                   getpid(), getppid(), *sec, *nano / 1000000, *nano / 1000 % 1000, *nano % 1000,
                   terminationSecs, terminationNano / 1000000, terminationNano / 1000 % 1000, terminationNano % 1000);
    write(STDOUT_FILENO, buffer, len);


    /*
     *  End of user process
     */
    shmdt(clock);
    return 0;
}


/*
 *  A function to attach a user process to the oss created shared memory
 */
int* attachSharedMemory() {
    const int BUFF_SZ = sizeof(int) * 2;

    int shm_key = ftok("oss.cpp", 0);
    if (shm_key == -1) {
        cout << "Child:... Error in ftok" << endl;
        exit(1);
    }

    int shm_id = shmget(shm_key, BUFF_SZ, 0700);
    if (shm_id == -1) {
        cout << "Child:... Error in shmget" << endl;
        exit(1);
    }

    int* clock = (int*)shmat(shm_id, nullptr, 0);
    if (clock == nullptr) {
        cout << "Child:... Error in shmat" << endl;
        exit(1);
    }

    return clock;
}