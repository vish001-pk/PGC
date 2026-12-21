import gc

import torch
from lab_common import EPOCHS, run_experiment, save_result

BATCH_SIZES = [32, 64, 128, 256]
for use_amp in (False, True):
    for batch_size in BATCH_SIZES:
        label = "AMP" if use_amp else "FP32"
        try:
            result = run_experiment(use_amp, batch_size)
        except torch.cuda.OutOfMemoryError:
            gc.collect()
            torch.cuda.empty_cache()
            print(f"[{label}] batch={batch_size} -> OUT OF MEMORY")
            result = {"mode": label, "batch_size": batch_size, "epochs": EPOCHS,
                      "avg_epoch_s": "OOM", "total_s": "OOM",
                      "final_acc": "OOM", "peak_mem_mb": "OOM"}
        save_result(result)
print("Batch-size sweep completed.")
