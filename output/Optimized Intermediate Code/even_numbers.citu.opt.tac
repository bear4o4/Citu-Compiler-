# Optimized TAC for: even_numbers.citu
# Instructions: 14 -> 12 (passes: 2, optimizations applied: 2)

    count = 0
    i = 0
L0:
    if i >= size goto L1
    t0 = a[i]
    if t0 != 0 goto L2
    count = count + 1
L2:
    i = i + 1
    goto L0
L1:
    print count
