# TAC for: sum.citu

    sum = 0
    i = 0
L0:
    if i >= size goto L1
    t0 = a[i]
    t1 = sum + t0
    sum = t1
    t2 = i + 1
    i = t2
    goto L0
L1:
    print sum
