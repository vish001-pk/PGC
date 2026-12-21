#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

int main() {

    // Total workload
    int totalSamples = 64;

    // Microbatch configuration
    int microbatchSize = 8;

    // Calculate number of microbatches
    int totalMicrobatches =
        (totalSamples + microbatchSize - 1) / microbatchSize;

    cout << "\n========================================\n";
    cout << " PIPELINE PARALLEL SCHEDULING PROJECT\n";
    cout << "========================================\n";

    cout << "\nTotal Samples       : " << totalSamples;
    cout << "\nMicrobatch Size     : " << microbatchSize;
    cout << "\nTotal Microbatches  : " << totalMicrobatches;

    cout << "\n\nMICROBATCH DISTRIBUTION\n";
    cout << "----------------------------------------\n";

    for (int i = 0; i < totalMicrobatches; i++) {

        int start = i * microbatchSize;
        int end = min(start + microbatchSize, totalSamples);

        cout << "Microbatch " << i + 1
             << " : Samples "
             << start + 1 << " - " << end << endl;
    }

    cout << "\n========================================\n";
    cout << "Microbatch generation completed!\n";
    cout << "========================================\n";

    return 0;
}
