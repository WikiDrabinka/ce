A steady-state **Hybrid Evolutionary Algorithm (HEA)** maintaining a duplicate-free elite population of 20 tours (of size $m = n/2$), time-budgeted to `MSLS_AVG_TIME_MS` and evaluated across 20 runs:

* **Initialization:** Seeds up to 20 unique local optima (cost tolerance `1e-9`, capped at 500 attempts) from random tours polished with `lm_steepest_local_search` (LM-accelerated steepest 2-opt and node-exchange descent).
* **Selection & Recombination:** Draws two distinct parents uniformly at random, keeps only nodes of `p1` present in `p2` (preserving order and orientation), and repairs the tour to size `m` via weighted 2-regret cycle insertion (`w_regret = 1.0`, `w_cost = 0.5`, with random fallback if needed).
* **Intensification & Replacement:** Polishes each offspring with `lm_steepest_local_search`; if it is unique and strictly beats the worst member's cost, it replaces the worst member and updates the global best.
* **Termination & Output:** Stops each run once `steady_clock` reaches `MSLS_AVG_TIME_MS`, reporting average/best/worst cost, min/max/average runtime, average/min/max generations, and the overall best route.
