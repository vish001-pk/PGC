import csv
import os
import time

import torch
import torch.nn as nn
import torch.nn.functional as F
from torchvision.datasets import MNIST

DATASET_DIR = "./data"
EPOCHS = 3
RESULTS_FILE = "results.csv"
FIELDS = ["mode", "batch_size", "epochs", "avg_epoch_s", "total_s", "final_acc", "peak_mem_mb"]

if not torch.cuda.is_available():
    raise RuntimeError("CUDA GPU required for this experiment.")
device = torch.device("cuda")
torch.backends.cudnn.benchmark = True


def load_data():
    train_ds = MNIST(DATASET_DIR, train=True, download=True)
    test_ds = MNIST(DATASET_DIR, train=False, download=True)

    def to_tensor(ds):
        x = torch.as_tensor(ds.data).unsqueeze(1).float() / 255.0
        y = torch.as_tensor(ds.targets)
        return x, y

    x_train, y_train = to_tensor(train_ds)
    x_test, y_test = to_tensor(test_ds)
    mean = x_train.mean(dim=(0, 2, 3), keepdim=True)
    std = x_train.std(dim=(0, 2, 3), keepdim=True)
    return ((x_train - mean).to(device), y_train.to(device),
            ((x_test - mean) / std).to(device), y_test.to(device))


train_x, train_y, test_x, test_y = load_data()


def block(c_in, c_out, pool=False):
    layers = [nn.Conv2d(c_in, c_out, 3, padding=1),
              nn.BatchNorm2d(c_out), nn.ReLU()]
    if pool:
        layers.append(nn.MaxPool2d(2))
    return layers


class Net(nn.Module):
    def __init__(self):
        super().__init__()
        self.features = nn.Sequential(
            *block(1, 64), *block(64, 128, True),
            *block(128, 256, True), *block(256, 256),
            nn.AdaptiveAvgPool2d(1), nn.Flatten())
        self.classifier = nn.Linear(256, 10)

    def forward(self, x):
        return self.classifier(self.features(x))


@torch.no_grad()
def evaluate(model, use_amp):
    model.eval()
    correct = 0
    for i in range(0, len(test_x), 1000):
        x, y = test_x[i:i + 1000], test_y[i:i + 1000]
        with torch.autocast("cuda", dtype=torch.float16, enabled=use_amp):
            pred = model(x).argmax(dim=1)
        correct += (pred == y).sum().item()
    return 100.0 * correct / len(test_x)


def run_experiment(use_amp, batch_size, epochs=EPOCHS):
    label = "AMP" if use_amp else "FP32"
    torch.manual_seed(0)
    torch.cuda.empty_cache()
    base_mem = torch.cuda.memory_allocated()
    torch.cuda.reset_peak_memory_stats()
    model = Net().to(device)
    optimizer = torch.optim.Adam(model.parameters(), lr=1e-3)
    scaler = torch.amp.GradScaler("cuda", enabled=use_amp)
    epoch_times = []
    acc = 0.0

    for epoch in range(1, epochs + 1):
        model.train()
        torch.cuda.synchronize()
        start = time.time()
        order = torch.randperm(len(train_x), device=device)
        for i in range(0, len(train_x), batch_size):
            idx = order[i:i + batch_size]
            x, y = train_x[idx], train_y[idx]
            optimizer.zero_grad(set_to_none=True)
            with torch.autocast("cuda", dtype=torch.float16, enabled=use_amp):
                loss = F.cross_entropy(model(x), y)
            scaler.scale(loss).backward()
            scaler.step(optimizer)
            scaler.update()
        torch.cuda.synchronize()
        elapsed = time.time() - start
        epoch_times.append(elapsed)
        acc = evaluate(model, use_amp)
        print(f"[{label}] batch={batch_size} epoch {epoch}/{epochs} "
              f"time={elapsed:.2f}s loss={loss.item():.3f} test acc={acc:.2f}%")

    peak_mb = (torch.cuda.max_memory_allocated() - base_mem) / 1024**2
    avg_time = sum(epoch_times[1:]) / max(len(epoch_times) - 1, 1)
    return {"mode": label, "batch_size": batch_size, "epochs": epochs,
            "avg_epoch_s": round(avg_time, 2), "total_s": round(sum(epoch_times), 2),
            "final_acc": round(acc, 2), "peak_mem_mb": round(peak_mb)}


def save_result(result):
    new_file = not os.path.exists(RESULTS_FILE)
    with open(RESULTS_FILE, "a", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS)
        if new_file:
            writer.writeheader()
        writer.writerow(result)
