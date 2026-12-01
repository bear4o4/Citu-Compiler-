# Optimized TAC for: max.citu
# Instructions: 15 -> 12 (passes: 2, optimizations applied: 4)

    max = a[0]
    i = 1
L0:
    if i >= size goto L1
    t0 = a[i]
    if t0 <= max goto L2
    max = t0
L2:
    i = i + 1
    goto L0
L1:
    print max
