#pragma once
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <signal.h>

class Recorder
{
private:
    bool isRecording;
    pid_t recordingPid;
    std::string outputPath;
    int timeLimit;
    int bitrate;

    std::string GenerateFileName()
    {
        time_t now = time(nullptr);
        struct tm *timeinfo = localtime(&now);
        char buffer[80];
        strftime(buffer, sizeof(buffer), "video_%Y%m%d_%H%M%S.mp4", timeinfo);
        return std::string(buffer);
    }

    void EnsureDirectoryExists()
    {
        system("su -c 'mkdir -p /storage/emulated/0/DCIM/RecorderAtom4ik/Video'");
        system("su -c 'chmod 777 /storage/emulated/0/DCIM/RecorderAtom4ik/Video'");
        system("su -c 'mkdir -p /storage/emulated/0/DCIM/RecorderAtom4ik/Screenshot'");
        system("su -c 'chmod 777 /storage/emulated/0/DCIM/RecorderAtom4ik/Screenshot'");
    }

public:
    Recorder() : isRecording(false), recordingPid(0), timeLimit(300), bitrate(12000000)
    {
        EnsureDirectoryExists();
    }

    void SetTimeLimit(int seconds) { timeLimit = seconds; }
    void SetBitrate(int rate) { bitrate = rate; }
    int GetTimeLimit() const { return timeLimit; }
    int GetBitrate() const { return bitrate; }
    bool IsRecording() const { return isRecording; }
    void UpdateRecordingTime(float dt) { (void)dt; }
    float GetRecordingTime() const { return 0.0f; }

    void StartRecording()
    {
        if (!isRecording)
        {
            outputPath = "/storage/emulated/0/DCIM/RecorderAtom4ik/Video/" + GenerateFileName();
            
            char command[512];
            snprintf(command, sizeof(command),
                     "screenrecord --bit-rate %d --time-limit %d --size 1920x1080 \"%s\"",
                     bitrate, timeLimit, outputPath.c_str());

            recordingPid = fork();
            if (recordingPid == 0)
            {
                freopen("/dev/null", "w", stdout);
                freopen("/dev/null", "w", stderr);
                execlp("su", "su", "-c", command, NULL);
                exit(0);
            }
            else if (recordingPid > 0)
            {
                isRecording = true;
            }
        }
    }

    void StopRecording()
    {
        if (isRecording)
        {
            if (recordingPid > 0)
            {
                kill(recordingPid, SIGINT);
                usleep(1000000);
            }
            
            system("su -c 'pkill -2 screenrecord'");
            usleep(500000);
            
            isRecording = false;
            recordingPid = 0;
        }
    }

    void TakeScreenshot()
    {
        time_t now = time(nullptr);
        struct tm *timeinfo = localtime(&now);
        char filename[80];
        strftime(filename, sizeof(filename), "screenshot_%Y%m%d_%H%M%S.png", timeinfo);
        
        char command[512];
        snprintf(command, sizeof(command),
                 "su -c 'screencap -p /storage/emulated/0/DCIM/RecorderAtom4ik/Screenshot/%s'",
                 filename);
        system(command);
    }

    ~Recorder()
    {
        if (isRecording) StopRecording();
    }
};

extern Recorder g_recorder;