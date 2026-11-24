# TAC for: max.citu

    t0 = a[0]
    max = t0
    i = 1
L0:
    if i >= size goto L1
    t1 = a[i]
    if t1 <= max goto L2
    t2 = a[i]
    max = t2
L2:
    t3 = i + 1
    i = t3
    goto L0
L1:
    print max
