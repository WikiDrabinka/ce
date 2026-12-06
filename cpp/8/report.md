# Lab 8 Report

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

## Experiment

TODO

## Results

## Instance A

### Average similarity to all local optima

#### The number of common selected nodes

Pearson Correlation Coefficient: r = -0.427509

![A](./images/instance1_2_avg_nodes.png)

#### The number of common edges

Pearson Correlation Coefficient: r = -0.661653

![A](./images/instance1_1_avg_edges.png)

### Similarity to the best of 1000

#### The number of common selected nodes

Pearson Correlation Coefficient: r = -0.449741

![A](./images/instance1_4_best1000_nodes.png)

#### The number of common edges

Pearson Correlation Coefficient: r = -0.410419

![A](./images/instance1_3_best1000_edges.png)

### Similarity to the best solution found by ILS

#### The number of common selected nodes

Pearson Correlation Coefficient: r = -0.555677

![A](./images/instance1_6_bestILS_nodes.png)

#### The number of common edges

Pearson Correlation Coefficient: r = -0.552876

![A](./images/instance1_5_bestILS_edges.png)

## Instance B

### Average similarity to all local optima

Pearson Correlation Coefficient: r = -0.549639

![A](./images/instance2_2_avg_nodes.png)

#### The number of common edges

Pearson Correlation Coefficient: __r = -0.712134__

![A](./images/instance2_1_avg_edges.png)

### Similarity to the best of 1000

#### The number of common selected nodes

Pearson Correlation Coefficient: r = -0.43227

![A](./images/instance2_4_best1000_nodes.png)

#### The number of common edges

Pearson Correlation Coefficient: r = -0.393781

![A](./images/instance2_3_best1000_edges.png)

### Similarity to the best solution found by ILS

#### The number of common selected nodes

Pearson Correlation Coefficient: r = -0.538279

![A](./images/instance2_6_bestILS_nodes.png)

#### The number of common edges

Pearson Correlation Coefficient: r = -0.529002

![A](./images/instance2_5_bestILS_edges.png)

## Conclusions

In both instances all similarities have a negative correlation coefficient to the value of the objective function.

The similarity measure of the number of common selected nodes is generally higher, ranging from 80 to 95 on instance A and 74 to 91 on instance B. The number of common edges, on the other hand, ranges from 37 to 66 and 31 to 65 on instances AB respectively.

Both similarity measures generally have close Pearson Correlation coefficients on the same version of similarity, except for the average similarity to all local optima, where the number of common edges has a much stronger negative correlation to the objective function.

## Source code

[https://github.com/WikiDrabinka/ce/tree/main/cpp/8](https://github.com/WikiDrabinka/ce/tree/main/cpp/8)
