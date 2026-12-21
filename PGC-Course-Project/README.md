# Pipeline-Parallel Scheduling and Microbatch Optimization

**PGC Course Project · KLE Technological University · December 2026**

A C++17 study of how microbatch granularity, pipeline depth and scheduling overhead affect throughput, execution time, speedup and resource utilization. The implementation simulates a workload of 64 samples moving through sequential processing stages.

[Quick start](#quick-start) · [Architecture](#system-architecture) · [Results](#experimental-results) · [Execution evidence](#execution-evidence) · [Interactive demo](#interactive-demo) · [Project resources](#project-resources)

> **Scope:** This is a deterministic CPU-based scheduling simulation inspired by pipeline parallelism. The time values are illustrative simulation units, not measured GPU inference/training times. No CUDA or multi-GPU execution is claimed.

## Highlights

| Configurations evaluated | Minimum completion time | Highest throughput | Peak relative speedup |
|:---:|:---:|:---:|:---:|
| **21** final configurations | **213.6** simulated units | **0.300** samples/unit | **3.103×** |
| 3 stage counts × 7 sizes | 2 stages, MB=4 | 2 stages, MB=4 | 4 stages, MB=1 |

Best-throughput configuration: **2 stages, 4 samples per microbatch, 16 microbatches, 1.618× speedup and 80.899% utilization.** Values are rounded for display. Peak speedup uses a different stage configuration and its own serial baseline.

![Completion time across all stage configurations](graphs/completion-time.png)

## Problem statement

Pipeline parallelism partitions a workload into successive processing stages so that one stage can work on a microbatch while another processes a different microbatch. A slow stage can limit throughput; small microbatches increase the number of scheduling events, while large ones reduce opportunities for overlap. This project asks: **Which stage count and microbatch size minimize completion time under a fixed workload and scheduling-cost model?**

### Objectives

- Build an executable C++17 simulator that models stage availability and batch dependencies.
- Compare serial execution with pipelined execution for the same configuration.
- Explore seven microbatch sizes and three stage counts with a fixed workload.
- Calculate completion time, speedup, throughput, utilization and idle time where applicable.
- Export reproducible CSV files and interpret the trade-offs visually.

## System architecture

```mermaid
flowchart TD
    W["Workload: 64 samples"] --> G["Microbatch generator"]
    C["Stage count: 2/3/4<br/>Microbatch size: 1 to 64<br/>Overhead: 0.8 units"] --> G
    G --> P["Pipeline scheduler"]
    P --> S1["Stage 1"]
    S1 --> S2["Stage 2"]
    S2 --> S3["Stage 3 (optional)"]
    S3 --> S4["Stage 4 (optional)"]
    S2 --> A["Performance analyzer"]
    S3 --> A
    S4 --> A
    G --> B["Sequential baseline"]
    B --> A
    A --> R["Console output / CSV"]
    R --> V["Performance charts / demo"]
```

| Module | Responsibility |
|---|---|
| Workload and microbatch generator | Partitions 64 samples into fixed-size microbatches; supports a partial final batch in the recurrence. |
| Stage scheduler | Tracks stage availability and the previous stage's finishing time for each microbatch. |
| Sequential baseline | Accumulates identical stage work without overlap for the same configuration. |
| Experiment runner | Tests every combination of stage count and microbatch size. |
| Metrics and export | Calculates simulated performance and stores structured results in CSV format. |
| Visualization | Reproduces the same model in an offline, interactive browser dashboard. |

## Scheduling algorithm

For microbatch (b), stage (s), and (n_b) samples in the microbatch:

- Duration: `duration[b,s] = stageCost[s] × n_b + overhead`
- Start: `start[b,s] = max(finish[b-1,s], finish[b,s-1])`
- Finish: `finish[b,s] = start[b,s] + duration[b,s]`

Initially, all stage availability times are zero. An operation can run only when its stage is free and its previous operation has completed.

```text
for each microbatch:
    previousFinish = 0
    for each pipeline stage:
        duration = costPerSample[stage] * samples + overhead
        start = max(available[stage], previousFinish)
        finish = start + duration
        available[stage] = finish
        previousFinish = finish
        sequentialTime += duration

pipelineTime = available[lastStage]
```

The scheduling pass requires O(B × S) time and O(S) working memory for B microbatches and S stages (the basic console simulation does not retain the entire schedule in memory).

### Performance metrics

| Metric | Calculation | Meaning |
|---|---|---|
| Microbatch count | ceil(N / M) | Number of microbatches for N samples of size M |
| Completion time | Final finish time | Simulated makespan |
| Sequential time | Sum of all operation durations | Same work without overlap |
| Speedup | Sequential time / pipeline time | Improvement over the configuration's own baseline |
| Throughput | N / pipeline time | Samples processed per simulated time unit |
| Utilization | 100 × total work / (S × pipeline time) | Fraction of aggregate simulated stage capacity that is busy |
| Idle time | S × pipeline time − total work | Aggregate idle capacity (units), not wall-clock time |

### Preliminary pipeline schedule

This initial experiment used a fixed duration per stage **per microbatch** of 2.0, 3.0 and 1.5 units. It is intentionally distinct from the later per-sample model. The illustrated eight-microbatch schedule finishes in 27.5 units, with 52 units of total stage work and 63.03% utilization.

![Preliminary three-stage schedule with numbered microbatches](graphs/pipeline-timeline.png)

## Experimental setup

| Parameter | Setting |
|---|---|
| Total samples | 64 |
| Microbatch sizes | 1, 2, 4, 8, 16, 32, 64 |
| Pipeline stage count | 2, 3, 4 |
| Final per-sample stage costs | 2.0, 3.0, 1.5, 2.5 simulated units |
| Final overhead | 0.8 units per stage per microbatch |
| Original environment | Windows x64, Microsoft Visual C++ (C++17) |
| Reproduction environment | GNU C++17 compiler, Python 3 for verification and charts |

## Experimental results

### 1. Microbatch optimization without overhead (3 stages)

The no-overhead experiment finds the smallest batch fastest: **MB=1, 195.5 units, 0.327 samples/unit, 70.929% utilization.** Smaller batches keep the pipeline filled without paying additional per-batch overhead.

[Original output](screenshots/04-microbatch-optimization.webp) · [Regenerated CSV](results/optimization_results.csv)

### 2. Microbatch optimization with overhead (3 stages)

After adding 0.8 units of overhead, the best throughput moves to **MB=4**. The simulator reports 220.4 units versus 454.4 sequential units, 2.062× speedup and 68.724% utilization.

![Sequential execution vs pipeline execution for all sizes](graphs/sequential-vs-pipeline.png)

[Full CSV](results/final_comparison.csv) · [Execution output](screenshots/05-performance-comparison.webp)

### 3. Final stage comparison (21 configurations)

Best-throughput configuration within each stage count:

| Stages | Microbatch size | Microbatches | Completion time (units) | Speedup | Throughput (samples/unit) | Utilization |
|---:|---:|---:|---:|---:|---:|---:|
| **2** | **4** | 16 | **213.600** | 1.618× | **0.300** | **80.899%** |
| 3 | 4 | 16 | 220.400 | 2.062× | 0.290 | 68.724% |
| 4 | 4 | 16 | 231.200 | 2.713× | 0.277 | 67.820% |

![Throughput by microbatch size](graphs/throughput.png)

![Relative speedup by microbatch size](graphs/speedup.png)

![Pipeline utilization by microbatch size](graphs/utilization.png)

**Interpretation:** All three stage configurations achieve their highest throughput at microbatch size 4 in this experiment. The highest relative speedup overall is 3.103× with 4 stages and MB=1, but that configuration completes in 251.6 units. Thus the most impressive relative speedup does not imply the minimum completion time. Different stage counts have different amounts of simulated stage work; the comparison does not represent partitioning a constant computational model across real devices.

[All 21 configurations (CSV)](results/stage_comparison.csv) · [Final console output](results/main.txt)

## Execution evidence

The following are the original user-provided Windows Developer Command Prompt screenshots, kept unaltered. Reconstructed CSVs and text logs should not be mistaken for the original screenshots.

<details open>
<summary><strong>1. Setup and microbatch generation</strong></summary>

![Folder setup, compilation, and the eight microbatches](screenshots/01-project-setup.webp)

</details>

<details>
<summary><strong>2. C++17 compilation</strong></summary>

![Visual C++ compiler and linker output](screenshots/02-compilation.webp)

</details>

<details>
<summary><strong>3. Preliminary pipeline schedule</strong></summary>

![Original 27.5-unit preliminary schedule](screenshots/03-pipeline-schedule.webp)

</details>

<details>
<summary><strong>4. No-overhead microbatch optimization</strong></summary>

![Microbatch optimization experiment](screenshots/04-microbatch-optimization.webp)

</details>

<details>
<summary><strong>5. Sequential vs. pipeline comparison with overhead</strong></summary>

![Three-stage performance comparison](screenshots/05-performance-comparison.webp)

</details>

<details open>
<summary><strong>6. Final comparison of 2, 3 and 4 stages</strong></summary>

![Final pipeline stage and microbatch comparison](screenshots/06-stage-comparison.webp)

</details>

## Development stages

| Stage | Source | Outcome |
|---|---|---|
| 1 | [Microbatch generation](src/development-stages/01_microbatch_generation.cpp) | Workload divided into batches |
| 2 | [Initial scheduling](src/development-stages/02_pipeline_scheduling.cpp) | Stage dependency timeline |
| 3 | [Microbatch optimization](src/development-stages/03_microbatch_optimization.cpp) | Seven-size measurement without overhead |
| 4 | [Scheduling overhead](src/development-stages/04_scheduling_overhead.cpp) | Three-stage sequential and pipeline comparison |
| 5 | [Final simulator](src/main.cpp) | 21 configurations across 2, 3 and 4 stages |

The five programs are independent source versions recovered from the project's original implementation conversation and matched to the supplied screenshots. Only the CSV output path separators were changed from Windows backslashes to portable forward slashes. No computation was changed.

## Quick start

Clone the parent PGC repository and enter the course project folder.

```bash
git clone https://github.com/vish001-pk/PGC.git
cd PGC/PGC-Course-Project
```

### Windows: Visual Studio x64 Native Tools Command Prompt

```cmd
if not exist results mkdir results
cl /EHsc /std:c++17 /O2 src\main.cpp /Fe:Pipeline.exe
Pipeline.exe
```

### Linux / macOS: C++17 compiler

```bash
mkdir -p results
g++ -std=c++17 -O2 src/main.cpp -o Pipeline
./Pipeline
```

### Regenerate all CSVs and graphs

On a Bash-compatible system with g++ and Python 3:

```bash
bash scripts/run_all.sh
python3 -m pip install matplotlib
python3 scripts/generate_graphs.py
```

The included [verification script](scripts/verify_results.py) independently checks all 35 CSV rows against the recurrence and the key values in the CMD screenshots. All five recovered programs compiled and executed in the reproduction environment, and the three CSV tables passed verification. The logs in [results/](results/) are from that reproduction, not new Windows screenshots.

## Interactive demo

[Open the HTML source](demo/index.html) · [Download raw standalone HTML](https://raw.githubusercontent.com/vish001-pk/PGC/main/PGC-Course-Project/demo/index.html)

Download the HTML and open it with any modern browser. It works offline, without installing dependencies. Choose the number of stages, microbatch size, and overhead to update live metrics, the pipeline Gantt chart, comparison visualizations and the table of 21 configurations. Export the current table as CSV.

The browser version independently implements the C++ scheduling model in JavaScript. Its default overhead is 0.8 units; all 21 final configurations were checked against the C++ output. It is an additional demonstration, not part of the original console execution.

## Literature context

- Huang et al., **GPipe: Efficient Training of Giant Neural Networks using Pipeline Parallelism**, NeurIPS 2019. [Paper](https://proceedings.neurips.cc/paper_files/paper/2019/hash/093f65e080a295f8076b1c5722a46aa2-Abstract.html). Batch splitting motivates the microbatching model.
- Narayanan et al., **PipeDream: Generalized Pipeline Parallelism for DNN Training**, SOSP 2019. [Paper](https://pdl.cmu.edu/PDL-FTP/BigLearning/sosp19-final271_abs.shtml). Inter-batch pipelining motivates overlap between stage operations.
- Narayanan et al., **Efficient Large-Scale Language Model Training on GPU Clusters Using Megatron-LM**, SC 2021. [Paper](https://arxiv.org/abs/2104.04473). Pipeline scheduling and utilization in large-model training provide broader context.

This simulator does not implement or claim to reproduce those training systems.

## Limitations and future scope

- The stage costs are illustrative, not measured execution times.
- Stages have deterministic costs and run a forward-only schedule. There is no network communication, backward pass, device memory model, or dynamic workload.
- Increasing the stage count includes additional work in this model; compare throughput and makespan as well as relative speedup.
- Future extensions could use measured CUDA kernel times, model communication latency, support backward scheduling and test real distributed devices.

## Project resources

- [Technical report](reports/technical-report.md)
- [Review presentation (public copy)](presentation/Pipeline_Parallel_Scheduling_KLE_Public.pptx)
- [Reproducible charts](graphs/)
- [Original execution screenshots](screenshots/)
- [CSV and console outputs](results/)
- [Source programs](src/)
- [Interactive offline simulator](demo/index.html)

### Team and academic guidance

Course project by **Rohan Baddur, Vishal Khairamode, Sandesh Patil and Aaditya Patil**, guided by **Shrushti Gani**, KLE Technological University. Team names are credited from the supplied presentation; university seat numbers are withheld in the public copy. The original presentation remains unchanged.
