# PGC Lab Experiment 8 — Mixed Precision Model Training

This experiment compares standard FP32 training with PyTorch automatic mixed precision (AMP), then measures how batch size affects epoch time, test accuracy, and GPU memory.

## Aim

Train the same small convolutional neural network in FP32 and AMP, compare performance, and study batch sizes 32, 64, 128, and 256.

## Recorded setup

| Item | Recorded value |
|---|---|
| GPU | NVIDIA GeForce RTX 5060 Ti |
| GPU memory | 16 GB (16,311 MiB reported by `nvidia-smi`) |
| Driver | 610.88 |
| CUDA driver API | 13.3 |
| Dataset | MNIST |
| Training samples | 60,000 |
| Epochs per run | 3 |
| Batch sizes | 32, 64, 128, 256 |

PyTorch version and compute capability were not visible in the supplied screenshots and are left unreported.

## Method

The shared training code loads MNIST, normalizes it, and trains the same CNN for every run. FP32 uses regular float32 operations. AMP wraps model computation in CUDA autocast with float16 and uses GradScaler for stable gradient updates. The sweep records average epoch time (excluding the first warm-up epoch), total training time, final test accuracy, and peak allocated GPU memory.

## Reproduce

Use a CUDA-enabled PyTorch installation and run from this folder:

```powershell
python -m pip install -r requirements.txt
python step0_check.py
python step2_fp32.py
python step3_see_autocast.py
python step3_amp.py
python step4_batch_sweep.py
python step5_compare.py
```

The scripts download MNIST into `data/` on first run. The sweep writes `results.csv`; the comparison script prints the table and writes `comparison.png`. The checked-in results are the values shown in the submitted run screenshots. Fresh runs may differ because of GPU load, software versions, and normal training variation.

## Results

### FP32 and AMP at batch size 128

| Metric | FP32 | AMP | AMP vs FP32 |
|---|---:|---:|---:|
| Average epoch time | 14.87 s | 11.41 s | 1.30× faster |
| Total training time | 45.19 s | 35.09 s | 10.10 s less |
| Final test accuracy | 98.00% | 97.69% | −0.31 percentage points |
| Peak GPU memory | 832 MB | 449 MB | 46.0% less |

### Batch size sweep

| Batch | FP32 time (s) | FP32 memory (MB) | FP32 accuracy | AMP time (s) | AMP memory (MB) | AMP accuracy |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 12.64 | 2,673 | 98.41% | 12.49 | 689 | 98.09% |
| 64 | 12.31 | 784 | 98.84% | 11.01 | 449 | 98.77% |
| 128 | 14.87 | 832 | 98.00% | 11.41 | 449 | 97.69% |
| 256 | 22.61 | 1,381 | 95.53% | 16.13 | 539 | 95.71% |

The largest tested batch was 256 in both modes. Larger batch sizes were not tested, so this is the largest tested size, not a proven memory limit.

### Interpretation

AMP reduced both time and memory for all four recorded batch sizes. At batch 128, it was 1.30× faster and used 46.0% less peak allocated memory, while final accuracy differed by only 0.31 points. Among these runs, batch 64 gave the best accuracy and quickest epoch in both modes. Batch 256 took longer and had lower accuracy in this short three-epoch run.

## Discussion

1. **Which gave the bigger benefit: AMP or increasing batch size?** AMP showed the clearest benefit in this run. At batch 128, average epoch time fell from 14.87 s to 11.41 s and memory from 832 MB to 449 MB. Increasing batch size was not uniformly beneficial: batch 256 was slower than batch 64.
2. **Why did accuracy stay similar with FP16 operations?** AMP uses lower precision for suitable compute-heavy operations while retaining FP32 model weights and using FP32 for numerically sensitive operations where needed. The observed 0.31-point difference at batch 128 is small for this short run.
3. **What does GradScaler do?** It scales the loss before backpropagation and unscales gradients before the optimizer update, helping small FP16 gradients remain representable. Without scaling, gradients can underflow to zero and learning can stall.
4. **Why can a small batch underuse the GPU?** A small batch exposes fewer parallel operations at once, so the GPU may not stay fully occupied. It uses less memory, but can have less throughput.
5. **How could this reduce cloud GPU cost?** At batch 128, AMP finished in 35.09 s versus 45.19 s for FP32 and used 449 MB instead of 832 MB. At an hourly rental rate, shorter training means less GPU time billed per run; repeated jobs would accumulate those savings.

## Conclusion

On the RTX 5060 Ti and MNIST run shown here, AMP cut average epoch time by about 23% and peak allocated memory by 46% at batch 128. Accuracy changed by −0.31 percentage points. The short run suggests AMP is a useful way to reduce training time and memory, though the exact numbers vary by setup.

## Evidence

Screenshots of the batch sweep, result CSV, comparison output, and GPU monitor are in [evidence/](evidence/). The monitor screenshot shows the RTX 5060 Ti and driver/CUDA versions; the run screenshots contain the recorded epoch output. These are the experiment evidence provided for this report.
