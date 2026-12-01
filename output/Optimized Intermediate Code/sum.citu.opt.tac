# Optimized TAC for: sum.citu
# Instructions: 12 -> 10 (passes: 2, optimizations applied: 2)

    sum = 0
    i = 0
L0:
    if i >= size goto L1
    t0 = a[i]
    sum = sum + t0
    i = i + 1
    goto L0
L1:
    print sum
