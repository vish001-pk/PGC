#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <fstream>

using namespace std;

const int TOTAL_SAMPLES = 64;
const int STAGES = 3;

const double stageCost[STAGES] = {2.0, 3.0, 1.5};
const double SCHEDULING_OVERHEAD = 0.8;

struct Result {
    int batchSize;
    int microbatches;
    double sequentialTime;
    double pipelineTime;
    double speedup;
    double throughput;
    double utilization;
    double idleTime;
};

Result runExperiment(int batchSize) {

    int count = (TOTAL_SAMPLES + batchSize - 1) / batchSize;

    vector<double> available(STAGES, 0.0);

    double totalWork = 0.0;
    double sequentialTime = 0.0;

    for (int batch = 0; batch < count; batch++) {

        int samples = min(batchSize,
                          TOTAL_SAMPLES - batch * batchSize);

        double previousFinish = 0.0;

        for (int stage = 0; stage < STAGES; stage++) {

            double duration =
                stageCost[stage] * samples + SCHEDULING_OVERHEAD;

            // Sequential execution
            sequentialTime += duration;

            // Pipeline execution
            double start = max(available[stage],
                               previousFinish);

            double finish = start + duration;

            available[stage] = finish;
            previousFinish = finish;

            totalWork += duration;
        }
    }

    double pipelineTime = available[STAGES - 1];

    double speedup = sequentialTime / pipelineTime;

    double throughput = TOTAL_SAMPLES / pipelineTime;

    double utilization =
        (totalWork / (STAGES * pipelineTime)) * 100.0;

    double idleTime =
        STAGES * pipelineTime - totalWork;

    return {
        batchSize,
        count,
        sequentialTime,
        pipelineTime,
        speedup,
        throughput,
        utilization,
        idleTime
    };
}

int main() {

    vector<int> batchSizes = {1, 2, 4, 8, 16, 32, 64};

    vector<Result> results;

    ofstream file("results/final_comparison.csv");

    if (!file.is_open()) {
        cout << "Error creating CSV file!\n";
        return 1;
    }

    file << "MicrobatchSize,Microbatches,SequentialTime,"
         << "PipelineTime,Speedup,Throughput,"
         << "Utilization,IdleTime\n";

    cout << fixed << setprecision(3);

    cout << "\n====================================================\n";
    cout << " PIPELINE SCHEDULING AND MICROBATCH OPTIMIZATION\n";
    cout << "====================================================\n";

    cout << "\nTotal Samples: " << TOTAL_SAMPLES;
    cout << "\nPipeline Stages: " << STAGES;
    cout << "\nScheduling Overhead: "
         << SCHEDULING_OVERHEAD << " units per stage";

    cout << "\n\nPERFORMANCE COMPARISON\n";

    cout << "-------------------------------------------------------------\n";

    cout << left
         << setw(9) << "MB Size"
         << setw(10) << "Batches"
         << setw(12) << "Sequential"
         << setw(12) << "Pipeline"
         << setw(10) << "Speedup"
         << setw(12) << "Throughput"
         << "Utilization\n";

    cout << "-------------------------------------------------------------\n";

    for (int size : batchSizes) {

        Result r = runExperiment(size);

        results.push_back(r);

        cout << left
             << setw(9) << r.batchSize
             << setw(10) << r.microbatches
             << setw(12) << r.sequentialTime
             << setw(12) << r.pipelineTime
             << setw(10) << r.speedup
             << setw(12) << r.throughput
             << r.utilization << "%\n";

        file << r.batchSize << ","
             << r.microbatches << ","
             << r.sequentialTime << ","
             << r.pipelineTime << ","
             << r.speedup << ","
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

    cout << "\n====================================================\n";
    cout << " BEST CONFIGURATION\n";
    cout << "====================================================\n";

    cout << "Optimal Microbatch Size : "
         << best.batchSize << "\n";

    cout << "Pipeline Completion Time: "
         << best.pipelineTime << " units\n";

    cout << "Sequential Time         : "
         << best.sequentialTime << " units\n";

    cout << "Speedup                 : "
         << best.speedup << "x\n";

    cout << "Throughput              : "
         << best.throughput << " samples/unit\n";

    cout << "Pipeline Utilization    : "
         << best.utilization << "%\n";

    cout << "\nResults saved in results\\final_comparison.csv\n";

    cout << "\nExperiment completed successfully!\n";

    return 0;
}
