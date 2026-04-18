#ifndef DATALOGGER_H
#define DATALOGGER_H

#include <cstdint>
#include <mutex>
#include <ExecutiveData.h>
#include <GpioData.h>
#include <TwaiData.h>

class DataLogger
{
private:
    // thread safety
    mutable std::mutex mutex;

    // debug toggle
    bool debugEnabled;
    bool executiveDebugEnabled;
    bool ioDebugEnabled;
    bool twaiDebugEnabled;
    bool schedulerDebugEnable;

    // data pointers
    ExecutiveData *executive;
    GpioData *ioData;
    TwaiData *twaiData;

    // scheduler data
    int executiveTaskCount;
    int ioTaskCount;
    int twaiTaskCount;
    int telemetryTaskCount;

    int executiveTaskPreviousCount;
    int ioTaskPreviousCount;
    int twaiTaskPreviousCount;
    int telemetryTaskPreviousCount;

public:
    DataLogger();
    ~DataLogger();

    void PrintExecutiveDebug();
    void PrintTWAIDebug();
    void PrintIODebug();
    void PrintScheduler();

    // debug toggle setters/getters
    void setDebugEnabled(bool value);
    bool getDebugEnabled() const;

    void setExecutiveDebugEnabled(bool value);
    bool getExecutiveDebugEnabled() const;

    void setIoDebugEnabled(bool value);
    bool getIoDebugEnabled() const;

    void setTwaiDebugEnabled(bool value);
    bool getTwaiDebugEnabled() const;

    void setSchedulerDebugEnable(bool value);
    bool getSchedulerDebugEnable() const;

    // data pointer setters/getters
    void setExecutiveData(ExecutiveData *data);
    ExecutiveData *getExecutive() const;

    void setIoData(GpioData *data);
    GpioData *getIoData() const;

    void setTwaiData(TwaiData *data);
    TwaiData *getTwaiData() const;

    // task count setters/getters
    void setExecutiveTaskCount(int count);
    int getExecutiveTaskCount() const;

    void setIoTaskCount(int count);
    int getIoTaskCount() const;

    void setTwaiTaskCount(int count);
    int getTwaiTaskCount() const;

    void setTelemetryTaskCount(int count);
    int getTelemetryTaskCount() const;

    // previous task count setters/getters
    void setExecutiveTaskPreviousCount(int count);
    int getExecutiveTaskPreviousCount() const;

    void setIoTaskPreviousCount(int count);
    int getIoTaskPreviousCount() const;

    void setTwaiTaskPreviousCount(int count);
    int getTwaiTaskPreviousCount() const;

    void setTelemetryTaskPreviousCount(int count);
    int getTelemetryTaskPreviousCount() const;
};

#endif // DATALOGGER_H
