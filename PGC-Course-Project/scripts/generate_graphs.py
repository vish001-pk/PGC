"""Generate the README's charts from the original simulator's CSV files."""
import csv
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "graphs"
OUT.mkdir(exist_ok=True)
def read(name):
    with (ROOT / "results" / name).open() as f:
        return list(csv.DictReader(f))
rows = read("stage_comparison.csv")
final = read("final_comparison.csv")
colors = {2:"#0072B2",3:"#D55E00",4:"#009E73"}
plt.rcParams.update({"font.size":11,"figure.facecolor":"#FFFFFF","axes.facecolor":"#F7FAFC",
"axes.edgecolor":"#C3D0DA","axes.labelcolor":"#24364B","xtick.color":"#425568",
"ytick.color":"#425568","text.color":"#182C44","font.family":"DejaVu Sans"})
def plot(metric,label,title,filename):
    fig,ax=plt.subplots(figsize=(9,4.8))
    for n in (2,3,4):
        group=[r for r in rows if int(r["Stages"])==n]
        ax.plot([int(r["MicrobatchSize"]) for r in group],
                [float(r[metric]) for r in group],marker="o",lw=2.4,
                label=f"{n} stages",color=colors[n])
    ax.set_xscale("log",base=2); ax.set_xticks([1,2,4,8,16,32,64],labels=[1,2,4,8,16,32,64])
    ax.set_xlabel("Microbatch size (samples)"); ax.set_ylabel(label)
    ax.set_title(title,loc="left",fontweight="bold",pad=13)
    ax.grid(axis="y",alpha=.25); ax.legend(frameon=False,ncol=3,loc="best")
    fig.tight_layout(); fig.savefig(OUT/filename,dpi=160,bbox_inches="tight"); plt.close(fig)
plot("PipelineTime","Simulated time units","Completion time by microbatch size","completion-time.png")
plot("Throughput","Samples / simulated time unit","Throughput by microbatch size","throughput.png")
plot("Speedup","Sequential / pipeline time","Speedup relative to each stage count's baseline","speedup.png")
plot("Utilization","Utilization (%)","Pipeline utilization by microbatch size","utilization.png")
fig,ax=plt.subplots(figsize=(9,4.8))
x=range(len(final))
ax.bar([i-.18 for i in x],[float(r["SequentialTime"]) for r in final],.36,label="Sequential",color="#657A91")
ax.bar([i+.18 for i in x],[float(r["PipelineTime"]) for r in final],.36,label="Pipeline",color="#0072B2")
ax.set_xticks(list(x),[r["MicrobatchSize"] for r in final]); ax.set_xlabel("Microbatch size (samples)")
ax.set_ylabel("Simulated time units"); ax.set_title("3 stages: sequential versus pipelined execution",loc="left",fontweight="bold",pad=13)
ax.grid(axis="y",alpha=.25); ax.legend(frameon=False,ncol=2); fig.tight_layout()
fig.savefig(OUT/"sequential-vs-pipeline.png",dpi=160,bbox_inches="tight"); plt.close(fig)
# The preliminary schedule uses a fixed time per microbatch, not the later per-sample model.
fig,ax=plt.subplots(figsize=(11,3.6))
avail=[0.,0.,0.]
palette=["#0072B2","#E69F00","#009E73","#CC79A7","#56B4E9","#D55E00","#5B588A","#6A994E"]
for b in range(8):
    prev=0.
    for stage,dur in enumerate([2.,3.,1.5]):
        start=max(avail[stage],prev)
        prev=start+dur; avail[stage]=prev
        ax.barh(stage,dur,left=start,height=.7,color=palette[b],edgecolor="white")
        ax.text(start+dur/2,stage,str(b+1),ha="center",va="center",color="white",fontsize=9,fontweight="bold")
ax.set_yticks([0,1,2],["Stage 1","Stage 2","Stage 3"]); ax.invert_yaxis()
ax.set_xlabel("Simulated time units"); ax.set_xlim(0,29); ax.grid(axis="x",alpha=.2)
ax.axvline(27.5,color="#334155",ls="--",lw=1); ax.set_title("Preliminary execution schedule | 8 microbatches, 3 stages",loc="left",fontweight="bold",pad=13)
fig.tight_layout(); fig.savefig(OUT/"pipeline-timeline.png",dpi=160,bbox_inches="tight"); plt.close(fig)
print("Generated 6 charts from the verified results and preliminary schedule.")
