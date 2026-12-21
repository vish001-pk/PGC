#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <fstream>

using namespace std;

const int TOTAL_SAMPLES = 64;
const int STAGES = 3;

const double stageCost[STAGES] = {2.0, 3.0, 1.5};

struct Result {
    int microbatchSize;
    int microbatches;
    double completionTime;
    double throughput;
    double utilization;
    double idleTime;
};

Result simulatePipeline(int batchSize) {

    int count = (TOTAL_SAMPLES + batchSize - 1) / batchSize;

    vector<double> available(STAGES, 0.0);

    double totalWork = 0.0;

    for (int batch = 0; batch < count; batch++) {

        int samples = min(batchSize,
                          TOTAL_SAMPLES - batch * batchSize);

        double previousFinish = 0.0;

        for (int stage = 0; stage < STAGES; stage++) {

            double duration = stageCost[stage] * samples;

            double start = max(available[stage],
                               previousFinish);

            double finish = start + duration;

            available[stage] = finish;
            previousFinish = finish;

            totalWork += duration;
        }
    }

    double completionTime = available[STAGES - 1];

    double throughput = TOTAL_SAMPLES / completionTime;

    double utilization =
        (totalWork / (STAGES * completionTime)) * 100.0;

    double idleTime =
        STAGES * completionTime - totalWork;

    return {
        batchSize,
        count,
        completionTime,
        throughput,
        utilization,
        idleTime
    };
}

int main() {

    vector<int> batchSizes = {1, 2, 4, 8, 16, 32, 64};

    vector<Result> results;

    ofstream file("results/optimization_results.csv");

    if (!file.is_open()) {
        cout << "Unable to create CSV file!\n";
        return 1;
    }

    file << "MicrobatchSize,Microbatches,CompletionTime,"
         << "Throughput,Utilization,IdleTime\n";

    cout << fixed << setprecision(3);

    cout << "\n==============================================\n";
    cout << " MICROBATCH OPTIMIZATION EXPERIMENT\n";
    cout << "==============================================\n";

    cout << "\nTotal Samples: " << TOTAL_SAMPLES;
    cout << "\nPipeline Stages: " << STAGES;

    cout << "\n\nMICROBATCH PERFORMANCE COMPARISON\n";

    cout << "--------------------------------------------------------------\n";

    cout << left
         << setw(12) << "MB Size"
         << setw(14) << "Batches"
         << setw(14) << "Time"
         << setw(14) << "Throughput"
         << setw(14) << "Utilization"
         << "Idle Time\n";

    cout << "--------------------------------------------------------------\n";

    for (int size : batchSizes) {

        Result r = simulatePipeline(size);

        results.push_back(r);

        cout << left
             << setw(12) << r.microbatchSize
             << setw(14) << r.microbatches
             << setw(14) << r.completionTime
             << setw(14) << r.throughput
             << setw(14) << r.utilization
             << r.idleTime << "\n";

        file << r.microbatchSize << ","
             << r.microbatches << ","
             << r.completionTime << ","
             << r.throughput << ","
             << r.utilization << ","
             << r.idleTime << "\n";
    }

    Result best = results[0];

    for (const Result& r : results) {
        if (r.throughput > best.throughput) {
            best = r;
        }
    }

    file.close();

    cout << "\n==============================================\n";
    cout << " OPTIMIZATION RESULT\n";
    cout << "==============================================\n";

    cout << "Best Microbatch Size : "
         << best.microbatchSize << "\n";

    cout << "Best Throughput      : "
         << best.throughput << " samples/unit\n";

    cout << "Completion Time      : "
         << best.completionTime << " units\n";

    cout << "Utilization          : "
         << best.utilization << "%\n";

    cout << "\nCSV saved at: results\\optimization_results.csv\n";

    cout << "\nOptimization experiment completed!\n";

    return 0;
}
