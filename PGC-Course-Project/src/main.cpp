#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <fstream>

using namespace std;

const int TOTAL_SAMPLES = 64;
const double SCHEDULING_OVERHEAD = 0.8;

struct Result {
    int stages;
    int batchSize;
    int microbatches;
    double sequentialTime;
    double pipelineTime;
    double speedup;
    double throughput;
    double utilization;
};

Result runExperiment(int stages, int batchSize) {
    double stageCost[] = {2.0, 3.0, 1.5, 2.5};

    int count = (TOTAL_SAMPLES + batchSize - 1) / batchSize;

    vector<double> available(stages, 0.0);

    double sequentialTime = 0.0;
    double totalWork = 0.0;

    for (int batch = 0; batch < count; batch++) {
        int samples = min(batchSize,
                          TOTAL_SAMPLES - batch * batchSize);

        double previousFinish = 0.0;

        for (int stage = 0; stage < stages; stage++) {
            double duration =
                stageCost[stage] * samples + SCHEDULING_OVERHEAD;

            sequentialTime += duration;

            double start = max(available[stage], previousFinish);
            double finish = start + duration;

            available[stage] = finish;
            previousFinish = finish;

            totalWork += duration;
        }
    }

    double pipelineTime = available[stages - 1];

    return {
        stages,
        batchSize,
        count,
        sequentialTime,
        pipelineTime,
        sequentialTime / pipelineTime,
        TOTAL_SAMPLES / pipelineTime,
        (totalWork / (stages * pipelineTime)) * 100.0
    };
}

int main() {
    vector<int> stageCounts = {2, 3, 4};
    vector<int> batchSizes = {1, 2, 4, 8, 16, 32, 64};

    ofstream file("results/stage_comparison.csv");

    if (!file.is_open()) {
        cout << "Error creating CSV file!\n";
        return 1;
    }

    file << "Stages,MicrobatchSize,Microbatches,"
         << "SequentialTime,PipelineTime,Speedup,"
         << "Throughput,Utilization\n";

    cout << fixed << setprecision(3);

    cout << "\n====================================================\n";
    cout << " PIPELINE STAGE AND MICROBATCH COMPARISON\n";
    cout << "====================================================\n";

    Result overallBest{};
    bool first = true;

    for (int stages : stageCounts) {
        cout << "\nPIPELINE STAGES: " << stages << "\n";
        cout << "-------------------------------------------------------------\n";

        cout << left
             << setw(10) << "MB Size"
             << setw(12) << "Batches"
             << setw(14) << "Pipeline Time"
             << setw(12) << "Speedup"
             << setw(14) << "Throughput"
             << "Utilization\n";

        for (int size : batchSizes) {
            Result r = runExperiment(stages, size);

            cout << left
                 << setw(10) << r.batchSize
                 << setw(12) << r.microbatches
                 << setw(14) << r.pipelineTime
                 << setw(12) << r.speedup
                 << setw(14) << r.throughput
                 << r.utilization << "%\n";

            file << r.stages << ","
                 << r.batchSize << ","
                 << r.microbatches << ","
                 << r.sequentialTime << ","
                 << r.pipelineTime << ","
                 << r.speedup << ","
                 << r.throughput << ","
                 << r.utilization << "\n";

            if (first || r.throughput > overallBest.throughput) {
                overallBest = r;
                first = false;
            }
        }
    }

    file.close();

    cout << "\n====================================================\n";
    cout << " BEST CONFIGURATION\n";
    cout << "====================================================\n";

    cout << "Pipeline Stages       : " << overallBest.stages << "\n";
    cout << "Optimal Microbatch    : " << overallBest.batchSize << "\n";
    cout << "Pipeline Completion  : " << overallBest.pipelineTime << " units\n";
    cout << "Speedup               : " << overallBest.speedup << "x\n";
    cout << "Throughput            : " << overallBest.throughput
         << " samples/unit\n";
    cout << "Utilization           : " << overallBest.utilization << "%\n";

    cout << "\nResults saved in results\\stage_comparison.csv\n";
    cout << "Experiment completed successfully!\n";

    return 0;
}
