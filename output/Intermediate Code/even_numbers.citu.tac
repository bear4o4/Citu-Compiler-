# TAC for: even_numbers.citu

    count = 0
    i = 0
L0:
    if i >= size goto L1
    t0 = a[i]
    if t0 != 0 goto L2
    t1 = count + 1
    count = t1
L2:
    t2 = i + 1
    i = t2
    goto L0
L1:
    print count
