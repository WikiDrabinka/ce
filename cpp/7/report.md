# Lab 7 Report

Wiktoria Drabińska 160294, Wojciech Dudziński 160293

## Problem description

We are given three columns of integers with a row for each node. The first two columns contain x
and y coordinates of the node positions in a plane. The third column contains node costs. The goal is
to select exactly 50% of the nodes (if the number of nodes is odd we round the number of nodes to
be selected up) and form a Hamiltonian cycle (closed path) through this set of nodes such that the
sum of the total length of the path plus the total cost of the selected nodes is minimized.

The distances between nodes are calculated as Euclidean distances rounded mathematically to
integer values. The distance matrix should be calculated just after reading an instance and then only
the distance matrix (no nodes coordinates) should be accessed by optimization methods to allow
instances defined only by distance matrices.

## Algorithms

```
Algorithm: LargeNeighborhoodSearch(matrix, costs, n, m, destroy_type, use_ls_after_repair, time_budget_ms)
Input:
    matrix                // n x n distance/cost matrix between nodes
    costs                 // array of node selection costs of length n
    n                     // total number of nodes
    m                     // target number of selected nodes in the route
    destroy_type          // RANDOM_NODES, SINGLE_SUBPATH, or MULTI_SUBPATH
    use_ls_after_repair   // boolean flag: run local search after repair if true
    time_budget_ms        // stopping time limit in milliseconds
Output:
    best_x                // best route found within the time budget
    best_f                // objective cost of best_x
    iterations            // total number of main destroy-repair iterations executed

Begin
    start_time <- CurrentTimeMillis()

    // Generate random initial solution of size m and polish with local search
    x <- GenerateRandomSolution(n, m)
    x <- LMSteepestLocalSearch(matrix, costs, x, m)
    fx <- Evaluate(matrix, costs, x)

    best_x <- Copy(x)
    best_f <- fx
    iterations <- 0
    destroy_ratio <- 0.30

    Repeat
        elapsed_ms <- CurrentTimeMillis() - start_time
        If elapsed_ms >= time_budget_ms Then
            Break
        End If

        iterations <- iterations + 1

        // 1. Destroy 30% of nodes from current solution x
        partial_y <- Destroy(x, m, destroy_type, destroy_ratio)

        // 2. Repair partial tour back to size m using greedy cycle weighted 2-regret
        y <- RepairGreedyCycleWeighted2Regret(matrix, costs, partial_y, m, n)

        // 3. Optional local search intensification step
        If use_ls_after_repair == True Then
            y <- LMSteepestLocalSearch(matrix, costs, y, m)
        End If

        fy <- Evaluate(matrix, costs, y)
        // Acceptance criterion (minimization)
        If fy < fx Then
            x <- Copy(y)
            fx <- fy

            If fx < best_f Then
                best_f <- fx
                best_x <- Copy(x)
            End If
        End If
    Until False

    Return (best_x, best_f, iterations)
End
```

```
Algorithm: Destroy(solution, m, destroy_type, destroy_ratio)
Input:
    solution      // current feasible route of length m
    m             // number of nodes in solution
    destroy_type  // RANDOM_NODES, SINGLE_SUBPATH, or MULTI_SUBPATH
    destroy_ratio // fraction of nodes to remove (0.30)
Output:
    partial       // remaining route of length (m - k) preserving circular order

Begin
    k <- Clamp(Round(destroy_ratio * m), min = 1, max = m - 1)
    removed <- BooleanArray(size = m, initial = False)

    If destroy_type == RANDOM_NODES Then
        // Select k distinct random positions in the route to remove
        indices <- [0, 1, ..., m - 1]
        Shuffle(indices)
        For i <- 0 to k - 1 Do
            removed[indices[i]] <- True
        End For

    Else If destroy_type == SINGLE_SUBPATH Then
        // Pick one random starting index and remove k contiguous circular nodes
        start <- RandomInt(0, m - 1)
        For step <- 0 to k - 1 Do
            removed[(start + step) mod m] <- True
        End For

    Else If destroy_type == MULTI_SUBPATH Then
        // Choose between 3 and 5 subpaths (bounded by k)
        num_paths <- Min(k, RandomInt(3, 5))
        lengths <- IntegerArray(size = num_paths, initial = 1)
        remaining <- k - num_paths

        // Distribute remaining k - num_paths removals across the chosen subpaths
        While remaining > 0 Do
            p <- RandomInt(0, num_paths - 1)
            lengths[p] <- lengths[p] + 1
            remaining <- remaining - 1
        End While
        // Place disjoint subpaths around the circular route
        For p <- 0 to num_paths - 1 Do
            s <- RandomInt(0, m - 1)
            attempts <- 0
            While attempts < m Do
                conflict <- False
                For step <- 0 to lengths[p] - 1 Do
                    If removed[(s + step) mod m] == True Then
                        conflict <- True
                        Break
                    End If
                End For
                If conflict == False Then
                    Break
                End If
                s <- (s + 1) mod m
                attempts <- attempts + 1
            End While

            For step <- 0 to lengths[p] - 1 Do
                removed[(s + step) mod m] <- True
            End For
        End For
    End If

    // Collect unremoved nodes in their original relative order
    partial <- EmptyList()
    For i <- 0 to m - 1 Do
        If removed[i] == False Then
            Append(partial, solution[i])
        End If
    End For

    Return partial
End
```

## Results

| Method / Run type | Instance A: average (min - max) | Instance B: average (min - max) |
| --- | --- | --- |
| LNS: Random nodes, No LS | 73313.4 (72149 - 74223) | 50854.1 (49689 - 51838) |
| LNS: Random nodes, LS | 72755.6 (71982 - 73427) | 49643 (48804 - 50615) |
| LNS: Single Subpath, No LS | 72917.6 (72305 - 73793) | 50667 (49943 - 51826) |
| LNS: Single Subpath, LS | 72664 (72094 - 73295) | 49493.9 (48923 - 50294) |
| LNS: 3-5 Subpaths, No LS | 72472.9 (71988 - 73296) | 49828.8 (49379 - 50889) |
| LNS: 3-5 Subpaths, LS | 72140.7 (71802 - 73109) | 49004.8 (48556 - 49853) |
| *Previous labs* |
| Multiple Start Local Search | 73706.4 (73255 - 74137) | 50278.4 (49565 - 50767) |
| Iterated Local Search | **71651 (71484 - 72058)** | **48358 (48150 - 48672)** |
| Greedy Cycle Weighted Regret | 73339.4 (72011 - 76027) | 57902.1 (52860 - 63406)
| Nearest Neighbor Full Route Weighted Regret | 75542.5 (72419 - 78504) | 55694.2 (50485 - 61406) |
| LS: steepest, nodes, random | 89912.8 (82601 - 98560) | 65898.8 (58765 - 74064) |
| LS: steepest, nodes, greedy | 72997.2 (71994 - 75688) | 54288.8 (49978 - 61265) |
| LS: steepest, edges, random | 77422.7 (75020 - 80978) | 53573 (51443 - 56060) |
| LS: steepest, edges, greedy | 73023.3 (72009 - 75073) | 53220.6 (49676 - 60362) |

## Runtimes

| Method / Run type | Instance A: average (min - max) | Instance A: Iterations | Instance B: average (min - max) | Instance B: Iterations |
| --- | --- | --- | --- | --- |
| LNS: Random nodes, No LS | 1089.99 ms (1089 ms - 1090.84 ms) | **646.95** (**567** - 687) | 1089.4 ms (1088.84 ms - 1090.72 ms) | 1165.85 (1094 - 1248) |
| LNS: Random nodes, LS | 1092.07 ms (1089.03 ms - 1130.37 ms) | 579.8 (545 - 615) | 1089.47 ms (1088.87 ms - 1090.37 ms) | 1034.7 (978 - 1101) |
| LNS: Single Subpath, No LS | 1091.95 ms (1088.89 ms - 1126.26 ms) | 542 (186 - **705**) | 1089.48 ms (1088.88 ms - 1090.34 ms) | **1194.6** (**1115** - **1252**)|
| LNS: Single Subpath, LS | 1090.82 ms (1088.9 ms - 1093.14 ms) | 288.65 (208 - 347) | 1090.07 ms (1089.11 ms - 1091.51 ms) | 556.35 (421 - 1075) |
| LNS: 3-5 Subpaths, No LS | 1090.56 ms (1088.9 ms - 1096.5 ms) | 390.1 (242 - 617) | 1089.77 ms (1088.84 ms - 1091.72 ms) | 852.4 (485 - 1199) |
| LNS: 3-5 Subpaths, LS | 1090.09 ms (1088.85 ms - 1091.83 ms) | 523.45 (416 - 627) | 1089.62 ms (1088.88 ms - 1090.72 ms) | 1035.4 (983 - 1079) |

## Instance A

### Random Nodes, No LS

```[49, 108, 152, 100, 123, 160, 97, 127, 69, 92, 171, 2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 174, 150, 106, 113, 89, 42, 151, 138, 182, 57, 64, 107, 88, 78, 193, 153, 75, 170, 146, 159, 130, 47, 37, 147, 93, 50, 3, 1, 59, 101, 29, 178, 184, 136, 186, 164, 142, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 116, 149, 63, 168]```

![RandomNodes_TSPA.png](./images/RandomNodes_TSPA.png)

### Random Nodes, LS

```[63, 168, 11, 49, 108, 152, 100, 123, 160, 97, 127, 69, 92, 171, 2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 58, 84, 134, 158, 192, 111, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 37, 147, 101, 55, 29, 178, 184, 136, 186, 164, 142, 85, 1, 3, 50, 93, 113, 89, 42, 151, 106, 150, 176, 174, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 116, 149]```

![RandomNodesLS_TSPA.png](./images/RandomNodesLS_TSPA.png)

### Single Subpath, No LS

```[64, 57, 182, 138, 151, 42, 89, 113, 106, 150, 174, 176, 72, 134, 84, 58, 158, 192, 181, 114, 135, 73, 45, 87, 28, 180, 141, 30, 187, 189, 2, 171, 92, 69, 127, 97, 168, 63, 149, 116, 11, 49, 108, 60, 31, 48, 80, 91, 38, 152, 123, 90, 132, 76, 4, 71, 157, 115, 112, 139, 51, 16, 35, 185, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 142, 164, 186, 136, 163, 29, 178, 1, 169, 3, 50, 93, 47, 130, 159, 146, 170, 75, 153, 193, 78, 88, 107]```

![SingleSubpath_TSPA.png](./images/SingleSubpath_TSPA.png)

### Single Subpath, LS

```[35, 16, 51, 139, 112, 115, 157, 71, 4, 76, 132, 38, 91, 80, 48, 31, 60, 116, 149, 63, 168, 11, 49, 108, 152, 100, 123, 160, 97, 127, 69, 92, 171, 2, 189, 187, 30, 141, 180, 28, 102, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 174, 150, 106, 89, 42, 151, 138, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 93, 50, 3, 169, 1, 178, 29, 163, 136, 186, 164, 142, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 185]```

![SingleSubpathLS_TSPA.png](./images/SingleSubpathLS_TSPA.png)

### 3-5 Subpaths, No LS

```[152, 108, 49, 11, 168, 63, 149, 116, 60, 31, 48, 80, 91, 157, 71, 4, 76, 132, 180, 28, 102, 185, 35, 51, 16, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 174, 176, 150, 151, 42, 89, 113, 106, 93, 50, 3, 1, 85, 142, 164, 186, 136, 184, 178, 29, 101, 147, 37, 47, 130, 159, 146, 170, 75, 153, 193, 78, 88, 107, 64, 57, 182, 111, 192, 158, 134, 84, 58, 181, 114, 135, 73, 45, 87, 141, 189, 2, 171, 187, 30, 161, 127, 97, 160, 83, 123, 100]```

![3-5Subpaths_TSPA.png](./images/3-5Subpaths_TSPA.png)

### 3-5 Subpaths, LS

```[60, 31, 48, 80, 91, 157, 71, 4, 76, 132, 180, 28, 102, 185, 35, 51, 16, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 142, 164, 186, 136, 184, 178, 29, 101, 147, 37, 47, 1, 169, 3, 50, 93, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 138, 151, 42, 89, 113, 106, 150, 174, 176, 72, 134, 84, 58, 158, 192, 181, 114, 135, 73, 45, 87, 141, 30, 187, 189, 2, 171, 92, 69, 127, 97, 160, 123, 100, 152, 108, 49, 11, 168, 63, 149, 116]```

![3-5SubpathsLS_TSPA.png](./images/3-5SubpathsLS_TSPA.png)

## Instance B

### Random Nodes, No LS

```[132, 29, 6, 180, 115, 170, 97, 155, 71, 175, 134, 45, 157, 60, 40, 33, 64, 124, 69, 160, 172, 136, 133, 120, 8, 117, 72, 46, 184, 3, 151, 98, 73, 59, 85, 51, 167, 181, 152, 34, 24, 67, 179, 82, 87, 88, 99, 171, 17, 2, 14, 20, 153, 90, 129, 127, 80, 192, 54, 78, 10, 114, 196, 61, 105, 94, 81, 169, 70, 190, 194, 77, 104, 76, 185, 57, 89, 156, 48, 96, 198, 121, 50, 130, 30, 21, 38, 47, 140, 154, 26, 125, 177, 158, 149, 28, 145, 65, 178, 103]```

![RandomNodes_TSPB.png](./images/RandomNodes_TSPB.png)

### Random Nodes, LS

```[74, 20, 2, 14, 153, 90, 129, 127, 80, 192, 162, 54, 78, 10, 114, 196, 61, 105, 94, 81, 187, 70, 190, 194, 104, 76, 185, 57, 89, 86, 46, 72, 120, 96, 198, 121, 130, 50, 147, 116, 37, 146, 13, 149, 28, 145, 65, 178, 103, 132, 29, 6, 180, 115, 170, 125, 26, 154, 140, 97, 155, 71, 175, 134, 45, 157, 60, 40, 64, 47, 38, 21, 30, 183, 133, 136, 172, 160, 69, 151, 184, 3, 27, 67, 24, 34, 152, 181, 167, 73, 59, 85, 51, 82, 87, 179, 88, 99, 171, 17]```

![RandomNodesLS_TSPB.png](./images/RandomNodesLS_TSPB.png)

### Single Subpath, No LS

```[65, 178, 103, 132, 29, 197, 6, 180, 115, 170, 177, 125, 26, 154, 140, 47, 97, 155, 71, 175, 134, 45, 157, 60, 40, 64, 85, 59, 73, 167, 51, 82, 87, 179, 181, 152, 34, 24, 67, 163, 99, 171, 17, 2, 14, 20, 153, 90, 129, 80, 127, 10, 114, 196, 187, 70, 190, 54, 192, 162, 76, 185, 79, 57, 89, 156, 166, 72, 46, 184, 3, 151, 122, 117, 8, 160, 69, 172, 136, 133, 120, 96, 198, 121, 63, 183, 21, 30, 191, 130, 50, 42, 147, 116, 37, 146, 13, 149, 28, 145]```

![SingleSubpath_TSPB.png](./images/SingleSubpath_TSPB.png)

### Single Subpath, LS

```[114, 10, 78, 54, 162, 192, 80, 127, 129, 90, 153, 20, 14, 2, 74, 17, 171, 99, 88, 179, 87, 82, 51, 85, 59, 73, 167, 181, 152, 34, 24, 67, 151, 3, 184, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 183, 30, 21, 38, 47, 140, 154, 26, 125, 170, 115, 155, 71, 40, 60, 157, 45, 134, 175, 62, 36, 197, 6, 29, 132, 103, 178, 65, 145, 28, 149, 37, 116, 147, 42, 121, 198, 96, 48, 156, 89, 57, 185, 76, 104, 77, 194, 190, 70, 187, 81, 94, 105, 61, 196]```

![SingleSubpathLS_TSPB.png](./images/SingleSubpathLS_TSPB.png)

### 3-5 Subpaths, No LS

```[82, 87, 179, 88, 163, 99, 171, 17, 74, 20, 2, 14, 153, 90, 129, 80, 127, 10, 114, 196, 187, 54, 192, 162, 104, 76, 185, 57, 89, 156, 48, 96, 198, 121, 195, 50, 147, 116, 37, 146, 13, 149, 28, 145, 65, 178, 103, 132, 29, 6, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 115, 170, 125, 26, 154, 140, 47, 38, 21, 30, 183, 189, 69, 160, 172, 136, 133, 120, 8, 117, 72, 46, 184, 3, 122, 151, 98, 27, 66, 67, 24, 34, 152, 181, 167, 73, 59, 85, 51]```

![3-5Subpaths_TSPB.png](./images/3-5Subpaths_TSPB.png)

### 3-5 Subpaths, LS

```[29, 6, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 115, 170, 177, 125, 26, 154, 140, 47, 38, 21, 30, 183, 189, 69, 160, 172, 136, 133, 120, 72, 46, 184, 3, 151, 98, 167, 73, 59, 85, 51, 82, 87, 179, 181, 152, 34, 24, 67, 31, 99, 171, 74, 2, 14, 20, 153, 90, 129, 127, 80, 192, 162, 54, 78, 10, 114, 196, 61, 105, 94, 81, 187, 70, 190, 194, 104, 76, 185, 57, 89, 156, 48, 96, 198, 121, 42, 147, 116, 37, 146, 149, 28, 145, 65, 178, 103, 132]```

![3-5SubpathsLS_TSPB.png](./images/3-5SubpathsLS_TSPB.png)

## Conclusions

Large Neighbourhood search performs worse than Iterated Local Search, but in general better than Multiple Start Local Search.

For each Destroy function, the addition of Local Search after Destroy-Repair operations improves the score very slightly (~0.05%), while running less iterations of the main loop (with the exception of destroying 3-5 subpaths).

Destroying 3-5 subpaths performed the best while removing 30% random nodes.

For instance B, some variations without local search performed even worse than Multiple Start Local Search.

Applying Local Search after the repair phase generally improved solution quality for all three destroy operators.

Random node removal was generally less effective than removing entire subpaths, particularly when combined with Local Search. This indicates that structured modifications to the current route can be more beneficial than randomly removing individual nodes.

*All solutions have been verified with the solution checker*

## Source code

[https://github.com/WikiDrabinka/ce/tree/main/cpp/7](https://github.com/WikiDrabinka/ce/tree/main/cpp/7s)
