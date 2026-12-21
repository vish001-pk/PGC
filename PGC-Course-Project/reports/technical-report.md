# Technical report: Pipeline-Parallel Scheduling and Microbatch Optimization

KLE Technological University · Parallel and GPU Computing · December 2026

## Abstract

Pipeline parallelism is a way to overlap the processing of several microbatches across successive stages. The course project uses a deterministic C++17 scheduler to explore the interaction among stage count, microbatch size and scheduling overhead. With 64 samples and a fixed illustrative cost model, three stage counts and seven microbatch sizes yield 21 final configurations. The two-stage, four-sample microbatch configuration reaches the minimum simulated completion time of 213.6 units and the highest throughput of 0.300 samples per unit. A four-stage configuration reaches a peak relative speedup of 3.103×, showing why speedup and throughput answer different performance questions. This is a simulation; it does not benchmark GPU hardware.

## Background and motivation

A serial execution system completes all operations in order before another work item begins. A staged pipeline instead allows operations on different microbatches to overlap whenever their dependencies are satisfied. The time needed for a pipeline to fill and drain produces idle periods, sometimes termed pipeline bubbles. Partition size affects both overlap and the number of scheduling events, and uneven stage durations introduce bottlenecks.

The project is motivated by GPipe, PipeDream and Megatron-LM, research systems that study pipeline scheduling for distributed training. The educational simulator simplifies those systems to a forward-only recurrence with deterministic costs to isolate the effects of granularity and stage count.

## Algorithm

Let N=64, M be the selected microbatch size, and S be the number of stages. For each batch b, the number of samples is min(M, N-bM). For stage s, the operation duration is the per-sample cost times the number of samples, plus a fixed scheduling overhead. Each stage tracks when it is next available. The scheduler starts an operation at the later of the stage availability and its preceding stage finish, then updates both timestamps. This enforces inter-stage dependencies and prevents two microbatches from occupying one stage simultaneously. The final stage's last finish time is the makespan.

The sequential baseline is the sum of the same operation durations, ensuring a fair serial/pipeline comparison within each configuration. The core scheduling pass uses O(BS) time and O(S) working memory. Speedup is serial time divided by makespan; throughput is N divided by makespan; utilization is total stage work divided by S times makespan. Idle capacity is S times makespan minus total work.

## Methodology

The implementation developed in five steps. First, the workload is divided into eight microbatches of eight samples. Second, the scheduler demonstrates overlap using per-microbatch stage durations of 2.0, 3.0 and 1.5 units. Third, per-sample costs replace that illustrative fixed-duration setup, and seven microbatch sizes are evaluated without overhead. Fourth, the program adds 0.8 scheduling units per stage per microbatch. Fifth, the final program compares 2, 3 and 4 stages with stage costs 2.0, 3.0, 1.5 and 2.5 units per sample.

The original implementation was compiled using Visual Studio's x64 Developer Command Prompt. All five recovered C++17 source versions were subsequently compiled and executed with g++ to reproduce the numerical outputs. The only portability change is the path separator in CSV output filenames. Three CSVs contain 7, 7 and 21 records. A separate Python implementation validates every row, and all key recorded optima match the screenshots.

## Results

### Preliminary schedule

With eight microbatches, three stages, and fixed per-microbatch durations 2.0, 3.0 and 1.5 units, the final operation finishes at 27.5 units. Total processing work is 52 units, throughput is 2.33 samples/unit and utilization is 63.03%. These numbers refer to the simplified preliminary model, not the later per-sample experiments.

![Timeline](../graphs/pipeline-timeline.png)

### Scheduling overhead

Without overhead, the three-stage system achieves maximum throughput at MB=1 (195.5 units and 0.327 samples/unit). Adding scheduling overhead changes the optimum to MB=4 (220.4 units and 0.290 samples/unit). At MB=1, many separate microbatches increase overhead; at MB=64, a single microbatch cannot overlap with others. The measured trend quantifies the balance between those effects in the simulated cost model.

![Sequential pipeline](../graphs/sequential-vs-pipeline.png)

### Stage comparison

| Stages | Best microbatch size | Completion time (units) | Throughput (samples/unit) | Relative speedup | Utilization |
|---:|---:|---:|---:|---:|---:|
| 2 | 4 | 213.6 | 0.300 | 1.618× | 80.899% |
| 3 | 4 | 220.4 | 0.290 | 2.062× | 68.724% |
| 4 | 4 | 231.2 | 0.277 | 2.713× | 67.820% |

The highest speedup across all rows, 3.103×, occurs at four stages and microbatch size one. The throughput-optimal two-stage configuration also has the shortest completion time. Stage-count comparisons require caution: the four-stage version includes more computational work than the two-stage version, so its greater relative speedup does not establish greater system throughput. The [full stage comparison](../results/stage_comparison.csv) provides all rows.

![Throughput](../graphs/throughput.png)

## Reproducibility

The course project includes the original recovered source versions, three regenerated CSV tables, five regenerated console logs, six original screenshots, six charts, and the browser simulation. The verification script checks model recurrence and key values. Compilation and execution instructions are in the [README](../README.md). The browser version is a self-contained HTML page implementing the same recurrence; it is a new visualization rather than an original execution screenshot.

## Limitations

The workload and stage durations are illustrative. The simulator is CPU-based and does not execute kernels, allocate accelerator memory, communicate across GPUs or simulate a backward pass. The only modeled scheduling overhead is a fixed cost per microbatch at each stage. It does not establish the performance of an actual neural network. Replacing fixed costs with measured kernel durations, including communication and memory constraints, and testing real hardware are potential research extensions.

## Conclusion

The experiment demonstrates the concrete relationship between pipeline depth, microbatch granularity and overhead. Small microbatches help overlap but increase scheduling events, whereas large microbatches reduce pipeline concurrency. Under these parameters, two stages and microbatch size four give the shortest completion time and highest throughput. Reproducible code, numerical results and actual command-prompt evidence support this conclusion.

## References

1. Huang et al. GPipe: Efficient Training of Giant Neural Networks using Pipeline Parallelism. NeurIPS 2019. https://arxiv.org/abs/1811.06965
2. Narayanan et al. PipeDream: Generalized Pipeline Parallelism for DNN Training. SOSP 2019. https://pdl.cmu.edu/PDL-FTP/BigLearning/sosp19-final271_abs.shtml
3. Narayanan et al. Efficient Large-Scale Language Model Training on GPU Clusters Using Megatron-LM. SC 2021. https://arxiv.org/abs/2104.04473
