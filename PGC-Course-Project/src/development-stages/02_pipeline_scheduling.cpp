#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>

using namespace std;

const int TOTAL_SAMPLES = 64;
const int MICRO_BATCH_SIZE = 8;
const int STAGES = 3;

const double stageTime[STAGES] = {2.0, 3.0, 1.5};

int main() {

    int microbatches =
        (TOTAL_SAMPLES + MICRO_BATCH_SIZE - 1)
        / MICRO_BATCH_SIZE;

    vector<double> stageAvailable(STAGES, 0.0);

    double totalWork = 0.0;

    cout << fixed << setprecision(2);

    cout << "\n==========================================\n";
    cout << " PIPELINE PARALLEL SCHEDULING SIMULATOR\n";
    cout << "==========================================\n";

    cout << "\nTotal Samples       : " << TOTAL_SAMPLES;
    cout << "\nMicrobatch Size     : " << MICRO_BATCH_SIZE;
    cout << "\nTotal Microbatches  : " << microbatches;
    cout << "\nPipeline Stages     : " << STAGES;

    cout << "\n\nPIPELINE EXECUTION SCHEDULE\n";
    cout << "------------------------------------------\n";

    cout << "Batch\tStage\tStart\tFinish\n";

    for (int batch = 0; batch < microbatches; batch++) {

        double previousFinish = 0.0;

        for (int stage = 0; stage < STAGES; stage++) {

            double startTime =
                max(stageAvailable[stage], previousFinish);

            double duration = stageTime[stage];

            double finishTime = startTime + duration;

            stageAvailable[stage] = finishTime;

            previousFinish = finishTime;

            totalWork += duration;

            cout << batch + 1 << "\t"
                 << stage + 1 << "\t"
                 << startTime << "\t"
                 << finishTime << endl;
        }
    }

    double completionTime = stageAvailable[STAGES - 1];

    double throughput = TOTAL_SAMPLES / completionTime;

    double utilization =
        (totalWork / (STAGES * completionTime)) * 100.0;

    cout << "\n==========================================\n";
    cout << " PERFORMANCE RESULTS\n";
    cout << "==========================================\n";

    cout << "Total Pipeline Time : "
         << completionTime << " units\n";

    cout << "Total Processing Work : "
         << totalWork << " units\n";

    cout << "Throughput : "
         << throughput << " samples/unit\n";

    cout << "Pipeline Utilization : "
         << utilization << "%\n";

    cout << "\nPipeline scheduling completed successfully!\n";

    return 0;
}
