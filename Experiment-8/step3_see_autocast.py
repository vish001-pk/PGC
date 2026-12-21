import torch
from lab_common import Net, train_x, device

model = Net().to(device)
with torch.autocast("cuda", dtype=torch.float16):
    output = model(train_x[:8])
print("Weights are stored in:", next(model.parameters()).dtype)
print("Output is computed in:", output.dtype)
