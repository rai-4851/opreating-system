#include<iostream>
#include <fstream>
#include <vector>
#include <map>
#include <string>
#include <pthread.h>
#include <unistd.h>
#include <sys/wait.h>
#include <dirent.h>
#include <mutex>
#include <sstream>


using namespace std;

/* ---------- Global Data ---------- */
mutex mtx;
map<string, int> localWordCount;

/* ---------- Thread Structure ---------- */
struct ThreadData {
    vector<string> files;
};

/* ---------- Thread Function ---------- */
void* countWords(void* arg) {
    ThreadData* data = (ThreadData*)arg;

    for (auto &file : data->files) {
        ifstream fin(file);
        string word;

        while (fin >> word) {
            lock_guard<mutex> lock(mtx);
            localWordCount[word]++;
        }
        fin.close();
    }
    return NULL;
}

/* ---------- Main ---------- */
int main() {

    int N = 4;   // Number of child processes
    int M = 2;   // Threads per process

    vector<string> logFiles;

    /* Read log directory */
    DIR* dir = opendir("logs");
    if (!dir) {
        cerr << "logs directory not found!\n";
        return 1;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        string name = entry->d_name;
        if (name != "." && name != "..")
            logFiles.push_back("logs/" + name);
    }
    closedir(dir);

    int pipes[N][2];

    for (int i = 0; i < N; i++)
        pipe(pipes[i]);

    /* ---------- Fork Processes ---------- */
    for (int i = 0; i < N; i++) {

        pid_t pid = fork();

        if (pid == 0) {  // CHILD PROCESS

            close(pipes[i][0]); // close read end

            ThreadData tData[M];

            for (int j = i; j < logFiles.size(); j += N) {
                tData[j % M].files.push_back(logFiles[j]);
            }

            pthread_t threads[M];

            for (int t = 0; t < M; t++)
                pthread_create(&threads[t], NULL, countWords, &tData[t]);

            for (int t = 0; t < M; t++)
                pthread_join(threads[t], NULL);

            /* Send data to parent */
            for (auto &p : localWordCount) {
                string msg = p.first + " " + to_string(p.second) + "\n";
                write(pipes[i][1], msg.c_str(), msg.length());
            }

            close(pipes[i][1]);
            exit(0);
        }
    }

    /* ---------- Parent Process ---------- */
    map<string, int> finalCount;

    for (int i = 0; i < N; i++) {

        close(pipes[i][1]); // close write end
        char buffer[256];
        string receivedData;

        while (read(pipes[i][0], buffer, sizeof(buffer)) > 0)
            receivedData += buffer;

        stringstream ss(receivedData);
        string word;
        int count;

        while (ss >> word >> count)
            finalCount[word] += count;

        close(pipes[i][0]);
    }

    for (int i = 0; i < N; i++)
        wait(NULL);

    /* ---------- Save Result ---------- */
    ofstream fout("result.txt");
    for (auto &p : finalCount)
        fout << p.first << " : " << p.second << endl;

    fout.close();

    cout << "Log Analysis Completed Successfully!" << endl;
    cout << "Check result.txt for output" << endl;

    return 0;
}
