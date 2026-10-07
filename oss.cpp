/*
 * Created by Nicklaus Bertich on 10/6/26.
 */


/*
 *  Header Files
 */
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/shm.h>
#include <csignal>
#include <sched.h>
#include <sys/msg.h>
using namespace std;


/*
 *  Function Prototypes
 */
void help();
int* createSharedMemory();
double incrementClock(int&, int&, int);
void updatePCB(long, int&);
void launchUser(double, int, int);
void fillPCB(pid_t, int, int, int, int);
void printPCB();
void handler(int);


/*
 *  Define the Process Control Table
 */
struct PCB {
    bool occupied;
    pid_t pid;
    int startSeconds;
    int startNano;
    int endingTimeSecond;
    int endingTimeNano;
};


/*
 * Define a message buffer for OSS
 */
#define PERMS 0644

typedef struct msgbuffer {
    long mtype;
    int intData;
} msgbuffer;


/*
 *  Global Variables
 */
PCB processTable[20];
int shm_id = -1;
int len; //Used along with the buffer
static char buffer[512]; //The buffer used to write into =
int* CLOCK = nullptr;
int totalRunTimeSeconds, totalRunTimeNano;
string filename;
int msqid;
FILE* outputFile;


int main(int argc, char* argv[]) {
    //Used to hold and parse the command line arguments
    int option, proc = 0, simul = 0;
    double lifeTime = 0.0, iter = 0.0;


    /*
     *  Turn on alarm handler and set up alarm call
     */
    signal(SIGALRM, handler);
    signal(SIGINT, handler);
    alarm(60);


    /*
     *  Parse the command line arguments (-h -n -s -t -i)
     */
    //Check if no arguments are provided
    if (argc == 1) {
        cout << "Use option -h for assistance" << endl;
        cout << "Running oss with default arguments..." << endl << endl;
    }

    while ((option = getopt(argc, argv, "hn:s:t:i:f:")) != -1) {
        switch (option) {
        case 'h':
            help();
            break;
        case 'n':
            proc = stoi(optarg);
            break;
        case 's':
            simul = stoi(optarg);
            break;
        case 't':
            lifeTime = stod(optarg);
            break;
        case 'i':
            iter = stod(optarg);
            break;
        case 'f':
            filename = optarg;
            break;
        default:
            cout << "Use option -h for assistance" << endl;
            return 1;
            break;
        }
    }


    /*
     *  Input Validation
     */
    if (proc < 1 || proc > 20) {
        //Must be ran with a minimum of 1 process. Must not be ran with more than 20 processes.
        proc = 1;
    }
    if (simul < 1 || simul > 20) {
        //Must be ran with at least 1 process simultaneously. Must not be ran with more than 20 simultaneously.
        simul = 1;
    }
    if (lifeTime < 1 || lifeTime > 20) {
        //Each user must run for at least 1 second. No user can run for more than 20 seconds.
        lifeTime = 3;
    }
    if (iter <= 0 || iter > 10) {
        //Interval has to be positive. Must not be more than 10 seconds
        iter = 0.2;
    }
    if (filename.empty()) {
        //No filename was provided
        filename = "output.txt";
    }


    /*
     *  Print starting parameters
     */
    cout << "OSS starting... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
    cout << "Called with:" << endl;
    cout << "-n " << proc << endl;
    cout << "-s " << simul << endl;
    cout << "-t " << lifeTime << endl;
    cout << "-i " << iter << endl;
    cout << "-f " << filename.c_str() << endl << endl;


    /*
     * Get a chunk of shared memory, initialize the clock, and open the file
     */
    CLOCK = createSharedMemory();
    int* sec = &CLOCK[0];
    int* nano = &CLOCK[1];
    *sec = *nano = 0;
    outputFile = fopen(filename.c_str(), "w");


    /*
     * Set-up the message queue for OSS
     */
    msgbuffer buf;
    msgbuffer rcvbuf;
    key_t key;
    system("touch msgq.txt");

    // Get a key for our message queue
    if ((key = ftok("msgq.txt", 1)) == -1) {
        cout << "Parent:... Error in ftok" << endl;
        signal(SIGTERM, handler);
    }

    // Create our message queue
    if ((msqid = msgget(key, PERMS | IPC_CREAT)) == -1) {
        cout << "Parent:... Error in msgget" << endl;
        signal(SIGTERM, handler);
    }
    cout << "Message queue created" << endl << endl;


    /*
     *  Initially launch the limit number of processes
     */
    int count = 0; //Current number of processes running
    int total = 0; //Total number of processes that have launched
    int index = 0; //Holds the PCB index of a user process

    //Launch the first user and fill PCB
    launchUser(lifeTime, *sec, *nano);
    count++;
    total++;

    //Determine the next launch time
    double currentTime = 0;
    double nextLaunchTime = iter;

    //Continue launching until simul is reached abiding by the specified interval period
    while (count < simul && total < proc) {
        currentTime = incrementClock(*sec, *nano, count);

        if (currentTime >= nextLaunchTime) {
            launchUser(lifeTime, *sec, *nano);
            count++;
            total++;

            //Update next launch window
            nextLaunchTime = currentTime + iter;
        }
    }


    /*
     *  Continue to loop until until theres no more users to launch and all users have expired
     */
    //Calculate next time to print process table
    double printProcessTable = currentTime + 0.5;
    int id;

    while (total < proc || count > 0) {
        //Increment the clock
        currentTime = incrementClock(*sec, *nano, count);

        //Calculate the next child to send a message to
        id = processTable[index].pid;
        do {
            index++;
            if (index == 19)
                index = 0;
            if (processTable[index].occupied)
                break;
        }
        while (true);

        //Send message to child
        buf.mtype = id;
        buf.intData = 1;
        if (msgsnd(msqid, &buf, sizeof(msgbuffer) - sizeof(long), 0) == -1) {
            cout << "OSS failed to send message to user " << id << "!" << endl;
            signal(SIGTERM, handler);
        }
        fprintf(outputFile, "OSS sent a message to child %d\n", id);

        //Receive message from child
        if (msgrcv(msqid, &rcvbuf, sizeof(msgbuffer), getpid(), 0) == -1) {
            cout << "OSS failed to receive message from user " << id << "!" << endl;
            signal(SIGTERM, handler);
        }
        fprintf(outputFile, "OSS received a message from user %d\n", id);

        if (rcvbuf.intData == 0) {
            fprintf(outputFile, "User %d has decided to terminate\n", id);
            wait(nullptr);
            updatePCB(id, count);
        }


        //Output process table every half second of simulated time
        if (currentTime >= printProcessTable) {
            len = snprintf(buffer, sizeof(buffer),
                           "OSS PID: %d\t"
                           "SysClockSecs: %d\t"
                           "SysClockNano: %03d,%03d,%03d\n",
                           getpid(), *sec, *nano / 1000000, *nano / 1000 % 1000, *nano % 1000);
            printPCB();

            //Update next time interval
            printProcessTable = currentTime + 0.5;
        }

        //Launch a new user abiding by the rules
        if (count < simul && total < proc && currentTime >= nextLaunchTime) {
            launchUser(lifeTime, *sec, *nano);

            count++;
            total++;

            //Update next launch window
            nextLaunchTime = currentTime + iter;
        }
    }


    /*
     *  Check if process table is truly empty and print the final summary
     */
    bool flag = false;
    for (int i = 0; i < 20; i++)
        if (processTable[i].occupied)
            flag = true;
    if (flag)
        cout << "Process table is not empty" << endl;

    cout << "OSS Terminating... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
    cout << total << " user(s) were launched and terminated" << endl;


    /*
     *  End of program
     */
    fclose(outputFile);
    shmdt(CLOCK);
    CLOCK = nullptr;
    shmctl(shm_id, IPC_RMID, nullptr);
    if (msgctl(msqid, IPC_RMID, NULL) == -1) {
        cout << "msgctl to get rid of queue in parent failed" << endl;
        exit(1);
    }
    return 0;
}


/*
 *  Function to print the entirety of the process table
 */
void printPCB() {
    len += snprintf(buffer + len, sizeof(buffer) - len,
                    "-----Process Table-----\n%-8s %-10s %-8s %-12s  %-12s   %-18s   %-12s\n",
                    "Entry", "Occupied", "PID", "StartS(est.)", "StartN(est.)", "EndingTimeS(est.)",
                    "EndingTimeN(est.)");
    for (int i = 0; i < 20; i++) {
        if (processTable[i].occupied) {
            len += snprintf(buffer + len, sizeof(buffer) - len,
                            "%-8d %-10d %-8d %-12d  %-12d   %-18d   %-12d\n",
                            i, processTable[i].occupied, processTable[i].pid, processTable[i].startSeconds,
                            processTable[i].startNano, processTable[i].endingTimeSecond,
                            processTable[i].endingTimeNano);
        }
    }
    len += snprintf(buffer + len, sizeof(buffer) - len, "\n");
    write(STDOUT_FILENO, buffer, len);
}


/*
 *  Function to fill the Process Control Block table
 */
void fillPCB(pid_t ID, int startS, int startN, int endS, int endN) {
    //Find the first available PCB slot
    int index = 0;
    while (processTable[index].occupied == true)
        index++;

    //Put information into first available PCB slot
    processTable[index].occupied = true;
    processTable[index].pid = ID;
    processTable[index].startSeconds = startS;
    processTable[index].startNano = startN;

    processTable[index].endingTimeSecond = endS + startS;
    processTable[index].endingTimeNano = endN + startN;

    if (processTable[index].endingTimeNano >= 1e9) {
        processTable[index].endingTimeNano -= 1e9;
        processTable[index].endingTimeSecond++;
    }
}


/*
 *  Function that prints a helpful reminder of how to run this program
 */
void help() {
    cout << "The acceptable options and arguments are: " << endl;
    cout << "-h   \t    -> Displays this help message" << endl;
    cout << "-n ##\t    -> Specify the total number of processes to launch" << endl;
    cout << "-s ##\t    -> Specify the number of processes that can be running simultaneously" << endl;
    cout << "-t ##.##    -> Specify how long (in seconds) each user process run for" << endl;
    cout << "-i ##.##    -> Specify the minimum interval between user launches" << endl;
    cout << "-f   \t    -> Specify the file name to send OSS output" << endl;
    cout << "EXAMPLE USE CASE: \t ./oss -n 5 -s 2 -t 2.5 -i 0.4 -f output.txt" << endl;
}


/*
 *  Function to create a shared section of memory to be used by oss and user processes
 */
int* createSharedMemory() {
    const int BUFF_SZ = sizeof(int) * 2;

    int shm_key = ftok("oss.cpp", 0);
    if (shm_key == -1) {
        cout << "Parent:... Error in ftok" << endl;
        exit(1);
    }

    shm_id = shmget(shm_key, BUFF_SZ, 0700 | IPC_CREAT);
    if (shm_id == -1) {
        cout << "Parent:... Error in shmget" << endl;
        exit(1);
    }

    int* clock = (int*)shmat(shm_id, nullptr, 0);
    if (clock == nullptr) {
        cout << "Parent:... Error in shmat" << endl;
        exit(1);
    }

    return clock;
}


/*
 *  Function to increment the clock
 *  Adjust the incrementation value in this function
 */
double incrementClock(int& seconds, int& nanoseconds, int children) {
    //No children left
    if (children == 0)
        return seconds + nanoseconds / 1e9;

    //Change incrementation value here!!
    nanoseconds += 250 * 1e6 / children;

    //Normalize clock when nanoseconds reaches/exceeds 1,000,000,000
    if (nanoseconds >= 1e9) {
        nanoseconds -= 1e9;
        seconds++;
    }

    return seconds + nanoseconds / 1e9;
}


/*
 *  Function to check when a user process has terminated
 */
void updatePCB(long id, int& count) {
    int index = 0;

    //Find the index of the PID entry in the process table
    while (processTable[index].pid != id)
        index++;

    //Clear/free the PCB slot
    processTable[index].occupied = false;
    processTable[index].pid = 0;
    processTable[index].startSeconds = 0;
    processTable[index].startNano = 0;
    processTable[index].endingTimeSecond = 0;
    processTable[index].endingTimeNano = 0;

    count--;
}


/*
 *  Function to launch a user process
 */
void launchUser(double lifeTime, int seconds, int nanoseconds) {
    int lifeSeconds = static_cast<int>(lifeTime);
    int lifeNanoseconds = static_cast<int>((lifeTime - lifeSeconds) * 1e9);

    //Fork the oss process into a new user process
    pid_t userpid = fork();

    if (userpid == 0) {
        const string arg0 = "./user";
        const string arg1 = to_string(lifeSeconds);
        const string arg2 = to_string(lifeNanoseconds);

        execlp(arg0.c_str(), arg0.c_str(), arg1.c_str(), arg2.c_str(), (char*)0);
    } else if (userpid > 0) {
        //Attempt to get the parent to yield the cpu
        sched_yield();
    } else {
        cout << stderr << "\tExec failed, terminating..." << endl;
        signal(SIGTERM, handler);
    }

    fillPCB(userpid, seconds, nanoseconds, lifeSeconds, lifeNanoseconds);
}


/*
 *  Function to kill all user processes in the process table and free up shared memory
 */
void handler(int sig) {
    cout << "*** Process Termination ***" << endl;

    //Send kill signal to all users in the process table
    for (auto& i : processTable)
        if (i.occupied)
            kill(i.pid, sig);

    //Free up the shared memory
    shmdt(CLOCK);
    CLOCK = nullptr;
    shmctl(shm_id, IPC_RMID, nullptr);

    //Get rid of message queue
    if (msgctl(msqid, IPC_RMID, NULL) == -1)
        cout << "msgctl to get rid of queue in parent failed" << endl;

    //Close the log file
    fclose(outputFile);

    exit(1);
}