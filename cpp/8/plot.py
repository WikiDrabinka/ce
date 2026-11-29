from matplotlib import pyplot as plt
from pathlib import Path
import pandas as pd

dir = Path(__file__).parent

for file in dir.glob("*.csv"):
    data = pd.read_csv(file)
    name = file.stem
    method = f"{"TSPA" if "instance1" in name else "TSPB"}: {"Average similarity" if "avg" in name else (f"Similarity to {"best of 1000" if "1000" in name else "ILS solution"}")}; Similarity: {"Nodes" if "nodes" in name else "Edges"}"
    x = data[data.columns[0]]
    y = data[data.columns[1]]
    plt.scatter(x, y, s=1, c="purple")
    plt.title(method)
    plt.savefig(dir / "images" / f"{name}.png")
    plt.close()